/**
 * @file crypto/argon2id/fixed_salt.h
 * @brief Argon2id 固定盐哈希工具 — 基于 libsodium
 */
#pragma once

#include <optional>
#include <string>
#include <string_view>

/**
 * @namespace crypto::Argon2id
 * @brief Argon2id 密码哈希工具命名空间。
 * @details 固定盐哈希使用固定盐值（crypto_pwhash 低级 API），输出 hex 编码字符串，
 *          安全参数使用 SENSITIVE 级别（~1 GB 内存，~2 秒耗时）。
 */
namespace crypto::Argon2id {

/**
 * @brief 对明文数据进行固定盐哈希。
 * @details 盐值从环境变量 FIXED_SALT 读取（32 位 hex），
 *          同一 key 永远产生相同哈希值。
 * @param data 明文数据。
 * @return 成功返回编码后的哈希字符串，
 *         失败返回 std::nullopt。
 */
[[nodiscard]] auto hash_with_fixed_salt(std::string_view data) -> std::optional<std::string>;

} // namespace crypto::Argon2id
