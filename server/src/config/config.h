/**
 * @file config/config.h
 * @brief 配置统一初始化入口
 */
#pragma once

#include <string>

namespace config {

/**
 * @brief 获取配置项的值。
 * @param key 配置项键名。
 * @return 配置项的值；不存在时返回空字符串。
 */
[[nodiscard]] auto get(const std::string& key) -> const std::string&;

/**
 * @brief 统一初始化配置。
 * @details 读取并校验 conf/.env；配置缺失或非法时记录错误并退出进程。
 */
void init();

}
