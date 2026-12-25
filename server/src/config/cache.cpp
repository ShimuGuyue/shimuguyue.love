/**
 * @file config/cache.cpp
 * @brief 各项公开接口缓存有效期（conf/cache.yml）配置加载实现
 */

#include "config/cache.h"

#include <string>
#include <unordered_map>

#include <spdlog/spdlog.h>

#include "config/config.h"
#include "config/yaml.h"

namespace config {

void init_cache(std::unordered_map<std::string, std::string>& values)
{
    spdlog::trace("正在加载 conf/cache.yml 缓存有效期配置...");

    const auto path = config::find_config_file("cache.yml");
    const auto root = config::load_yaml_file(path);

    // 校验通过的有效期写入配置项存储
    values.insert_or_assign(
        "CACHE_TTL_CATEGORIES",
        std::to_string(config::read_positive_integer(root, "categories", "cache.yml"))
    );
    values.insert_or_assign(
        "CACHE_TTL_TAGS",
        std::to_string(config::read_positive_integer(root, "tags",       "cache.yml"))
    );
    values.insert_or_assign(
        "CACHE_TTL_BLOGS",
        std::to_string(config::read_positive_integer(root, "blogs",      "cache.yml"))
    );
    values.insert_or_assign(
        "CACHE_TTL_BLOG",
        std::to_string(config::read_positive_integer(root, "blog",       "cache.yml"))
    );
    values.insert_or_assign(
        "CACHE_TTL_IMAGES",
        std::to_string(config::read_positive_integer(root, "images",     "cache.yml"))
    );

    spdlog::trace("conf/cache.yml 缓存有效期配置加载完成。");
}

} // namespace config
