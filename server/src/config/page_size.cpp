/**
 * @file config/page_size.cpp
 * @brief 各分页列表每页条数（conf/page_size.yml）配置加载实现
 */

#include "config/page_size.h"

#include <string>
#include <unordered_map>

#include <spdlog/spdlog.h>

#include "config/config.h"
#include "config/yaml.h"

namespace config {

void init_page_size(std::unordered_map<std::string, std::string>& values)
{
    spdlog::trace("正在加载 conf/page_size.yml 分页配置...");

    const auto path = config::find_config_file("page_size.yml");
    const auto root = config::load_yaml_file(path);

    // 校验通过的每页条数写入配置项存储
    values.insert_or_assign(
        "BLOGS_PAGESIZE",
        std::to_string(config::read_positive_integer(root, "blogs", "page_size.yml"))
    );

    spdlog::trace("conf/page_size.yml 分页配置加载完成。");
}

} // namespace config
