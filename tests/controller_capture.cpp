#include "../settings/controller_capture.h"
#include <cassert>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <iostream>
using namespace psupad;
int main()
{
    Capture c;
    c.begin(7, 100);
    HOST_CHECK(!c.sample(7, 100, 2, true));
    HOST_CHECK(!c.sample(7, 110, 0, true));
    HOST_CHECK(!c.sample(7, 120, 3, true));
    HOST_CHECK(!c.sample(7, 200, 1, true));
    HOST_CHECK(!c.sample(7, 210, 0, true));
    HOST_CHECK(!c.sample(7, 220, 1u << 27, true));
    HOST_CHECK(!c.sample(7, 254, 1u << 27, true));
    HOST_CHECK(c.sample(7, 255, 1u << 27, true) == 28 && !c.device);
    c.begin(7, 0xfffffff0);
    c.sample(7, 0xfffffff1, 0, true);
    c.sample(7, 0xfffffff2, 1, true);
    HOST_CHECK(c.sample(7, 0x15, 1, true) == 1);
    c.begin(7, 10);
    c.sample(7, 11, 0, true);
    HOST_CHECK(!c.sample(8, 20, 1, true) && !c.device);
    c.begin(7, 10);
    HOST_CHECK(!c.sample(7, 20, 1, false) && !c.device);
    c.begin(7, 10);
    HOST_CHECK(!c.sample(7, 10010, 0, true) && !c.device);
    // Every SDL button/trigger source must arm after release, survive
    // GetTickCount wrap and require stability.
    for (unsigned source = 1; source <= 28; ++source)
    {
        const auto bits = std::uint32_t(1) << (source - 1);
        c.begin(7, 0xfffffff0u);
        HOST_CHECK(!c.sample(7, 0xfffffff1u, bits, true));
        HOST_CHECK(!c.sample(7, 0xfffffff2u, 0, true));
        HOST_CHECK(!c.sample(7, 0xfffffff3u, bits, true));
        HOST_CHECK(!c.sample(7, 0x15u, bits, true));
        HOST_CHECK(c.sample(7, 0x16u, bits, true) == source && !c.device);
    }
    const std::string g = "1234567890abcdef1234567890abcdef", h = "2234567890abcdef1234567890abcdef";
    std::vector<std::string> v(20);
    v[0] = "b1";
    v[1] = "b2";
    v[10] = "h0.1";
    v[14] = "a0~";
    v[15] = "a1";
    v[18] = "+a2";
    v[19] = "b7";
    auto s = mapping(g, "Pad,\nUSB", {8, 3, 1}, v);
    HOST_CHECK(s ==
           g + ",Pad__USB,a:b1,b:b2,dpup:h0.1,leftx:a0~,lefty:a1,lefttrigger:+a2,righttrigger:b7,platform:Windows,");
    auto old = "# comment\r\n" + g + ",old,a:b0,\n" + h + ",other,a:b3,\n" + g + ",duplicate,a:b4,\n";
    auto next = upsert(old, s);
    HOST_CHECK(next == "# comment\r\n" + h + ",other,a:b3,\n" + s + "\n");
    HOST_CHECK(upsert(next, s) == next);
    v[0] = v[1];
    try
    {
        mapping(g, "pad", {8, 3, 1}, v);
        HOST_CHECK(false);
    }
    catch (const std::runtime_error&)
    {
    }
    v[0] = "b1";
    v[14] = "b0";
    try
    {
        mapping(g, "pad", {8, 3, 1}, v);
        HOST_CHECK(false);
    }
    catch (const std::runtime_error&)
    {
    }
    HOST_CHECK(!guid_valid(std::string(32, '0')));
    try
    {
        upsert(next, s + "\nnew");
        HOST_CHECK(false);
    }
    catch (const std::runtime_error&)
    {
    }
    std::cout << "capture release/chord/stability, timeout/wrap, focus/device change, raw mapping validation and GUID "
                 "replacement PASS\n";
}
