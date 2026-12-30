#include "../settings/frame_pacer.h"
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
using psuset::FramePacer;
int main()
{
    FramePacer p;
    HOST_CHECK(p.wait_ms(0, true, false, false) == 0);
    p.rendered(0);
    HOST_CHECK(p.wait_ms(0, true, false, false) == 100);
    HOST_CHECK(p.wait_ms(0, false, false, false) == 250);
    HOST_CHECK(p.wait_ms(0, true, true, false) == 16);
    HOST_CHECK(p.wait_ms(0, true, false, true) == 16);
    HOST_CHECK(p.wait_ms(0, false, true, true) == 250);
    p.input(5);
    HOST_CHECK(p.wait_ms(5, true, false, false) == 11);
    HOST_CHECK(p.wait_ms(16, true, false, false) == 0);
    p.rendered(16);
    HOST_CHECK(p.wait_ms(20, true, false, false) == 12);
    p.rendered(400);
    HOST_CHECK(p.wait_ms(404, true, false, false) == 12);
    HOST_CHECK(p.wait_ms(405, true, false, false) == 95);
    p.request();
    HOST_CHECK(p.wait_ms(405, false, false, false) == 11);
    HOST_CHECK(p.wait_ms(416, false, false, false) == 0);
    p.rendered(416);
    HOST_CHECK(p.wait_ms(416, false, false, false) == 250);
    p.input(600);
    HOST_CHECK(p.wait_ms(600, true, false, false) == 0);
    p.rendered(600);
    HOST_CHECK(p.wait_ms(640, true, false, false) == 0);
    // Count ideal scheduled frames, not GPU/OS measurements.
    auto count = [](bool focus, bool live, bool edit)
    {
        FramePacer q;
        unsigned frames = 0;
        for (std::uint64_t t = 0; t < 10000; ++t)
            if (!q.wait_ms(t, focus, live, edit))
            {
                q.rendered(t);
                ++frames;
            }
        return frames;
    };
    HOST_CHECK(count(true, false, false) == 100);
    HOST_CHECK(count(false, false, false) == 40);
    HOST_CHECK(count(true, true, false) == 625);
    HOST_CHECK(count(true, false, true) == 625);
    // Many input notifications cannot defeat the frame cap.
    FramePacer q;
    unsigned frames = 0;
    for (std::uint64_t t = 0; t < 10000; ++t)
    {
        q.input(t);
        if (!q.wait_ms(t, true, false, false))
        {
            q.rendered(t);
            ++frames;
        }
    }
    HOST_CHECK(frames == 625);
    // 64-bit timestamps cross the 32-bit Windows tick rollover unchanged.
    FramePacer wrap;
    const std::uint64_t start = 0xfffffff0ull;
    wrap.input(start);
    wrap.rendered(start);
    HOST_CHECK(wrap.wait_ms(start + 15, true, false, false) == 1);
    HOST_CHECK(wrap.wait_ms(start + 16, true, false, false) == 0);
    std::puts("Settings pacing: idle 100/40, active 625 ideal frames per 10 s, redraw, burst, focus, input flood and "
              "long uptime PASS");
}
