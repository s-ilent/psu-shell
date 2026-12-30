#pragma once
/* Bounded, read-only memory access. The reader validates the request, performs
   two copies and retries a bounded number of times when they differ, so a
   concurrent writer yields an explicit unstable result instead of torn data.
   Implementation backends provide read_once(); the production backend uses
   ReadProcessMemory on the current process. */
#include <cstdint>
#include <cstring>
#include <cstddef>

namespace psu_debug
{
enum class MemStatus : unsigned char
{
    Ok,
    Invalid,
    Unmapped,
    Unstable,
    TooLarge
};
inline const char* mem_status_name(MemStatus s)
{
    switch (s)
    {
    case MemStatus::Ok:
        return "ok";
    case MemStatus::Invalid:
        return "invalid_address";
    case MemStatus::Unmapped:
        return "unmapped";
    case MemStatus::Unstable:
        return "unstable";
    default:
        return "too_large";
    }
}
class SafeMemory
{
  public:
    static constexpr uint32_t kMaxRead = 4096;
    static constexpr uint32_t kMinAddress = 0x10000u;
    virtual ~SafeMemory() = default;
    MemStatus read(uint32_t address, void* out, uint32_t length, unsigned retries = 3)
    {
        if (!out || !length || length > kMaxRead || address < kMinAddress ||
            address > 0xFFFFFFFFu - (length - 1))
            return length > kMaxRead ? MemStatus::TooLarge : MemStatus::Invalid;
        unsigned char a[kMaxRead], b[kMaxRead];
        for (unsigned attempt = 0; attempt <= retries; ++attempt)
        {
            MemStatus first = read_once(address, a, length);
            if (first != MemStatus::Ok)
                return first;
            MemStatus second = read_once(address, b, length);
            if (second != MemStatus::Ok)
                return second;
            if (std::memcmp(a, b, length) == 0)
            {
                std::memcpy(out, a, length);
                return MemStatus::Ok;
            }
        }
        return MemStatus::Unstable;
    }
    virtual MemStatus read_once(uint32_t address, void* out, uint32_t length) = 0;
};
template <class T> inline bool read_value(SafeMemory* m, uint32_t address, T& out, MemStatus* status = nullptr)
{
    if (!m)
    {
        if (status)
            *status = MemStatus::Invalid;
        return false;
    }
    MemStatus s = m->read(address, &out, sizeof(T));
    if (status)
        *status = s;
    return s == MemStatus::Ok;
}
/* Production backend (safe_memory_win32.cpp). */
SafeMemory* psu_debug_win32_memory();
struct SafeMemoryStats
{
    unsigned reads = 0, rejected = 0, unstable = 0;
};
/* Thin wrapper used by providers so tests can inject a mock backend. */
struct MemoryView
{
    SafeMemory* memory = nullptr;
    SafeMemoryStats* stats = nullptr;
    bool read(uint32_t address, void* out, uint32_t length)
    {
        if (!memory)
            return false;
        MemStatus s = memory->read(address, out, length);
        if (stats)
        {
            if (s == MemStatus::Ok)
                stats->reads++;
            else if (s == MemStatus::Unstable)
                stats->unstable++;
            else
                stats->rejected++;
        }
        return s == MemStatus::Ok;
    }
    template <class T> bool value(uint32_t address, T& out)
    {
        return read(address, &out, sizeof(T));
    }
    bool u32(uint32_t address, uint32_t& out)
    {
        return value(address, out);
    }
    bool f32(uint32_t address, float& out)
    {
        return value(address, out);
    }
};
} // namespace psu_debug
