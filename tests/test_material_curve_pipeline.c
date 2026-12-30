#define _GNU_SOURCE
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
#include <sys/mman.h>
typedef uint32_t u32;
#include "../modules/highfps/material_curve.h"
static BMCClock bmc_clocks[BMC_CLOCK_CAP];
static BMCDraw bmc_draws[BMC_DRAW_CAP];
static u32 bmc_attempts, bmc_verified, bmc_mismatch, b_frame, b_root = 7, b_config_rate = 240;
static int b_config_material = 1, b_armed = 1, b_failed, b_active;
static uintptr_t low;
#include "../modules/highfps/read_scope.h"
static u32 graph_queries, key_queries;
static int mock_query(unsigned a, BPoseMem* m)
{
    ++graph_queries;
    if (a < low || a - low >= 65536)
        return 0;
    *m = (BPoseMem){(unsigned)low, (unsigned)low, 4, 65536, 0x1000, 4, 0};
    return 1;
}
static int b_pose_scoped(BReadScope* s, u32 a, u32 n)
{
    return b_read_scoped(s, mock_query, a, n);
}
static int b_pose_readable(u32 a, u32 n)
{
    ++key_queries;
    return a >= low && a - low <= 65536 && n <= 65536 - (a - low);
}
#include "../modules/highfps/schedule.h"
static int buv_compatible(const u32* a, const u32* b, u32 count, int same)
{
    u32 i;
    for (i = 0; i < count * 8u; i++)
        if ((same || (i % 8u != 2u && i % 8u != 3u)) && a[i] != b[i])
            return 0;
    return 1;
}
#include "../modules/highfps/material_curve.inc"
static u32 addr(u32 off)
{
    return (u32)(low + off);
}
static u32* at(u32 off)
{
    return (u32*)(low + off);
}
int main(void)
{
    void* p = mmap(0, 65536, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_32BIT, -1, 0);
    HOST_CHECK(p != MAP_FAILED);
    low = (uintptr_t)p;
    u32 *dh = at(0x100), *bh = at(0x200), *dp = at(0x300), *bp = at(0x400), *dm = at(0x500), *bm = at(0x600),
        *dtex = at(0x700), *btex = at(0x800), *clip = at(0x900), *tr = at(0xa00), *keys = at(0xb00);
    u32 args[4] = {addr(0x100), addr(0x200), addr(0x900), 0};
    dh[4] = bh[4] = 1;
    dh[5] = addr(0x300);
    bh[5] = addr(0x400);
    dp[0] = bp[0] = 1;
    dp[1] = addr(0x500);
    bp[1] = addr(0x600);
    dm[4] = addr(0x700);
    bm[4] = addr(0x800);
    clip[0] = 0x10010;
    clip[1] = bmc_bits(0);
    clip[2] = bmc_bits(8);
    clip[3] = 1;
    clip[4] = addr(0xa00);
    tr[0] = 0x1800000;
    tr[1] = 0x10002;
    tr[3] = tr[5] = bmc_bits(0);
    tr[4] = tr[6] = bmc_bits(8);
    tr[7] = 2;
    tr[9] = addr(0xb00);
    keys[0] = bmc_bits(0);
    keys[1] = bmc_bits(0);
    keys[2] = bmc_bits(1);
    keys[3] = bmc_bits(8);
    keys[4] = bmc_bits(8);
    keys[5] = bmc_bits(9);
    btex[0] = 0x40000000;
    btex[1] = 22;
    for (b_frame = 1; b_frame <= 2; b_frame++)
    {
        args[3] = bmc_bits((float)b_frame);
        bmc_attempts = 0;
        bmc_copy(dtex, btex, 8);
        dtex[0] = 0;
        dtex[2] = bmc_bits((float)b_frame);
        dtex[3] = bmc_bits((float)b_frame + 1);
        bmc_after(args);
    }
    HOST_CHECK(key_queries == 1); /* 240 Hz: one baseline + three replay samples, one key read. */
    HOST_CHECK(bmc_verified == 1 && !bmc_mismatch);
    b_frame = 2;
    HOST_CHECK(bmc_observe(bmc_draws, 2, addr(0x300), addr(0x700), 1, 42, dtex));
    const u32* out = bmc_replay(bmc_draws, 2, addr(0x300), addr(0x700), 1, 42, 1, dtex);
    HOST_CHECK(out && bmc_float(out[2]) == 2.25f && bmc_float(out[3]) == 3.25f && out[1] == 22 && bmc_float(dtex[2]) == 2 &&
           btex[0] == 0x40000000);
    b_active = 1;
    graph_queries = key_queries = 0;
    bmc_after(args);
    HOST_CHECK(graph_queries == 1 && !key_queries);
    HOST_CHECK(!bmc_replay(bmc_draws, 2, addr(0x300), addr(0x700), 1, 42, 1, dtex));
    b_active = 0;
    /* No region reuse across native evaluator callbacks, including a failed read. */
    b_active = 1;
    graph_queries = 0;
    dp[1] = addr(65536);
    bmc_after(args);
    HOST_CHECK(graph_queries == 2);
    dp[1] = addr(0x500);
    graph_queries = 0;
    bmc_after(args);
    HOST_CHECK(graph_queries == 1);
    b_active = 0;
    b_frame = 3;
    bmc_attempts = 0;
    args[3] = bmc_bits(3);
    dtex[2] = bmc_bits(5);
    dtex[3] = bmc_bits(4);
    bmc_after(args);
    HOST_CHECK(bmc_mismatch == 1 && !bmc_observe(bmc_draws, 3, addr(0x300), addr(0x700), 1, 42, dtex));
    const u32 rates[] = {90, 120, 144, 165, 180, 240};
    u32 checked = 0;
    for (u32 r = 0; r < 6; r++)
    {
        b_config_rate = rates[r];
        bmc_clear(bmc_clocks, bmc_draws);
        bmc_verified = bmc_mismatch = 0;
        for (b_frame = 1; b_frame <= 60; b_frame++)
        {
            float t = 1 + (float)b_frame / 16;
            args[3] = bmc_bits(t);
            bmc_attempts = 0;
            bmc_copy(dtex, btex, 8);
            dtex[0] = 0;
            dtex[2] = bmc_bits(t);
            dtex[3] = bmc_bits(t + 1);
            bmc_after(args);
            u32 slots = b_cadence_slots(b_config_rate, b_frame);
            if (b_frame == 1 || !slots)
                continue;
            HOST_CHECK(bmc_observe(bmc_draws, b_frame, addr(0x300), addr(0x700), 1, 42, dtex));
            for (u32 slot = 1; slot <= slots; slot++)
            {
                float expected = t + (float)(.0625 * b_cadence_fraction(b_config_rate, b_frame, slot));
                out = bmc_replay(bmc_draws, b_frame, addr(0x300), addr(0x700), 1, 42, slot, dtex);
                HOST_CHECK(out && bmc_float(out[2]) == expected && bmc_float(out[3]) == expected + 1 && out[1] == 22);
                ++checked;
            }
        }
        HOST_CHECK(!bmc_mismatch);
    }
    printf("%u scheduled fractional material draws across six rates PASS\n", checked);
    /* Mixed UV and independent alpha track. At 120 Hz the extra
       sample crosses a discrete UV key, never interpolating its value. */
    b_config_rate = 120;
    clip[3] = 2;
    tr[10] = 0x1000;
    tr[12] = 0;
    tr[0] = 0x800000;
    tr[1] = 0x10004;
    tr[7] = 3;
    keys[0] = bmc_bits(0);
    keys[1] = bmc_bits(2);
    keys[2] = bmc_bits(2.25f);
    keys[3] = bmc_bits(7);
    keys[4] = bmc_bits(8);
    keys[5] = bmc_bits(9);
    bmc_clear(bmc_clocks, bmc_draws);
    bmc_verified = bmc_mismatch = 0;
    for (b_frame = 1; b_frame <= 2; b_frame++)
    {
        args[3] = bmc_bits((float)b_frame);
        bmc_attempts = 0;
        bmc_copy(dtex, btex, 8);
        dtex[0] = 0;
        dtex[2] = bmc_bits(2);
        bmc_after(args);
    }
    b_frame = 2;
    HOST_CHECK(bmc_verified == 1 && !bmc_mismatch && bmc_observe(bmc_draws, 2, addr(0x300), addr(0x700), 1, 42, dtex));
    out = bmc_replay(bmc_draws, 2, addr(0x300), addr(0x700), 1, 42, 1, dtex);
    HOST_CHECK(out && bmc_float(out[2]) == 7 && bmc_float(dtex[2]) == 2 && out[3] == btex[3] && out[1] == 22);
    /* Scalar Hermite: smoothstep from 0 to 8 over 4 time units. */
    tr[1] = 0x10020;
    tr[7] = 2;
    keys[0] = bmc_bits(0);
    keys[1] = bmc_bits(0);
    keys[2] = keys[3] = 0;
    keys[4] = bmc_bits(4);
    keys[5] = bmc_bits(8);
    keys[6] = keys[7] = 0;
    bmc_clear(bmc_clocks, bmc_draws);
    bmc_verified = bmc_mismatch = 0;
    for (b_frame = 1; b_frame <= 2; b_frame++)
    {
        args[3] = bmc_bits((float)b_frame);
        bmc_attempts = 0;
        bmc_copy(dtex, btex, 8);
        dtex[0] = 0;
        dtex[2] = bmc_bits(b_frame == 1 ? 1.25f : 4.f);
        bmc_after(args);
    }
    b_frame = 2;
    HOST_CHECK(bmc_verified == 1 && !bmc_mismatch && bmc_observe(bmc_draws, 2, addr(0x300), addr(0x700), 1, 42, dtex));
    out = bmc_replay(bmc_draws, 2, addr(0x300), addr(0x700), 1, 42, 1, dtex);
    HOST_CHECK(out && bmc_float(out[2]) == 5.46875f && bmc_float(dtex[2]) == 4 && out[3] == btex[3]);
    /* Time-solved cubic with a linear time axis and curved value axis. */
    tr[1] = 0x10010;
    tr[7] = 2;
    keys[0] = 0;
    keys[1] = 0;
    keys[2] = keys[3] = 0;
    keys[4] = bmc_bits(1);
    keys[5] = 0;
    keys[6] = bmc_bits(3);
    keys[7] = bmc_bits(8);
    keys[8] = bmc_bits(-1);
    keys[9] = keys[10] = keys[11] = 0;
    bmc_clear(bmc_clocks, bmc_draws);
    bmc_verified = bmc_mismatch = 0;
    for (b_frame = 1; b_frame <= 2; b_frame++)
    {
        float t = .75f * b_frame;
        args[3] = bmc_bits(t);
        bmc_attempts = 0;
        bmc_copy(dtex, btex, 8);
        dtex[0] = 0;
        dtex[2] = bmc_bits(b_frame == 1 ? 1.25f : 4.f);
        bmc_after(args);
    }
    b_frame = 2;
    HOST_CHECK(bmc_verified == 1 && !bmc_mismatch && bmc_observe(bmc_draws, 2, addr(0x300), addr(0x700), 1, 42, dtex));
    out = bmc_replay(bmc_draws, 2, addr(0x300), addr(0x700), 1, 42, 1, dtex);
    HOST_CHECK(out && bmc_float(out[2]) == 5.46875f && bmc_float(dtex[2]) == 4);
    /* Invalid independent track index must not create a candidate. */
    b_frame = 3;
    args[3] = bmc_bits(3);
    bmc_attempts = 0;
    tr[12] = 0x10000;
    dtex[2] = bmc_bits(6.75f);
    bmc_after(args);
    HOST_CHECK(!bmc_observe(bmc_draws, 3, addr(0x300), addr(0x700), 1, 42, dtex));
    puts("mixed material tracks, stepped key crossing and cubic fractional draw PASS");
    munmap(p, 65536);
    puts("mock native material graph: parity, fractional draw, source preservation, replay overwrite rejection PASS");
    return 0;
}
