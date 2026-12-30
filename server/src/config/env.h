/**
 * @file config/env.h
 * @brief .env 配置文件读取与校验
 */
#pragma once

#include <filesystem>
#include <string>
#include <unordered_map>

namespace config {

/**
 * @brief 读取并校验 .env 配置文件。
 * @param path .env 文件路径。
 * @param values 配置存储。
 * @details 文件读取失败、缺少必需变量或整数配置非法时记录错误并退出进程。
 */
void init_env(const std::filesystem::path& path, std::unordered_map<std::string, std::string>& values);

}
