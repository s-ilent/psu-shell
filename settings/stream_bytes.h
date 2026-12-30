#pragma once
#include <array>
#include <istream>
#include <stdexcept>
#include <string>

namespace psuset
{
inline std::string read_stream_bytes(std::istream& in)
{
    std::array<char, 16384> block;
    std::string out;
    for (;;)
    {
        in.read(block.data(), static_cast<std::streamsize>(block.size()));
        if (in.bad() || (!in.eof() && in.fail()))
            throw std::runtime_error("File read failed.");
        out.append(block.data(), static_cast<std::size_t>(in.gcount()));
        if (in.eof())
            return out;
    }
}
inline std::string read_exact_bytes(std::istream& in, std::size_t size)
{
    std::string data(size, '\0');
    in.read(data.data(), static_cast<std::streamsize>(size));
    if (in.bad() || (!in.eof() && in.fail()))
        throw std::runtime_error("File read failed.");
    if (static_cast<std::size_t>(in.gcount()) != size)
        throw std::runtime_error("Unsupported executable size.");
    const auto extra = in.get();
    if (in.bad() || (!in.eof() && in.fail()))
        throw std::runtime_error("File read failed.");
    if (extra != std::char_traits<char>::eof() || !in.eof())
        throw std::runtime_error("Unsupported executable size.");
    return data;
}
} // namespace psuset
