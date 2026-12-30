#include "../settings/raw_wizard.h"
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
    RawLayout r{64, 16, 8};
    RawSample base, s;
    base.axes[4] = -32768;
    base.axes[5] = 32767;
    s = base;
    RawWizard w;
    w.begin(7, r, 100);
    s.buttons[0] = 1;
    w.sample(7, 100, s, true);
    w.sample(7, 500, s, true);
    HOST_CHECK(!w.baseline_ready);
    s = base;
    w.sample(7, 510, s, true);
    w.sample(7, 810, s, true);
    HOST_CHECK(w.baseline_ready && !w.armed);
    w.sample(7, 820, s, true);
    w.sample(7, 940, s, true);
    HOST_CHECK(w.armed);
    s.buttons[63] = 1;
    w.sample(7, 950, s, true);
    w.sample(7, 1029, s, true);
    HOST_CHECK(w.step == 0);
    w.sample(7, 1030, s, true);
    HOST_CHECK(w.step == 1 && w.bindings[0] == "b63");
    w.sample(7, 1200, s, true);
    HOST_CHECK(!w.armed);
    s = base;
    w.sample(7, 1210, s, true);
    w.sample(7, 1330, s, true);
    s.buttons[63] = 1;
    w.sample(7, 1340, s, true);
    w.sample(7, 1420, s, true);
    HOST_CHECK(w.step == 1 && !w.armed);
    s = base;
    w.sample(7, 1430, s, true);
    w.sample(7, 1550, s, true);
    s.buttons[1] = 1;
    w.sample(7, 1560, s, true);
    w.sample(7, 1640, s, true);
    HOST_CHECK(w.step == 2 && w.bindings[1] == "b1");
    w.skip(1650);
    HOST_CHECK(w.step == 3);
    w.sample(8, 1660, s, true);
    HOST_CHECK(!w.device && !w.finished);
    s = base;
    s.hats[7] = 3;
    HOST_CHECK(raw_candidate(s, base, r, 10).empty());
    s.hats[7] = 2;
    HOST_CHECK(raw_candidate(s, base, r, 11) == "h7.2");
    s = base;
    s.axes[0] = -24000;
    HOST_CHECK(raw_candidate(s, base, r, 14) == "a0~");
    HOST_CHECK(raw_candidate(s, base, r, 10) == "-a0");
    HOST_CHECK(raw_candidate(s, base, r, 18) == "-a0");
    s = base;
    s.axes[4] = 32000;
    HOST_CHECK(raw_candidate(s, base, r, 18) == "a4");
    s = base;
    s.axes[5] = -32000;
    HOST_CHECK(raw_candidate(s, base, r, 19) == "a5~");
    s.buttons[2] = 1;
    HOST_CHECK(raw_candidate(s, base, r, 19).empty());
    HOST_CHECK(raw_conflict("a2~", "+a2") && !raw_conflict("+a2", "-a2") && !raw_conflict("h0.1", "h0.2"));
    w.begin(1, r, 0xfffffff0u);
    w.sample(1, 0xfffffff0u, base, true);
    w.sample(1, 284, base, true);
    HOST_CHECK(w.baseline_ready);
    w.skip(285);
    HOST_CHECK(w.step == 0);
    w.sample(1, 20000, base, true);
    HOST_CHECK(!w.device);
    w.begin(1, {65, 1, 1}, 0);
    HOST_CHECK(!w.device);
    w.begin(1, r, 0);
    w.sample(1, 0, base, true);
    w.sample(1, 300, base, true);
    w.step = 2;
    for (unsigned i = 2; i < 20; ++i)
        w.skip(400 + i);
    HOST_CHECK(w.finished && !w.device &&
           w.step == 20); // Complete every step with a realistic raw device: twelve buttons, a hat,
    // four centered stick axes and two opposite-endpoint trigger axes.
    RawLayout all{12, 6, 1};
    w.begin(5, all, 0);
    w.sample(5, 0, base, true);
    w.sample(5, 300, base, true);
    unsigned t = 310;
    for (unsigned step = 0; step < 20; ++step)
    {
        HOST_CHECK(w.step == step && w.device);
        w.sample(5, t, base, true);
        w.sample(5, t + 120, base, true);
        HOST_CHECK(w.armed);
        s = base;
        if (step < 10)
            s.buttons[step] = 1;
        else if (step < 14)
        {
            constexpr unsigned hats[] = {1, 2, 4, 8};
            s.hats[0] = hats[step - 10];
        }
        else if (step < 18)
            s.axes[step - 14] = step % 2 ? -30000 : 30000;
        else
            s.axes[step - 14] = step == 18 ? 30000 : -30000;
        if (step == 0)
        {
            s.buttons[11] = 1;
            w.sample(5, t + 130, s, true);
            HOST_CHECK(!w.armed);
            s.buttons[11] = 0;
            w.sample(5, t + 220, s, true);
            HOST_CHECK(w.step == 0 && !w.armed);
            t += 230;
            w.sample(5, t, base, true);
            w.sample(5, t + 120, base, true);
            HOST_CHECK(w.armed);
        }
        w.sample(5, t + 130, s, true);
        w.sample(5, t + 210, s, true);
        HOST_CHECK(w.step == step + 1);
        t += 220;
    }
    HOST_CHECK(w.finished && w.step == 20 && !w.device);
    auto line = mapping("1234567890abcdef1234567890abcdef", "Complete pad", all, w.bindings);
    HOST_CHECK(line == "1234567890abcdef1234567890abcdef,Complete "
                   "pad,a:b0,b:b1,x:b2,y:b3,back:b4,start:b5,leftstick:b6,rightstick:b7,leftshoulder:b8,rightshoulder:"
                   "b9,dpup:h0.1,dpright:h0.2,dpdown:h0.4,dpleft:h0.8,leftx:a0,lefty:a1~,rightx:a2,righty:a3~,"
                   "lefttrigger:a4,righttrigger:a5~,platform:Windows,");
    std::cout << "Raw wizard baseline, neutral rearm, stability, conflicts, hats, half/full/inverted axes, chords, "
                 "skip, disconnect and timeout PASS\n";
}
