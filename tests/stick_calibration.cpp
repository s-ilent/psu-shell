#include "../settings/stick_calibration.h"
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
    StickCalibration c;
    short a[6] = {1000, -1000, 0, 0, 0, 0};
    c.begin(2, 0);
    for (unsigned t = 0; t <= 2000; t += 50)
        c.sample(2, t, a, 0, true);
    HOST_CHECK(c.finished && !c.device && c.suggested(0, false) == 6 && c.suggested(0, true) == 7 &&
           c.suggested(1, true) == 3);
    c.begin(2, 0);
    a[0] = 16000;
    c.sample(2, 1, a, 0, true);
    HOST_CHECK(c.rejected && !c.device);
    a[0] = 0;
    c.begin(2, 0);
    c.sample(2, 1, a, 1, true);
    HOST_CHECK(c.rejected && !c.device);
    c.begin(2, 0);
    c.sample(2, 2000, a, 0, true);
    HOST_CHECK(c.rejected && !c.finished);
    c.begin(2, 0);
    c.sample(3, 50, a, 0, true);
    HOST_CHECK(c.rejected && !c.device);
    c.begin(2, 0);
    c.sample(2, 50, a, 0, false);
    HOST_CHECK(c.rejected && !c.device);
    std::cout
        << "2-second idle calibration, radial/axial recommendations, motion/focus/device/sample-count rejection PASS\n";
}
