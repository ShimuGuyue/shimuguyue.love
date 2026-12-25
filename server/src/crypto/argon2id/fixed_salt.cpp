/**
 * @file crypto/argon2id/fixed_salt.cpp
 * @brief Argon2id 固定盐哈希实现
 */

#include "crypto/argon2id/fixed_salt.h"

#include <array>
#include <cstddef>
#include <optional>

#include <sodium.h>
#include <spdlog/spdlog.h>

#include "config/config.h"
#include "config/env.h"

namespace {

/**
 * @brief 将二进制数据转换为 hex 字符串。
 * @param data 二进制数据指针。
 * @param len  数据长度。
 * @return hex 编码字符串。
 */
auto bin_to_hex(const unsigned char* data, std::size_t len) -> std::string
{
    static constexpr char hex_chars[] = "0123456789abcdef";
    std::string result(len * 2, '\0');
    for (std::size_t i{ 0 }; i < len; ++i)
    {
        result[i * 2]     = hex_chars[(data[i] >> 4) & 0x0f];
        result[i * 2 + 1] = hex_chars[ data[i]       & 0x0f];
    }
    return result;
}

} // namespace



namespace crypto::Argon2id {

auto hash_with_fixed_salt(std::string_view data) -> std::optional<std::string>
{
    spdlog::trace("正在进行 Argon2id 固定盐哈希...");
    if (data.empty())
    {
        spdlog::trace("哈希失败：输入数据为空。");
        return std::nullopt;
    }

    // 使用环境变量 FIXED_SALT 指定的盐值进行确定性哈希，输出为 32 字节二进制
    // crypto_pwhash_BYTES = 32（libsodium 固定值；unofficial-sodium 未导出该宏）
    const auto salt = config::hex_to_salt(config::get("FIXED_SALT"));

    std::array<unsigned char, 32> hash_out{ };

    const auto result = static_cast<int>(crypto_pwhash(
        hash_out.data(),
        hash_out.size(),
        data.data(),
        data.size(),
        salt.data(),
        crypto_pwhash_OPSLIMIT_SENSITIVE,
        crypto_pwhash_MEMLIMIT_SENSITIVE,
        crypto_pwhash_ALG_DEFAULT
    ));

    if (result == -1)
    {
        spdlog::trace("哈希失败：系统错误。");
        return std::nullopt;
    }

    // 将二进制哈希输出转为 hex 字符串便于存储
    spdlog::trace("固定盐哈希完成。");
    return bin_to_hex(hash_out.data(), hash_out.size());
}

} // namespace crypto::Argon2id
