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
#include <string.h>
#include <math.h>
typedef uint32_t u32;
#include "../modules/highfps/material_uv.h"
#include "../modules/highfps/schedule.h"
static BUVHistory hist[B_UV_CACHE];
static u32 bits(float f)
{
    union
    {
        u32 u;
        float f;
    } v;
    v.f = f;
    return v.u;
}
static float value(u32 u)
{
    union
    {
        u32 u;
        float f;
    } v;
    v.u = u;
    return v.f;
}
int main(void)
{
    BUVKey k = {0x1000, 2, 3, 4, 5, 2, 2}, other = k;
    u32 a[16] = {0}, b[16] = {0}, out[32];
    const u32 rates[] = {90, 120, 144, 165, 180, 240};
    a[8] = b[8] = 0x40000000;
    a[2] = bits(.1f);
    b[2] = bits(.2f);
    a[3] = bits(.5f);
    b[3] = bits(.4f);
    a[10] = bits(.3f);
    b[10] = bits(.4f);
    HOST_CHECK(buv_observe(hist, &k, 1, a) && !buv_predict(hist, &k, 1, a, .5, out));
    HOST_CHECK(buv_observe(hist, &k, 2, b));
    for (u32 r = 0; r < 6; r++)
        for (u32 frame = 1; frame <= 60; frame++)
            for (u32 slot = 1; slot <= b_cadence_slots(rates[r], frame); slot++)
            {
                double p = b_cadence_fraction(rates[r], frame, slot);
                HOST_CHECK(buv_predict(hist, &k, 2, b, p, out));
                HOST_CHECK(fabs(value(out[2]) - (.2 + .1 * p)) < 1e-6 && fabs(value(out[3]) - (.4 - .1 * p)) < 1e-6 &&
                       out[10] == b[10]);
                for (u32 i = 0; i < 16; i++)
                    if (i != 2 && i != 3)
                        HOST_CHECK(out[i] == b[i]);
            }
    HOST_CHECK(buv_observe(hist, &k, 2, b));
    other.root++;
    HOST_CHECK(!buv_predict(hist, &other, 2, b, .5, out));
    b[4] = 3;
    HOST_CHECK(!buv_predict(hist, &k, 2, b, .5, out));
    HOST_CHECK(!buv_observe(hist, &k, 2, b));
    b[4] = 0;
    HOST_CHECK(!buv_predict(hist, &k, 2, b, .5, out));
    buv_clear(hist);
    HOST_CHECK(buv_observe(hist, &k, 3, a));
    b[2] = bits(.8f);
    HOST_CHECK(buv_observe(hist, &k, 4, b) && !buv_predict(hist, &k, 4, b, .5, out));
    b[2] = bits(NAN);
    HOST_CHECK(buv_observe(hist, &k, 5, b) && !buv_predict(hist, &k, 5, b, .5, out));
    other = k;
    other.type = 0x10;
    HOST_CHECK(!buv_observe(hist, &other, 6, b));
    puts("Material UV private prediction, all cadence phases, non-UV preservation and identity/discontinuity guards "
         "PASS");
    return 0;
}
