/**
 * @file config/env.h
 * @brief 环境变量（conf/.env）加载与初始化
 */
#pragma once

#include <array>
#include <string>
#include <string_view>
#include <unordered_map>

#include <sodium.h>

namespace config {

/**
 * @brief 从 conf/.env 文件读取并存储全部必需环境变量。
 * @details 未设置或无效则打印错误并调用 std::exit(1)。
 * @param values 配置项存储，初始化时写入。
 */
void init_env(std::unordered_map<std::string, std::string>& values);

/**
 * @brief 将 hex 字符串解码为盐值字节数组。
 * @param hex hex 编码字符串（长度须为盐值字节数的两倍）。
 * @return 盐值字节数组；长度非法或包含非十六进制字符时打印错误并终止程序，
 *         初始化过程中调用一次该函数以确保能够直接返回合法值。
 */
[[nodiscard]] auto hex_to_salt(std::string_view hex)
    -> std::array<unsigned char, crypto_pwhash_SALTBYTES>;

} // namespace config
