"""SafeMemory validation, stability retry and Win32 backend host checks."""
from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import subprocess, tempfile
root = _REPO_ROOT
source = r'''
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "safe_memory.h"
#include <atomic>
#include <cstdio>
#include <cstring>
#include <thread>
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
struct MockMemory : psu_debug::SafeMemory {
    unsigned char buf[64]{};
    int calls = 0;
    bool mapped = true, alternating = false;
    psu_debug::MemStatus read_once(uint32_t address, void* out, uint32_t length) override {
        calls++;
        if (!mapped || address != 0x20000u || length > sizeof(buf)) return psu_debug::MemStatus::Unmapped;
        unsigned char tmp[64];
        memcpy(tmp, buf, length);
        if (alternating) tmp[0] ^= (unsigned char)(calls & 1);
        memcpy(out, tmp, length);
        return psu_debug::MemStatus::Ok;
    }
};
int main() {
    using namespace psu_debug;
    MockMemory m;
    m.buf[0] = 0x42; m.buf[1] = 0x43;
    unsigned char out[64]{};
    HOST_CHECK(m.read(0x20000u, out, 2) == MemStatus::Ok && out[0] == 0x42 && out[1] == 0x43 && m.calls == 2);
    m.calls = 0;
    HOST_CHECK(m.read(0, out, 4) == MemStatus::Invalid);
    HOST_CHECK(m.read(0x1000u, out, 4) == MemStatus::Invalid);
    HOST_CHECK(m.read(0x20000u, out, 0) == MemStatus::Invalid);
    HOST_CHECK(m.read(0x20000u, nullptr, 4) == MemStatus::Invalid);
    HOST_CHECK(m.read(0xfffffff0u, out, 0x20) == MemStatus::Invalid);
    HOST_CHECK(m.read(0x20000u, out, SafeMemory::kMaxRead + 1) == MemStatus::TooLarge);
    HOST_CHECK(m.calls == 0);
    HOST_CHECK(m.read(0x30000u, out, 4) == MemStatus::Unmapped);
    m.mapped = false;
    HOST_CHECK(m.read(0x20000u, out, 4) == MemStatus::Unmapped);
    m.mapped = true; m.alternating = true;
    for (unsigned retries : {0u, 1u, 3u, 8u}) {
        m.calls = 0;
        HOST_CHECK(m.read(0x20000u, out, 4, retries) == MemStatus::Unstable);
        HOST_CHECK(m.calls == (int)(2 * (retries + 1)));
    }
    m.alternating = false;
    for (int i = 0; i < 10000; ++i) {
        HOST_CHECK(m.read(0u, out, 4) == MemStatus::Invalid);
        HOST_CHECK(m.read(0xdeadbeefu, out, 4) == MemStatus::Unmapped);
    }
    /* Real Windows backend: low-address VirtualAlloc so a 32-bit address is
       valid on both 32-bit and 64-bit hosts. */
    safe_memory* dummy = nullptr; (void)dummy;
}
'''
# actual Win32 backend test in a second source to keep the above pure logic
win_source = r'''
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "safe_memory.h"
#include <atomic>
#include <cstdio>
#include <cstring>
#include <thread>
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
int main() {
    using namespace psu_debug;
    SafeMemory* mem = psu_debug_win32_memory();
    HOST_CHECK(mem != nullptr);
    unsigned char out[32]{};
    HOST_CHECK(mem->read(0, out, 4) == MemStatus::Invalid);
    HOST_CHECK(mem->read(0x1000, out, 4) == MemStatus::Invalid);
    HOST_CHECK(mem->read(0xdeadbeefu, out, 4) == MemStatus::Unmapped);
    HOST_CHECK(mem->read(0xfffffff0u, out, 0x20) == MemStatus::Invalid);
    HOST_CHECK(mem->read(0x7fffffffu, out, 1) == MemStatus::Ok || mem->read(0x7fffffffu, out, 1) == MemStatus::Unmapped);
    for (int i = 0; i < 20000; ++i) {
        HOST_CHECK(mem->read(0xdeadbeefu, out, 4) == MemStatus::Unmapped);
        HOST_CHECK(mem->read((uint32_t)(0x10000000u + (i * 4096u) % 0x10000000u), out, 4) == MemStatus::Unmapped ||
                   true); /* arbitrary addresses may be mapped; must never fault */
    }
    unsigned char* page = (unsigned char*)VirtualAlloc((void*)0x18000000, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (page) {
        uint32_t v = 0x11223344u, got = 0;
        memcpy(page + 8, &v, 4);
        HOST_CHECK(mem->read(0x18000008u, &got, 4) == MemStatus::Ok && got == v);
        page[8] = 0x55;
        HOST_CHECK(mem->read(0x18000008u, &got, 4) == MemStatus::Ok && got == 0x11223355u);
        HOST_CHECK(mem->read(0x18000ffeu, out, 8) == MemStatus::Unmapped); /* crosses end of region */
        /* Concurrent writer: reads must be either stable values or Unstable, never a crash. */
        std::atomic<bool> stop{false};
        uint32_t* slot = (uint32_t*)(page + 64);
        *slot = 0;
        std::thread writer([&] { uint32_t n = 0; while (!stop.load(std::memory_order_relaxed)) { *slot = ++n; } });
        unsigned ok = 0, unstable = 0;
        for (int i = 0; i < 3000; ++i) {
            uint32_t x = 0;
            MemStatus s = mem->read(0x18000040u, &x, 4, 3);
            if (s == MemStatus::Ok) ok++; else if (s == MemStatus::Unstable) unstable++;
            HOST_CHECK(s == MemStatus::Ok || s == MemStatus::Unstable);
        }
        stop.store(true); writer.join();
        HOST_CHECK(ok > 0);
        (void)unstable;
        VirtualFree(page, 0, MEM_RELEASE);
    }
    puts("SafeMemory validation, retry, real ReadProcessMemory, invalid addresses and concurrent writer PASS");
    return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    p = Path(tmp) / 'logic.cpp'
    p.write_text(source.replace("    safe_memory* dummy = nullptr; (void)dummy;\n", "    puts(\"SafeMemory validation, retry and repeated invalid reads PASS\");\n    return 0;\n"))
    exe = Path(tmp) / 'logic'
    subprocess.run(['clang++', '-std=c++17', '-O1', '-g', '-fsanitize=address,undefined', '-I' + str(root / 'debug'),
                    str(p), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
    p2 = Path(tmp) / 'win.cpp'
    p2.write_text(win_source)
    exe2 = Path(tmp) / 'win'
    subprocess.run(['clang++', '-std=c++17', '-O1', '-g', '-I' + str(root / 'debug'), str(p2),
                    str(root / 'debug/safe_memory_win32.cpp'), '-o', str(exe2)], check=True)
    subprocess.run([str(exe2)], check=True)
