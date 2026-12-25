/**
 * @file config/cache.h
 * @brief 各项公开接口缓存有效期（conf/cache.yml）配置
 */
#pragma once

#include <string>
#include <unordered_map>

namespace config {

/**
 * @brief 加载并校验 conf/cache.yml。
 * @details 在 conf/ 目录（由 find_conf_dir() 统一查找）内读取 cache.yml；
 *          文件缺失、字段缺失或数值非法时打印错误并 exit(1)。
 *          校验通过的有效期写入配置项存储，键名见下（单位：秒）：
 *            categories → CACHE_TTL_CATEGORIES  分类列表
 *            tags       → CACHE_TTL_TAGS        标签列表
 *            blogs      → CACHE_TTL_BLOGS       博客列表
 *            blog       → CACHE_TTL_BLOG        博客详情
 *            images     → CACHE_TTL_IMAGES      照片墙
 * @param values 配置项存储，初始化时写入。
 */
void init_cache(std::unordered_map<std::string, std::string>& values);

} // namespace config
