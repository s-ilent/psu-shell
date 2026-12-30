#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <stdint.h>
#include <stdio.h>
#include <math.h>
typedef uint32_t u32;
#include "../modules/highfps/material_curve.h"
static u32 keys[12], clip[5], tr[20], base[32], out[32], poses[3][32];
static BMCClock clocks[BMC_CLOCK_CAP];
static BMCDraw draws[BMC_DRAW_CAP];
static const u32* read_keys(u32 a, u32 n)
{
    return a == 1 && n <= sizeof keys ? keys : 0;
}
int main(void)
{
    keys[0] = bmc_bits(0);
    keys[1] = bmc_bits(0);
    keys[2] = bmc_bits(1);
    keys[3] = bmc_bits(2);
    keys[4] = bmc_bits(4);
    keys[5] = bmc_bits(3);
    keys[6] = bmc_bits(4);
    keys[7] = bmc_bits(4);
    keys[8] = bmc_bits(5);
    clip[0] = 0x10010;
    clip[1] = bmc_bits(0);
    clip[2] = bmc_bits(4);
    clip[3] = 1;
    tr[0] = 0x1800000;
    tr[1] = 0x10002;
    tr[2] = 1;
    tr[3] = tr[5] = bmc_bits(0);
    tr[4] = tr[6] = bmc_bits(4);
    tr[7] = 3;
    tr[9] = 1;
    base[0] = 0x40000000;
    base[1] = 22;
    base[4] = 42;
    HOST_CHECK(bmc_sample(read_keys, clip, tr, 1, 1, base, 1, out));
    HOST_CHECK(bmc_float(out[2]) == 2 && bmc_float(out[3]) == 2 && out[0] == 0 && out[1] == 22 && out[4] == 42 &&
           base[0] == 0x40000000);
    HOST_CHECK(bmc_sample(read_keys, clip, tr, 1, 1, base, 2.5f, out) && bmc_float(out[2]) == 4 &&
           bmc_float(out[3]) == 3.5f);
    {
        u32 scalar[] = {bmc_bits(0), bmc_bits(2), bmc_bits(4), bmc_bits(6)};
        HOST_CHECK(bmc_linear(scalar, 2, 1, 1, out) && bmc_float(out[0]) == 3);
        HOST_CHECK(!bmc_linear(scalar, 2, 1, 4, out));
    }
    HOST_CHECK(!bmc_sample(read_keys, clip, tr, 1, 1, base, 4, out));
    tr[1] = 0x10004;
    HOST_CHECK(bmc_sample(read_keys, clip, tr, 1, 1, base, 1, out) && bmc_float(out[2]) == 0 && bmc_float(out[3]) == 1);
    tr[1] = 0x10002;
    tr[2] = 0x10001;
    HOST_CHECK(!bmc_sample(read_keys, clip, tr, 1, 1, base, 1, out));
    tr[2] = 1;
    tr[0] |= 0x100;
    HOST_CHECK(!bmc_sample(read_keys, clip, tr, 1, 1, base, 1, out));
    tr[0] = 0x1800000;
    keys[3] = bmc_bits(0);
    HOST_CHECK(!bmc_sample(read_keys, clip, tr, 1, 1, base, 1, out));
    keys[3] = bmc_bits(2);
    HOST_CHECK(!bmc_step(clocks, 1, 2, 3, 4, 1, 1));
    HOST_CHECK(bmc_step(clocks, 1, 2, 3, 4, 2, 1.5f) == .5f);
    HOST_CHECK(!bmc_step(clocks, 1, 2, 3, 4, 2, 1.5f));
    HOST_CHECK(!bmc_step(clocks, 1, 2, 3, 4, 3, 2));
    HOST_CHECK(bmc_sample(read_keys, clip, tr, 1, 1, base, 1, out));
    for (u32 i = 0; i < 3; i++)
        HOST_CHECK(bmc_sample(read_keys, clip, tr, 1, 1, base, 1 + .125f * (i + 1), poses[i]));
    HOST_CHECK(bmc_publish(draws, 1, 9, 2, 3, 1, 3, out, poses));
    HOST_CHECK(!bmc_replay(draws, 1, 2, 3, 1, 7, 1, out));
    HOST_CHECK(bmc_observe(draws, 1, 2, 3, 1, 7, out));
    HOST_CHECK(bmc_replay(draws, 1, 2, 3, 1, 7, 2, out)[2] == poses[1][2]);
    out[1]++;
    HOST_CHECK(!bmc_replay(draws, 1, 2, 3, 1, 7, 1, out));
    out[1]--;
    HOST_CHECK(!bmc_replay(draws, 1, 2, 3, 1, 7, 1, out));
    HOST_CHECK(!bmc_publish(draws, 1, 9, 2, 3, 1, 3, out, poses));
    bmc_clear(clocks, draws);
    HOST_CHECK(!bmc_replay(draws, 1, 2, 3, 1, 7, 1, out));
    {
        u32 step[] = {bmc_bits(0), bmc_bits(2), bmc_bits(1), bmc_bits(5), bmc_bits(2), bmc_bits(9)};
        HOST_CHECK(bmc_curve(step, 3, 1, 4, .999f, out) && bmc_float(out[0]) == 2);
        HOST_CHECK(bmc_curve(step, 3, 1, 4, 1, out) && bmc_float(out[0]) == 5);
        HOST_CHECK(bmc_curve(step, 3, 1, 4, 2, out) && bmc_float(out[0]) == 9);
        HOST_CHECK(bmc_curve(step, 1, 1, 4, 3, out) && bmc_float(out[0]) == 2);
        HOST_CHECK(!bmc_curve(step, 3, 1, 4, -1, out));
    }
    {
        u32 h[] = {bmc_bits(0), bmc_bits(0), bmc_bits(77), bmc_bits(0),
                   bmc_bits(2), bmc_bits(8), bmc_bits(0),  bmc_bits(-99)};
        HOST_CHECK(bmc_curve(h, 2, 1, 32, .5f, out) && bmc_float(out[0]) == 1.25f);
        HOST_CHECK(bmc_curve(h, 2, 1, 32, 1, out) && bmc_float(out[0]) == 4);
        HOST_CHECK(bmc_curve(h, 2, 1, 32, 2, out) && bmc_float(out[0]) == 8);
        h[3] = bmc_bits(4);
        h[6] = bmc_bits(4);
        HOST_CHECK(bmc_curve(h, 2, 1, 32, .5f, out) && bmc_float(out[0]) == 2);
        HOST_CHECK(!bmc_curve(h, 2, 2, 32, 1, out));
    }
    {
        u32 z[] = {bmc_bits(0), bmc_bits(0), 0, 0, bmc_bits(1), 0, bmc_bits(3), bmc_bits(8), bmc_bits(-1), 0, 0, 0};
        HOST_CHECK(bmc_curve(z, 2, 1, 16, .75f, out) && bmc_float(out[0]) == 1.25f);
        HOST_CHECK(bmc_curve(z, 2, 1, 16, 3, out) && bmc_float(out[0]) == 8);
        HOST_CHECK(!bmc_curve(z, 2, 2, 16, 1, out));
        z[8] = bmc_bits(-3);
        HOST_CHECK(!bmc_curve(z, 2, 1, 16, 1, out));
    }
    clip[3] = 2;
    tr[10] = 0xe00;
    tr[12] = 1;
    HOST_CHECK(bmc_sample(read_keys, clip, tr, 1, 1, base, 1, out));
    tr[10] = 0x1000;
    HOST_CHECK(bmc_sample(read_keys, clip, tr, 1, 1, base, 1, out));
    tr[10] = 0x200000;
    HOST_CHECK(!bmc_sample(read_keys, clip, tr, 1, 1, base, 1, out));
    clip[3] = 1;
    puts("material curve linear/stepped/Hermite UV, original records, bounds, clock and draw identity PASS");
    return 0;
}
