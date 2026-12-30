#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../modules/highfps/csd_channels.h"
static unsigned seed = 1729;
static unsigned rng(void)
{
    seed = 1664525u * seed + 1013904223u;
    return seed;
}
static float val(void)
{
    return ((int)(rng() % 4097) - 2048) / 32.f;
}
int main(void)
{
    unsigned cases = 0, parity = 0, rej = 0, out, expected;
    BCSKey k[3] = {{0, 0, 0, 0, 0, 0}, {16, 0, 0, 0, 0, 0}, {32, 0, 0, 0, 0, 0}}, saved[3];
    HOST_CHECK(sizeof(BCSKey) == 24);
    for (unsigned j = 0; j < 2048; j++)
    {
        float a = val(), b = val(), m0 = val(), m1 = val();
        unsigned mode = j % 3;
        float time = (float)(rng() % 256) / 16.f;
        long double t = (long double)time / 16, ref;
        k[0].value = bcsd_bits(a);
        k[1].value = bcsd_bits(b);
        k[0].mode = mode;
        k[0].tangent0 = m0;
        k[0].tangent1 = m1;
        k[1].tangent0 = 999;
        k[1].tangent1 = -999;
        memcpy(saved, k, sizeof k);
        if (mode == 0)
            ref = a;
        else if (mode == 1)
            ref = (1 - t) * a + t * b;
        else
            ref = (2 * t * t * t - 3 * t * t + 1) * a + (t * t * t - 2 * t * t + t) * 16 * m0 +
                  (-2 * t * t * t + 3 * t * t) * b + (t * t * t - t * t) * 16 * m1;
        expected = bcsd_bits((float)ref);
        for (unsigned c = 1; c <= 5; c++)
        {
            HOST_CHECK(bcsd_channel_sample(c, k, 3, time, &out) && out == expected);
            cases++;
        }
        HOST_CHECK(!memcmp(k, saved, sizeof k));
        HOST_CHECK(bcsd_channel_pair(1, k, 3, 0, k[0].value, time, &out) && out == expected);
        parity++;
        out = 0xfeedface;
        HOST_CHECK(!bcsd_channel_pair(1, k, 3, 0, k[0].value ^ 1, time, &out) && out == 0xfeedface);
        rej++;
        k[0].value = rng();
        k[1].value = rng();
        expected = 0;
        /* exact rational reference for 1/256-spaced phases */
        unsigned numerator = (unsigned)(time * 16);
        for (unsigned c = 0; c < 4; c++)
        {
            unsigned x = (k[0].value >> (c * 8)) & 255, y = (k[1].value >> (c * 8)) & 255;
            expected |= ((x * (256 - numerator) + y * numerator) / 256) << (c * 8);
        }
        for (unsigned c = 7; c <= 11; c++)
        {
            HOST_CHECK(bcsd_channel_sample(c, k, 3, time, &out) && out == expected);
            cases++;
        }
        for (unsigned c = 12; c < 15; c++)
        {
            HOST_CHECK(bcsd_channel_sample(c, k, 3, time, &out) && out == k[0].value);
            cases++;
        }
        HOST_CHECK(bcsd_channel_sample(0, k, 3, time, &out) && out == k[0].value);
        cases++;
    }
    k[0].value = bcsd_bits(1);
    k[1].value = bcsd_bits(2);
    k[2].value = bcsd_bits(3);
    k[0].mode = k[1].mode = 0;
    HOST_CHECK(bcsd_channel_sample(1, k, 3, 16, &out) && out == k[1].value);
    cases++;
#define REJECT(expr)                                                                                                   \
    do                                                                                                                 \
    {                                                                                                                  \
        out = 0xfeedface;                                                                                              \
        HOST_CHECK(!(expr) && out == 0xfeedface);                                                                          \
        rej++;                                                                                                         \
    } while (0)
    REJECT(bcsd_channel_sample(6, k, 3, 1, &out));
    REJECT(bcsd_channel_sample(15, k, 3, 1, &out));
    REJECT(bcsd_channel_sample(1, k, 1, 1, &out));
    REJECT(bcsd_channel_sample(1, k, 4097, 1, &out));
    REJECT(bcsd_channel_sample(1, 0, 3, 1, &out));
    REJECT(bcsd_channel_sample(1, k, 3, -1, &out));
    REJECT(bcsd_channel_sample(1, k, 3, 32, &out));
    REJECT(bcsd_channel_sample(1, k, 3, NAN, &out));
    k[1].tick = 0;
    REJECT(bcsd_channel_sample(1, k, 3, 1, &out));
    k[1].tick = 16;
    k[0].mode = 3;
    REJECT(bcsd_channel_sample(1, k, 3, 1, &out));
    k[0].mode = 2;
    k[0].tangent0 = INFINITY;
    REJECT(bcsd_channel_sample(1, k, 3, 1, &out));
    k[0].tangent0 = 0;
    k[1].value = bcsd_bits(NAN);
    REJECT(bcsd_channel_sample(1, k, 3, 1, &out));
    printf("CSD channels: %u sample comparisons, %u parity receipts, %u rejection cases PASS\n", cases, parity, rej);
}
