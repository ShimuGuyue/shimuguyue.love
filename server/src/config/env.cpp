/**
 * @file config/env.cpp
 * @brief 环境变量（conf/.env）加载与初始化实现
 */

#include "config/env.h"

#include <array>
#include <charconv>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <system_error>
#include <unordered_map>

#include <sodium.h>
#include <spdlog/spdlog.h>

#include "config/config.h"

namespace {

constexpr std::string_view REQUIRED_KEYS[]{ ///< 必需的环境变量列表。
    "FRONTEND_ORIGIN",
    "SERVER_HOST",
    "SERVER_PORT",
    "FILE_PATH",
    "FIXED_SALT",
    "PGHOST",
    "PGPORT",
    "PGDATABASE",
    "PGUSER",
    "PGPASSWORD",
    "DB_POOL_SIZE",
    "SESSION_TTL_MINUTES",
    "REDIS_HOST",
    "REDIS_PORT",
    "REDIS_POOL_SIZE",
};

/**
 * @brief 去除字符串首尾的空白字符。
 * @param s 原始字符串。
 * @return 去除空白后的字符串。
 */
auto trim(std::string_view s) -> std::string_view
{
    while (!s.empty() && (s.front() == ' ' || s.front() == '\t' || s.front() == '\r'))
    {
        s.remove_prefix(1);
    }
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\r'))
    {
        s.remove_suffix(1);
    }
    return s;
}

/**
 * @brief 校验端口号环境变量。
 * @param value 端口号字符串。
 * @param key   环境变量名。
 */
void check_port(std::string_view value, std::string_view key)
{
    unsigned int parsed{ 0 };
    const auto [ptr, ec] = std::from_chars(value.data(), value.data() + value.size(), parsed);
    if (ec != std::errc{ } || ptr != value.data() + value.size() || parsed == 0 || parsed > 65535)
    {
        spdlog::error("环境变量 {} 必须是有效的端口号！", key);
        std::exit(1);
    }
}

/**
 * @brief 校验正整数环境变量。
 * @param value 环境变量值。
 * @param key   环境变量名。
 */
void check_positive_integer(std::string_view value, std::string_view key)
{
    std::size_t parsed{ 0 };
    const auto [ptr, ec] = std::from_chars(value.data(), value.data() + value.size(), parsed);
    if (ec != std::errc{ } || ptr != value.data() + value.size() || parsed == 0)
    {
        spdlog::error("环境变量 {} 必须是正整数！", key);
        std::exit(1);
    }
}

/**
 * @brief 将 hex 字符转换为半字节值。
 * @param c hex 字符。
 * @return 半字节值；无效字符时打印错误并终止程序。
 */
auto hex_char_to_nibble(char c) -> int
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    spdlog::error("环境变量 FIXED_SALT 必须是 32 位十六进制字符串（16 字节盐值）！");
    std::exit(1);
}

/**
 * @brief 校验 FIXED_SALT 环境变量。
 * @param value FIXED_SALT 的十六进制字符串。
 */
void check_fixed_salt(std::string_view value)
{
    static_cast<void>(config::hex_to_salt(value));
}

/**
 * @brief 解析 .env 文件并写入环境变量存储。
 * @param path .env 文件路径。
 * @param env  环境变量存储。
 */
void load_env_file(const std::filesystem::path& path, std::unordered_map<std::string, std::string>& env)
{
    std::ifstream ifs{ path };
    if (!ifs)
    {
        spdlog::error("无法读取 .env 文件：{}", path.string());
        std::exit(1);
    }

    std::string line;
    while (std::getline(ifs, line))
    {
        auto view = trim(line);
        if (view.empty() || view.front() == '#')
            continue;

        if (view.starts_with("export "))
            view.remove_prefix(7);

        const auto eq = view.find('=');
        if (eq == std::string_view::npos)
        {
            spdlog::warn("忽略无效的 .env 行：{}", line);
            continue;
        }

        auto key   = trim(view.substr(0, eq));
        auto value = trim(view.substr(eq + 1));
        if (value.size() >= 2
            && ((value.front() == '"' && value.back() == '"')
                || (value.front() == '\'' && value.back() == '\'')))
        {
            value.remove_prefix(1);
            value.remove_suffix(1);
        }
        env.insert_or_assign(std::string{ key }, std::string{ value });
    }
}

} // namespace



namespace config {

void init_env(std::unordered_map<std::string, std::string>& values)
{
    spdlog::trace("正在加载 conf/.env 环境变量...");

    load_env_file(config::find_config_file(".env"), values);

    // 校验必需的环境变量
    for (const auto& key : REQUIRED_KEYS)
    {
        if (values[std::string{ key }].empty())
        {
            spdlog::error("缺少必需的环境变量：{}", key);
            std::exit(1);
        }
    }

    // SERVER_PORT 必须是 1~65535 的端口号
    check_port(values["SERVER_PORT"], "SERVER_PORT");

    // 校验 FIXED_SALT：16 字节盐值的 hex 编码（32 个 hex 字符）
    check_fixed_salt(values["FIXED_SALT"]);

    // DB_POOL_SIZE 必须是正整数
    check_positive_integer(values["DB_POOL_SIZE"], "DB_POOL_SIZE");

    // SESSION_TTL_MINUTES 必须是正整数
    check_positive_integer(values["SESSION_TTL_MINUTES"], "SESSION_TTL_MINUTES");

    // REDIS_PORT 必须是 1~65535 的端口号
    check_port(values["REDIS_PORT"], "REDIS_PORT");

    // REDIS_POOL_SIZE 必须是正整数
    check_positive_integer(values["REDIS_POOL_SIZE"], "REDIS_POOL_SIZE");

    // 统一创建并检测 FILE_PATH 下的所有文件目录
    const auto root = std::filesystem::path{ values["FILE_PATH"] };
    const std::filesystem::path SUBDIRS[]{
        "blogs",
        "photo_wall",
        "friend_links",
        "README",
    };

    std::error_code ec;
    if (!std::filesystem::create_directories(root, ec) && ec)
    {
        spdlog::error("文件根目录不可用：{}（{}）", root.string(), ec.message());
        std::exit(1);
    }
    for (const auto& sub : SUBDIRS)
    {
        const auto dir = root / sub;
        std::error_code sub_ec;
        if (!std::filesystem::create_directories(dir, sub_ec) && sub_ec)
        {
            spdlog::error("目录不可用：{}（{}）", dir.string(), sub_ec.message());
            std::exit(1);
        }
    }

    spdlog::trace(
        "文件目录已确认："
        "${FILE_PATH}/blogs、"
        "${FILE_PATH}/photo_wall、"
        "${FILE_PATH}/friend_links、"
        "${FILE_PATH}/README。"
    );

    spdlog::trace("conf/.env 环境变量加载完成。");
}

auto hex_to_salt(std::string_view hex) -> std::array<unsigned char, crypto_pwhash_SALTBYTES>
{
    std::array<unsigned char, crypto_pwhash_SALTBYTES> salt{ };
    if (hex.size() != salt.size() * 2)
    {
        spdlog::error("环境变量 FIXED_SALT 必须是 32 位十六进制字符串（16 字节盐值）！");
        std::exit(1);
    }

    for (std::size_t i{ 0 }; i < salt.size(); ++i)
    {
        const auto hi = hex_char_to_nibble(hex[i * 2]);
        const auto lo = hex_char_to_nibble(hex[i * 2 + 1]);
        salt[i] = static_cast<unsigned char>((hi << 4) | lo);
    }
    return salt;
}

} // namespace config
