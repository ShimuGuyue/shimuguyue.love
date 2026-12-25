/**
 * @file crypto/argon2id/random_salt.cpp
 * @brief Argon2id 随机盐哈希实现
 */

#include "crypto/argon2id/random_salt.h"

#include <sodium.h>
#include <spdlog/spdlog.h>

namespace crypto::Argon2id {

auto hash_with_random_salt(std::string_view data) -> std::optional<std::string>
{
    spdlog::trace("正在进行 Argon2id 随机盐哈希...");
    if (data.empty())
    {
        spdlog::trace("哈希失败：输入数据为空。");
        return std::nullopt;
    }

    // 使用 libsodium 的 crypto_pwhash_str 生成随机盐哈希字符串
    // 输出格式：$argon2id$v=19$m=...,t=...,p=...$<salt>$<hash>
    std::string res(crypto_pwhash_STRBYTES, '\0');
    const auto  result = static_cast<int>(crypto_pwhash_str(
        res.data(),
        data.data(),
        data.size(),
        crypto_pwhash_OPSLIMIT_SENSITIVE,
        crypto_pwhash_MEMLIMIT_SENSITIVE
    ));

    if (result == -1)
    {
        spdlog::trace("哈希失败：系统错误。");
        return std::nullopt;
    }

    // 去除 crypto_pwhash_STRBYTES 尾部包含的 '\0'，返回紧凑字符串
    res.resize(std::char_traits<char>::length(res.data()));
    spdlog::trace("随机盐哈希完成。");
    return res;
}

auto verify_with_random_salt(std::string_view data, std::string_view hash) -> VerifyResult
{
    spdlog::trace("正在进行 Argon2id 随机盐验证...");
    if (hash.empty() || data.empty())
    {
        spdlog::trace("验证失败：输入数据或哈希值为空。");
        return VerifyResult::Mismatch;
    }

    // 使用 libsodium 的 crypto_pwhash_str_verify 验证密码与哈希是否匹配
    // 返回值：0 = 匹配成功；-1 = 密码不匹配（或哈希格式无效）；-2 = 系统错误
    const auto result = static_cast<int>(crypto_pwhash_str_verify(hash.data(), data.data(), data.size()));

    if (result == -2)
    {
        spdlog::trace("验证失败：系统错误。");
        return VerifyResult::SystemError;
    }

    if (result == -1)
    {
        spdlog::trace("验证失败：数据与哈希不匹配。");
        return VerifyResult::Mismatch;
    }

    spdlog::trace("Argon2id 随机盐验证通过。");
    return VerifyResult::Match;
}

} // namespace crypto::Argon2id
