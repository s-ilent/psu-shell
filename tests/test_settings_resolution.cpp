#include "../settings/resolution.h"
#include <cassert>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <cstdio>
int main()
{
    using namespace psuset;
    const Modes expected{640, 480, 800, 600, 1024, 768, 1280, 960, 1280, 1024, 1280, 720};
    std::string exe(exe_size, '\x5a');
    auto write = [&](std::size_t i, unsigned value)
    {
        for (unsigned b = 0; b < 4; ++b)
            exe[resolution_offset + 4 * i + b] = char((value >> (8 * b)) & 255);
    };
    for (std::size_t i = 0; i < expected.size(); ++i)
        write(i, expected[i]);
    int hash_calls = 0;
    auto hash = [&](std::string_view masked)
    {
        ++hash_calls;
        HOST_CHECK(masked.size() == exe_size);
        for (std::size_t i = 0; i < 48; ++i)
            HOST_CHECK(masked[resolution_offset + i] == 0);
        HOST_CHECK(masked[resolution_offset - 1] == '\x5a' && masked[resolution_offset + 48] == '\x5a');
        return std::string(offline_hash);
    };
    HOST_CHECK(read_modes(exe, hash) == expected && hash_calls == 1);
    write(10, 3840);
    write(11, 2160);
    auto changed = read_modes(exe, hash);
    HOST_CHECK(changed[10] == 3840 && changed[11] == 2160 && hash_calls == 2);
    auto reject = [&](auto&& f)
    {
        bool failed = false;
        try
        {
            f();
        }
        catch (const std::runtime_error&)
        {
            failed = true;
        }
        HOST_CHECK(failed);
    };
    reject([&] { read_modes(exe.substr(1), hash); });
    HOST_CHECK(hash_calls == 2);
    reject([&] { read_modes(exe, [](std::string_view) { return std::string("wrong"); }); });
    write(0, 319);
    reject([&] { read_modes(exe, hash); });
    write(0, 16385);
    reject([&] { read_modes(exe, hash); });
    std::puts(
        "Resolution reader: masked hash span, six little-endian slots, modified dimensions and rejection guards PASS");
}
