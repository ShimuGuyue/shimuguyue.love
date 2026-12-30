/**
 * @file config/env.cpp
 * @brief .env 配置文件读取与校验实现
 */

#include "config/env.h"

#include <charconv>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <system_error>
#include <unordered_map>

#include <spdlog/spdlog.h>

namespace {

/// 配置文件中必须出现的键名。
constexpr std::string_view RequiredKeys[] = {
    "SERVER_HOST",
    "SERVER_PORT",
    "PGHOST",
    "PGPORT",
    "PGDATABASE",
    "PGUSER",
    "PGPASSWORD",
    "DB_POOL_SIZE",
};

/**
 * @brief 去除字符串首尾的空白字符。
 * @param value 原始字符串。
 * @return 去除空白后的字符串视图。
 */
[[nodiscard]] auto trim(std::string_view value) -> std::string_view
{
    while (!value.empty() && (value.front() == ' ' || value.front() == '\t' || value.front() == '\r'))
    {
        value.remove_prefix(1);
    }
    while (!value.empty() && (value.back() == ' ' || value.back() == '\t' || value.back() == '\r'))
    {
        value.remove_suffix(1);
    }
    return value;
}

/**
 * @brief 解析 .env 文件并写入配置存储。
 * @param path .env 文件路径。
 * @param values 配置存储。
 */
void load_env_file(const std::filesystem::path& path, std::unordered_map<std::string, std::string>& values)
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
        std::string_view view = trim(line);
        if (view.empty() || view.front() == '#')
            continue;

        if (view.starts_with("export "))
            view.remove_prefix(7);

        const auto equals = view.find('=');
        if (equals == std::string_view::npos)
        {
            spdlog::warn("忽略无效的 .env 行：{}", line);
            continue;
        }

        auto key   = trim(view.substr(0, equals));
        auto value = trim(view.substr(equals + 1));
        if (value.size() >= 2
        &&  ((value.front() == '"' && value.back() == '"')
          || (value.front() == '\'' && value.back() == '\'')))
        {
            value.remove_prefix(1);
            value.remove_suffix(1);
        }

        values.insert_or_assign(std::string{ key }, std::string{ value });
    }
}

/**
 * @brief 获取配置项并解析为整数。
 * @param values 配置存储。
 * @param key 配置项键名。
 * @return 配置项的整数值。
 */
[[nodiscard]] auto get_int(std::string_view sv) -> int
{
    int parsed{ 0 };
    const auto [ptr, ec] = std::from_chars(
        sv.data(),
        sv.data() + sv.size(),
        parsed
    );
    if (ec != std::errc{} || ptr != sv.data() + sv.size())
    {
        spdlog::error("环境变量 {} 必须是整数！", sv);
        std::exit(1);
    }
    return parsed;
}

}



namespace config {

void init_env(const std::filesystem::path& path, std::unordered_map<std::string, std::string>& values)
{
    load_env_file(path, values);

    for (const auto& key : RequiredKeys)
    {
        const auto it = values.find(std::string{ key });
        if (it == values.end() || it->second.empty())
        {
            spdlog::error("缺少必需的环境变量 {}！", key);
            std::exit(1);
        }
    }

    const int server_port = get_int(values["SERVER_PORT"]);
    if (server_port < 1 || server_port > 65535)
    {
        spdlog::error("环境变量 SERVER_PORT 必须是 1~65535 的有效端口！");
        std::exit(1);
    }

    const int pg_port = get_int(values["PGPORT"]);
    if (pg_port < 1 || pg_port > 65535)
    {
        spdlog::error("环境变量 PGPORT 必须是 1~65535 的有效端口！");
        std::exit(1);
    }

    const int db_pool_size = get_int(values["DB_POOL_SIZE"]);
    if (db_pool_size <= 0)
    {
        spdlog::error("环境变量 DB_POOL_SIZE 必须是正整数！");
        std::exit(1);
    }
}

}
