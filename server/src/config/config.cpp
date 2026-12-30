/**
 * @file config/config.cpp
 * @brief 配置统一初始化入口实现
 */

#include "config/config.h"

#include <cstdlib>
#include <filesystem>
#include <string>
#include <system_error>
#include <unordered_map>

#include <spdlog/spdlog.h>

#include "config/env.h"

namespace {

/// 全局唯一的环境变量配置实例。
std::unordered_map<std::string, std::string> config_values;

/**
 * @brief 从当前目录向上查找项目 conf/ 配置目录。
 * @details 目录地址在进程内只查找一次并被缓存；未找到时记录错误并退出进程。
 * @return conf/ 目录的完整路径。
 */
[[nodiscard]] auto find_conf_dir() -> std::filesystem::path
{
    // 约定所有配置文件均在 conf/ 下，故目录只向上查找并缓存一次
    static const auto cached = []() -> std::filesystem::path
    {
        std::filesystem::path dir{ std::filesystem::current_path() };
        for (;;)
        {
            std::error_code ec;
            const auto candidate = dir / "conf";
            if (std::filesystem::is_directory(candidate, ec) && !ec)
            {
                return candidate;
            }

            const auto parent = dir.parent_path();
            if (parent == dir)
            {
                spdlog::error("未找到 conf/ 目录！");
                std::exit(1);
            }
            dir = parent;
        }
    }();
    return cached;
}

/**
 * @brief 定位 conf/ 目录内的配置文件。
 * @param filename conf/ 目录内的配置文件名，例如 ".env"。
 * @details 文件缺失时记录错误并退出进程。
 * @return 配置文件完整路径。
 */
[[nodiscard]] auto find_config_file(const std::string& filename) -> std::filesystem::path
{
    const auto path = find_conf_dir() / filename;
    std::error_code ec;
    if (!std::filesystem::is_regular_file(path, ec) || ec)
    {
        spdlog::error("未找到 conf/{} 文件！", filename);
        std::exit(1);
    }

    return path;
}

}



namespace config {

auto get(const std::string& key) -> const std::string&
{
    const auto it = config_values.find(key);
    if (it == config_values.end())
    {
        spdlog::error("不存在的配置信息：{}！", key);
        std::exit(1);
    }
    return it->second;
}

void init()
{
    spdlog::info("正在初始化所有配置信息...");

    spdlog::info("正在加载环境变量：.env ...");
    const auto env_file = find_config_file(".env");
    init_env(env_file, config_values);
    spdlog::info("环境变量加载完成。");

    spdlog::info("所有配置初始化完成。");
}

}
