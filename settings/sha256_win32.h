#pragma once
#include <windows.h>
#include <bcrypt.h>
#include <array>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace psuset
{
inline std::string sha256(std::string_view data)
{
    if (data.size() > (std::numeric_limits<ULONG>::max)())
        throw std::runtime_error("SHA-256 input too large");

    BCRYPT_ALG_HANDLE raw_algorithm = nullptr;
    if (BCryptOpenAlgorithmProvider(&raw_algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0)
        throw std::runtime_error("SHA-256 unavailable");
    const auto close_algorithm = [](BCRYPT_ALG_HANDLE handle) { BCryptCloseAlgorithmProvider(handle, 0); };
    const std::unique_ptr<void, decltype(close_algorithm)> algorithm(raw_algorithm, close_algorithm);

    DWORD object_size = 0, got = 0;
    if (BCryptGetProperty(algorithm.get(), BCRYPT_OBJECT_LENGTH, reinterpret_cast<PUCHAR>(&object_size),
                          sizeof(object_size), &got, 0) < 0 ||
        got != sizeof(object_size) || !object_size)
        throw std::runtime_error("SHA-256 setup failed");

    // The hash must be destroyed before its caller-owned object buffer.
    std::vector<unsigned char> object(object_size);
    BCRYPT_HASH_HANDLE raw_hash = nullptr;
    if (BCryptCreateHash(algorithm.get(), &raw_hash, object.data(), object_size, nullptr, 0, 0) < 0)
        throw std::runtime_error("SHA-256 setup failed");
    const auto destroy_hash = [](BCRYPT_HASH_HANDLE handle) { BCryptDestroyHash(handle); };
    const std::unique_ptr<void, decltype(destroy_hash)> hash(raw_hash, destroy_hash);

    std::array<unsigned char, 32> digest{};
    if (BCryptHashData(hash.get(), reinterpret_cast<PUCHAR>(const_cast<char*>(data.data())),
                       static_cast<ULONG>(data.size()), 0) < 0 ||
        BCryptFinishHash(hash.get(), digest.data(), static_cast<ULONG>(digest.size()), 0) < 0)
        throw std::runtime_error("SHA-256 failed");

    std::string result(digest.size() * 2, '0');
    constexpr char hex[] = "0123456789abcdef";
    for (std::size_t i = 0; i < digest.size(); ++i)
    {
        result[2 * i] = hex[digest[i] >> 4];
        result[2 * i + 1] = hex[digest[i] & 15];
    }
    return result;
}
} // namespace psuset
