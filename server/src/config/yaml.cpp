/**
 * @file config/yaml.cpp
 * @brief YAML 配置文件读取工具实现
 */

#include "config/yaml.h"

#include <cstdlib>
#include <filesystem>
#include <string>
#include <string_view>

#include <spdlog/spdlog.h>

namespace {

/**
 * @brief 加载 YAML 配置文件。
 * @param path YAML 文件路径。
 * @return YAML 根节点；解析失败时打印错误并终止程序。
 */
[[nodiscard]] auto load_yaml_node(const std::filesystem::path& path) -> YAML::Node
{
    try
    {
        return YAML::LoadFile(path.string());
    }
    catch (const YAML::Exception& e)
    {
        spdlog::error("解析 {} 失败：{}", path.filename().string(), e.what());
        std::exit(1);
    }
}

} // namespace



namespace config {

auto load_yaml_file(const std::filesystem::path& path) -> YAML::Node
{
    return load_yaml_node(path);
}

auto read_positive_integer(
    const YAML::Node& root,
    const char* field,
    std::string_view filename
) -> int
{
    const YAML::Node node = root[field];
    if (!node || !node.IsScalar())
    {
        spdlog::error("conf/{} 缺少字段 {}！", filename, field);
        std::exit(1);
    }
    int value{ 0 };
    if (!YAML::convert<int>::decode(node, value) || value <= 0)
    {
        spdlog::error("conf/{} 字段 {} 必须是正整数！", filename, field);
        std::exit(1);
    }
    return value;
}

} // namespace config
