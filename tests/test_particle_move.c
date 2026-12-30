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
#include "../modules/highfps/particle_audit.h"
#include "../modules/highfps/particle_move.h"
#include "../modules/highfps/schedule.h"
static BPMEntry h[BPM_CAP];
int main(void)
{
    BPMKey k = {{1, 2, 0, 3, 4, 0, 5}, 6, 7, 2, 0, 8, 4};
    u32 a[8], b[8], out[8];
    const u32 rates[] = {90, 120, 144, 165, 180, 240};
    for (u32 i = 0; i < 8; i++)
    {
        a[i] = bpm_bits((float)i);
        b[i] = i % 4 == 3 ? a[i] : bpm_bits((float)i + 1);
    }
    HOST_CHECK(!bpm_observe(h, &k, 1, 8, a));
    HOST_CHECK(bpm_observe(h, &k, 2, 16, b));
    for (u32 r = 0; r < 6; r++)
        for (u32 f = 1; f <= 60; f++)
            for (u32 s = 1; s <= b_cadence_slots(rates[r], f); s++)
            {
                double p = b_cadence_fraction(rates[r], f, s);
                HOST_CHECK(bpm_predict(h, &k, 2, 16, b, p, out));
                for (u32 i = 0; i < 8; i++)
                    if (i % 4 == 3)
                        HOST_CHECK(out[i] == b[i]);
                    else
                        HOST_CHECK(fabs(bpm_float(out[i]) - bpm_float(b[i]) - p) < 1e-6);
            }
    HOST_CHECK(!bpm_predict(h, &k, 2, 17, b, .5, out));
    b[4] = bpm_bits(9);
    HOST_CHECK(!bpm_predict(h, &k, 2, 16, b, .5, out));
    b[4] = bpm_bits(5);
    HOST_CHECK(!bpm_observe(h, &k, 2, 16, b) && !bpm_predict(h, &k, 2, 16, b, .5, out));
    bpm_clear(h);
    HOST_CHECK(!bpm_observe(h, &k, 3, 24, a));
    b[4] = bpm_bits(9);
    HOST_CHECK(!bpm_observe(h, &k, 4, 32, b));
    bpm_clear(h);
    b[4] = bpm_bits(5);
    b[7]++;
    HOST_CHECK(!bpm_observe(h, &k, 5, 40, a) && !bpm_observe(h, &k, 6, 48, b));
    b[7]--;
    bpm_clear(h);
    HOST_CHECK(!bpm_observe(h, &k, 7, 56, a) && !bpm_observe(h, &k, 8, 65, b));
    bpm_clear(h);
    HOST_CHECK(!bpm_observe(h, &k, 9, 72, a));
    k.renderer++;
    HOST_CHECK(!bpm_observe(h, &k, 10, 80, b));
    {
        u32 x[12], y[12], z[12];
        k.stride = 6;
        k.renderer = 6;
        bpm_clear(h);
        for (u32 i = 0; i < 12; i++)
        {
            x[i] = bpm_bits((float)i);
            y[i] = i % 6 >= 3 ? x[i] : bpm_bits((float)i + 1);
        }
        HOST_CHECK(!bpm_observe(h, &k, 11, 88, x) && bpm_observe(h, &k, 12, 96, y) && bpm_predict(h, &k, 12, 96, y, .5, z));
        for (u32 i = 0; i < 12; i++)
            if (i % 6 >= 3)
                HOST_CHECK(z[i] == y[i]);
            else
                HOST_CHECK(fabs(bpm_float(z[i]) - bpm_float(y[i]) - .5) < 1e-6);
        y[4]++;
        HOST_CHECK(!bpm_predict(h, &k, 12, 96, y, .5, z));
        bpm_clear(h);
        HOST_CHECK(!bpm_observe(h, &k, 13, 104, x) && !bpm_observe(h, &k, 14, 112, y));
    }
    puts("coherent particle vertex translation: cadence, exact replay bytes, shape/color/clock/identity guards PASS");
    return 0;
}
