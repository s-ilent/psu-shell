#pragma once
#include <windows.h>
#include <limits>
#include <stdexcept>
#include <string>

static std::wstring wide(const std::string& s)
{
    if (s.empty())
        return {};
    if (s.size() > static_cast<std::size_t>((std::numeric_limits<int>::max)()))
        throw std::runtime_error("UTF-8 input too large");
    const int size = static_cast<int>(s.size());
    const int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), size, nullptr, 0);
    if (!n)
        throw std::runtime_error("Invalid UTF-8");
    std::wstring out(n, L'\0');
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), size, out.data(), n) != n)
        throw std::runtime_error("UTF-8 conversion failed");
    return out;
}

static std::string utf8(const std::wstring& s)
{
    if (s.empty())
        return {};
    if (s.size() > static_cast<std::size_t>((std::numeric_limits<int>::max)()))
        throw std::runtime_error("Unicode input too large");
    const int size = static_cast<int>(s.size());
    const int n = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, s.data(), size, nullptr, 0, nullptr, nullptr);
    if (!n)
        throw std::runtime_error("Invalid Unicode");
    std::string out(n, '\0');
    if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, s.data(), size, out.data(), n, nullptr, nullptr) != n)
        throw std::runtime_error("Unicode conversion failed");
    return out;
}
