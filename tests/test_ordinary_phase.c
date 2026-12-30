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
typedef uint32_t u32;
typedef uint8_t u8;
#include "lod_replay.h"
#include "schedule.h"
#include "ordinary_phase.h"
int main(void)
{
    const u32 rates[] = {60, 90, 120, 144, 165, 180, 240};
    BOrdinaryPhase p = {0};
    u32 n = 0;
    for (u32 r = 0; r < 7; r++)
        for (u32 f = 2; f <= 601; f++)
        {
            u32 rate = rates[r], elapsed = (f - 1u) * rate;
            double expected = (double)(((elapsed + 59u) / 60u) * 60u - elapsed) / rate;
            int eligible = b_cadence_fractional(rate) && expected > 0;
            HOST_CHECK(b_ord_begin(&p, rate, f, f - 1, 9, 3, f, f, 1) == eligible);
            HOST_CHECK(b_ord_fraction(&p, rate, f, 9, 3, f) == (eligible ? expected : 0));
            HOST_CHECK(!b_ord_fraction(&p, rate, f + 1, 9, 3, f));
            HOST_CHECK(!b_ord_fraction(&p, rate, f, 10, 3, f));
            HOST_CHECK(!b_ord_fraction(&p, rate, f, 9, 4, f));
            HOST_CHECK(!b_ord_fraction(&p, rate + 1, f, 9, 3, f));
            HOST_CHECK(!b_ord_fraction(&p, rate, f, 9, 3, f + 1));
            HOST_CHECK(!b_ord_begin(&p, rate, f, f - 1, 9, 3, f, f, 0));
            HOST_CHECK(!b_ord_fraction(&p, rate, f, 9, 3, f));
            HOST_CHECK(!b_ord_begin(&p, rate, f, f - 2, 9, 3, f, f, 1));
            HOST_CHECK(!b_ord_begin(&p, rate, f, f - 1, 0, 3, f, f, 1));
            HOST_CHECK(!b_ord_begin(&p, rate, f, f - 1, 9, 0, f, f, 1));
            HOST_CHECK(!b_ord_begin(&p, rate, f, f - 1, 9, 3, f, f + 1, 1));
            b_ord_clear(&p);
            HOST_CHECK(!b_ord_fraction(&p, rate, f, 9, 3, f));
            ++n;
        }
    {
        static BLodSnapshot snap;
        BLodView v[B_LOD_N];
        static u8 data[B_LOD_N][B_LOD_STRIDE];
        unsigned short count[B_LOD_N];
        for (u32 i = 0; i < B_LOD_N; i++)
        {
            count[i] = 1;
            v[i] = (BLodView){i + 1, i + 100, 1, 1, data[i], count + i};
        }
        HOST_CHECK(b_lod_save(&snap, 11, v));
        for (u32 i = 0; i < B_LOD_N; i++)
        {
            HOST_CHECK(b_ord_lod_record(&snap, 11, i + 1, i + 100, i, 0, data[i]));
            for (u32 j = 0; j < B_LOD_STRIDE; j++)
            {
                data[i][j] ^= 1;
                HOST_CHECK(b_ord_lod_record(&snap, 11, i + 1, i + 100, i, 0, data[i]) == b_lod_mutable(j));
                data[i][j] ^= 1;
            }
            HOST_CHECK(!b_ord_lod_record(&snap, 12, i + 1, i + 100, i, 0, data[i]));
            HOST_CHECK(!b_ord_lod_record(&snap, 11, i + 2, i + 100, i, 0, data[i]));
            HOST_CHECK(!b_ord_lod_record(&snap, 11, i + 1, i + 101, i, 0, data[i]));
            HOST_CHECK(!b_ord_lod_record(&snap, 11, i + 1, i + 100, i, B_LOD_STRIDE, data[i]));
        }
        snap.state = 3;
        HOST_CHECK(!b_ord_lod_record(&snap, 11, 1, 100, 0, 0, data[0]));
    }
    printf("%u ordinary phase leases, zero phase, transition and identity guards PASS\n", n);
}
