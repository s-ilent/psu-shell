#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <stdio.h>
#include "../core/highfps_controls.h"
int main(void)
{
    BControl s = {120, B_OPT_CAMERA};
    unsigned held = 0, pending = 0, i;
    const unsigned rates[] = {144, 165, 180, 240, 60, 90, 120};
    for (i = 0; i < 7; i++)
        HOST_CHECK(b_control_apply(&s, B_CTL_RATE) == 1 && s.rate == rates[i]);
    for (i = B_CTL_CAMERA; i <= B_CTL_PARTICLE_MOVE; i++)
    {
        unsigned old = s.flags;
        HOST_CHECK(b_control_apply(&s, i) == 1 && s.flags == (old ^ (1u << (i - 1))));
        HOST_CHECK(b_control_apply(&s, i) == 1 && s.flags == old);
    }
    HOST_CHECK(b_control_apply(&s, B_CTL_CSD_RESEARCH) == 1 && (s.flags & B_OPT_CSD_RESEARCH));
    HOST_CHECK(b_control_apply(&s, B_CTL_CSD_RESEARCH) == 1 && !(s.flags & B_OPT_CSD_RESEARCH));
    HOST_CHECK(b_control_apply(&s, B_CTL_RESET) == 2 && s.rate == 120 && s.flags == B_OPT_CAMERA);
    HOST_CHECK(!b_control_apply(&s, 99) && !b_control_queue(&pending, 0, 0) && !b_control_queue(&pending, 99, 1));
    HOST_CHECK(b_control_queue(&pending, B_CTL_RATE, 1) && pending == 1 && !b_control_queue(&pending, B_CTL_NATIVE, 1));
    HOST_CHECK(b_control_edge(&held, 1, 1, 1) == 1);
    for (i = 0; i < 1000; i++)
        HOST_CHECK(!b_control_edge(&held, 1, 1, 1));
    HOST_CHECK(!b_control_edge(&held, 0, 1, 1) && !b_control_edge(&held, 2, 0, 1) && !b_control_edge(&held, 2, 1, 1));
    HOST_CHECK(!b_control_edge(&held, 0, 1, 1) && !b_control_edge(&held, 2, 1, 0) && !b_control_edge(&held, 2, 1, 1));
    HOST_CHECK(!b_control_edge(&held, 0, 1, 1) && b_control_edge(&held, 2, 1, 1) == 2);
    HOST_CHECK(!b_control_edge(&held, 0, 1, 1) && !b_control_edge(&held, 3, 1, 1) && !b_control_edge(&held, 1, 1, 1));
    puts("HighFPS live control rate/flags/queue and physical-edge policy PASS");
    return 0;
}
