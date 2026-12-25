/**
 * @file config/yaml.h
 * @brief YAML 配置文件读取工具
 */
#pragma once

#include <filesystem>
#include <string_view>

#include <yaml-cpp/yaml.h>

/**
 * @namespace config
 * @brief 配置加载与存储。
 */
namespace config {

/**
 * @brief 加载 YAML 配置文件。
 * @param path YAML 文件路径。
 * @return 解析后的 YAML 根节点；解析失败时打印错误并终止程序。
 */
[[nodiscard]] auto load_yaml_file(const std::filesystem::path& path) -> YAML::Node;

/**
 * @brief 读取并校验 YAML 字段为正整数。
 * @param root     YAML 根节点。
 * @param field    字段名。
 * @param filename 配置文件名（用于错误消息）。
 * @return 字段值；字段缺失、非整数或非正整数时打印错误并终止程序。
 */
[[nodiscard]] auto read_positive_integer(
    const YAML::Node& root,
    const char*       field,
    std::string_view  filename
) -> int;

} // namespace config
