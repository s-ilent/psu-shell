/* Production SafeMemory backend. ReadProcessMemory reports invalid addresses
   through its return value, so a stale engine pointer cannot raise an
   in-process access violation. */
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "safe_memory.h"

namespace psu_debug
{
class Win32SafeMemory final : public SafeMemory
{
  public:
    MemStatus read_once(uint32_t address, void* out, uint32_t length) override
    {
        SIZE_T got = 0;
        if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<LPCVOID>(static_cast<uintptr_t>(address)), out,
                               length, &got))
            return MemStatus::Unmapped;
        return got == length ? MemStatus::Ok : MemStatus::Unmapped;
    }
};
SafeMemory* psu_debug_win32_memory()
{
    static Win32SafeMemory memory;
    return &memory;
}
} // namespace psu_debug
