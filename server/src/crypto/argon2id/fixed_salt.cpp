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

/**
 * @brief 将 hex 字符转换为半字节值。
 * @param c hex 字符。
 * @return 转换成功返回 0 ~ 15；
 *         无效字符返回 std::nullopt。
 */
auto hex_char_to_nibble(char c) -> std::optional<int>
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return std::nullopt;
}

/**
 * @brief 将 hex 字符串解码为盐值字节数组。
 * @param hex  hex 编码字符串（长度须为盐值字节数的两倍）。
 * @param salt 输出盐值字节数组。
 * @return 解码成功返回 true；
 *         失败返回 false。
 */
auto hex_to_salt(std::string_view hex, std::array<unsigned char, crypto_pwhash_SALTBYTES>& salt) -> bool
{
    if (hex.size() != salt.size() * 2)
        return false;

    for (std::size_t i{ 0 }; i < salt.size(); ++i)
    {
        const auto hi = hex_char_to_nibble(hex[i * 2]);
        const auto lo = hex_char_to_nibble(hex[i * 2 + 1]);
        if (hi.has_value() && lo.has_value())
            salt[i] = static_cast<unsigned char>((hi.value() << 4) | lo.value());
        else
            return false;
    }
    return true;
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
    std::array<unsigned char, crypto_pwhash_SALTBYTES> salt{ };
    const auto salt_hex = config::config()["FIXED_SALT"];
    if (!hex_to_salt(salt_hex, salt))
    {
        spdlog::trace("哈希失败：FIXED_SALT 格式无效。");
        return std::nullopt;
    }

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
