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
#include "../modules/highfps/schedule.h"
#include "../modules/highfps/material_curve.h"
#define B_NATIVE_BONES 256u
#include "../modules/highfps/native_draw.h"
static BMCClock bmc_clocks[BMC_CLOCK_CAP];
static BMCDraw bmc_draws[BMC_DRAW_CAP];
static BNDraw nd[BN_DRAW_CAP];
static u32 np[BN_PHASE_CAP][BN_WORDS], nb[BN_WORDS];
static u32 bmc_attempts, bmc_verified, bmc_mismatch, b_frame, b_root = 7, b_config_rate;
static int b_config_material = 1, b_armed = 1, b_failed, b_active;
static uintptr_t low;
#include "../modules/highfps/read_scope.h"
static int mock_query(unsigned a, BPoseMem* m)
{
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
    return a >= low && a - low <= 65536 && n <= 65536 - (a - low);
}
static int buv_compatible(const u32* a, const u32* b, u32 count, int same)
{
    for (u32 i = 0; i < count * 8u; i++)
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
    clip[1] = 0;
    clip[2] = bmc_bits(8);
    clip[3] = 1;
    clip[4] = addr(0xa00);
    tr[0] = 0x1800000;
    tr[1] = 0x10002;
    tr[3] = tr[5] = 0;
    tr[4] = tr[6] = bmc_bits(8);
    tr[7] = 2;
    tr[9] = addr(0xb00);
    keys[0] = keys[1] = 0;
    keys[2] = bmc_bits(1);
    keys[3] = keys[4] = bmc_bits(8);
    keys[5] = bmc_bits(9);
    btex[0] = 0x40000000;
    btex[1] = 22;
    const u32 rates[] = {60, 90, 120, 144, 165, 180, 240};
    u32 ordinary = 0, extra = 0;
    for (u32 r = 0; r < 7; r++)
    {
        b_config_rate = rates[r];
        bmc_clear(bmc_clocks, bmc_draws);
        bmc_verified = bmc_mismatch = 0;
        for (b_frame = 1; b_frame <= 600; b_frame++)
        {
            float t = 1 + (float)b_frame / 256;
            args[3] = bmc_bits(t);
            bmc_attempts = 0;
            bmc_copy(dtex, btex, 8);
            dtex[0] = 0;
            dtex[2] = bmc_bits(t);
            dtex[3] = bmc_bits(t + 1);
            bmc_after(args);
            u32 n = b_visual_slots(b_config_rate, b_frame), os = b_visual_ordinary_slot(b_config_rate, b_frame), nc = 0;
            BNDrawKey k = {42, addr(0x700), 12, 5, 6, 7, 1};
            if (b_frame == 1 || !n)
            {
                HOST_CHECK(!bmc_observe(bmc_draws, b_frame, addr(0x300), addr(0x700), 1, 42, dtex));
                continue;
            }
            HOST_CHECK(!bmc_replay(bmc_draws, b_frame, addr(0x300), addr(0x700), 1, 42, 1, dtex));
            HOST_CHECK(bmc_observe(bmc_draws, b_frame, addr(0x300), addr(0x700), 1, 42, dtex));
            for (u32 slot = 1; slot <= n; slot++)
                np[slot - 1][12] = bmc_bits((float)b_visual_fraction(b_config_rate, b_frame, slot));
            HOST_CHECK(bn_draw_publish(nd, &nc, 1, 42, k.source, 1, n, nb, np));
            HOST_CHECK(!bn_draw_replay(nd, nc, &k, nb, 1));
            HOST_CHECK(bn_draw_observe(nd, nc, &k, nb));
            /* Ordinary slot is consumed first; this must not alter the extra slots. */
            for (u32 j = 0; j <= b_cadence_slots(b_config_rate, b_frame); j++)
            {
                u32 slot = j ? j : os;
                if (!slot)
                    continue;
                float expected = t + (float)(b_visual_fraction(b_config_rate, b_frame, slot) / 256);
                const u32* out = bmc_replay(bmc_draws, b_frame, addr(0x300), addr(0x700), 1, 42, slot, dtex);
                HOST_CHECK(out && out[2] == bmc_bits(expected) && out[3] == bmc_bits(expected + 1) && out[1] == 22);
                out = bn_draw_replay(nd, nc, &k, nb, slot);
                HOST_CHECK(out && out[12] == np[slot - 1][12]);
                HOST_CHECK(dtex[2] == bmc_bits(t) && dtex[3] == bmc_bits(t + 1) && btex[0] == 0x40000000 && nb[12] == 0);
                if (j)
                    ++extra;
                else
                    ++ordinary;
            }
            HOST_CHECK(!bmc_replay(bmc_draws, b_frame, addr(0x300), addr(0x700), 1, 42, n + 1, dtex));
            HOST_CHECK(!bn_draw_replay(nd, nc, &k, nb, n + 1));
            /* A later conflicting observation poisons remaining draws. */
            HOST_CHECK(!bmc_observe(bmc_draws, b_frame, addr(0x300), addr(0x700), 1, 43, dtex));
            HOST_CHECK(!bmc_replay(bmc_draws, b_frame, addr(0x300), addr(0x700), 1, 42, 1, dtex));
            k.aux++;
            HOST_CHECK(!bn_draw_observe(nd, nc, &k, nb));
            k.aux--;
            HOST_CHECK(!bn_draw_replay(nd, nc, &k, nb, 1));
        }
        HOST_CHECK(!bmc_mismatch);
    }
    HOST_CHECK(ordinary == 1230 && extra == 5779);
    /* 90 Hz ordinary-only frame: a stepped key crosses between native time and the ordinary sample. */
    b_config_rate = 90;
    tr[0] = 0x800000;
    tr[1] = 0x10004;
    tr[7] = 3;
    keys[0] = 0;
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
    HOST_CHECK(!b_cadence_slots(90, 2) && b_visual_ordinary_slot(90, 2) == 1 && bmc_verified == 1 && !bmc_mismatch);
    HOST_CHECK(bmc_observe(bmc_draws, 2, addr(0x300), addr(0x700), 1, 42, dtex));
    const u32* out = bmc_replay(bmc_draws, 2, addr(0x300), addr(0x700), 1, 42, 1, dtex);
    HOST_CHECK(out && out[2] == bmc_bits(7) && dtex[2] == bmc_bits(2));
    b_active = 1;
    bmc_after(args);
    HOST_CHECK(!bmc_replay(bmc_draws, 2, addr(0x300), addr(0x700), 1, 42, 1, dtex));
    /* An invalid time handle affects only the appended ordinary sample.
       The valid extra phase must still be published at its original slot. */
    b_active = 0;
    b_config_rate = 144;
    tr[1] = 0x10010;
    tr[7] = 4;
    const float cubic[] = {0,    2, 0,      0, .375f, 0, 1.125f, 2, -.375f, 0, -.125f, 0,
                           1.5f, 2, -.125f, 0, 2,     0, 8,      2, -2,     0, 0,      0};
    for (u32 i = 0; i < 24; i++)
        keys[i] = bmc_bits(cubic[i]);
    bmc_clear(bmc_clocks, bmc_draws);
    bmc_verified = bmc_mismatch = 0;
    for (b_frame = 1; b_frame <= 2; b_frame++)
    {
        args[3] = bmc_bits((float)(b_frame - 1));
        bmc_attempts = 0;
        bmc_copy(dtex, btex, 8);
        dtex[0] = 0;
        dtex[2] = bmc_bits(2);
        bmc_after(args);
    }
    b_frame = 2;
    HOST_CHECK(b_visual_ordinary_slot(144, 2) == 2 && bmc_verified == 1 && !bmc_mismatch);
    HOST_CHECK(bmc_observe(bmc_draws, 2, addr(0x300), addr(0x700), 1, 42, dtex));
    HOST_CHECK(bmc_replay(bmc_draws, 2, addr(0x300), addr(0x700), 1, 42, 1, dtex));
    HOST_CHECK(!bmc_replay(bmc_draws, 2, addr(0x300), addr(0x700), 1, 42, 2, dtex));
    munmap(p, 65536);
    printf("%u ordinary and %u extra material/native-cache samples; stepped ordinary-only, optional-slot fallback and "
           "invalidation PASS\n",
           ordinary, extra);
}
