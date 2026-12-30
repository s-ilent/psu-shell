#pragma once
#include <array>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
namespace psuset
{
inline constexpr std::size_t exe_size = 6051328, resolution_offset = 0x45892c;
inline constexpr char offline_hash[] = "fce00174c5f953bf800a95d0f07bb6369b8a688cc5946559cbca35451c574366";
using Modes = std::array<std::uint32_t, 12>;
template <class Hash> inline Modes read_modes(std::string data, Hash hash)
{
    if (data.size() != exe_size)
        throw std::runtime_error("Unsupported executable size.");
    Modes modes{};
    for (std::size_t i = 0; i < modes.size(); ++i)
    {
        for (unsigned b = 0; b < 4; ++b)
            modes[i] |= std::uint32_t(static_cast<unsigned char>(data[resolution_offset + 4 * i + b])) << (8 * b);
    }
    data.replace(resolution_offset, 48, 48, '\0');
    if (hash(std::string_view(data)) != offline_hash)
        throw std::runtime_error("Unsupported offline executable fingerprint.");
    for (auto n : modes)
        if (n < 320 || n > 16384)
            throw std::runtime_error("Invalid executable resolution dimensions.");
    return modes;
}
} // namespace psuset
