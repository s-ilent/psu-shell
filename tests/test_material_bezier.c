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
#include <math.h>
#include <stdio.h>
typedef uint32_t u32;
static float bmc_float(u32 n)
{
    union
    {
        u32 u;
        float f;
    } v;
    v.u = n;
    return v.f;
}
static u32 bmc_bits(float f)
{
    union
    {
        u32 u;
        float f;
    } v;
    v.f = f;
    return v.u;
}
static int bmc_finite(float f)
{
    return f >= -100000.f && f <= 100000.f;
}
#include "../modules/highfps/material_bezier.h"
static double cubic(double a, double b, double c, double d, double p)
{
    double q = 1 - p;
    return q * q * q * a + 3 * q * q * p * b + 3 * q * p * p * c + p * p * p * d;
}
int main(void)
{
    float f[12] = {0, 0, -99, -99, 1, 0, 3, 8, -1, 0, 99, 99};
    u32 k[12], out;
    unsigned n = 0, rejected = 0;
    for (unsigned i = 0; i < 12; i++)
        k[i] = bmc_bits(f[i]);
    HOST_CHECK(bmc_bezier_segment(k, .75f, &out) && bmc_float(out) == 1.25f);
    HOST_CHECK(bmc_bezier_segment(k, 1.5f, &out) && bmc_float(out) == 4);
    HOST_CHECK(!bmc_bezier_segment(k, 3, &out));
    for (unsigned x = 1; x <= 8; x++)
        for (unsigned z = 1; z <= 8; z++)
        {
            f[4] = x / 8.f;
            f[8] = -(float)z / 8.f;
            f[5] = 1.25f;
            f[9] = -2.5f;
            for (unsigned i = 0; i < 12; i++)
                k[i] = bmc_bits(f[i]);
            for (unsigned j = 0; j < 100; j++)
            {
                float t = 3 * j / 100.f;
                double lo = 0, hi = 1;
                for (unsigned i = 0; i < 60; i++)
                {
                    double p = (lo + hi) / 2;
                    if (cubic(0, f[4], 3 + f[8], 3, p) < t)
                        lo = p;
                    else
                        hi = p;
                }
                double expected = cubic(0, f[5], 8 + f[9], 8, (lo + hi) / 2);
                if (!bmc_bezier_segment(k, t, &out))
                {
                    rejected++;
                    continue;
                }
                HOST_CHECK(fabs(bmc_float(out) - expected) < .001);
                n++;
            }
        }
    HOST_CHECK(n > 4500);
    k[4] = bmc_bits(-1);
    HOST_CHECK(!bmc_bezier_segment(k, 1, &out));
    k[4] = bmc_bits(2.5);
    k[8] = bmc_bits(-2.5);
    HOST_CHECK(!bmc_bezier_segment(k, 1, &out));
    k[4] = bmc_bits(NAN);
    HOST_CHECK(!bmc_bezier_segment(k, 1, &out));
    printf("%u bounded cubic samples vs independent Bernstein/bisection, %u conservative fallbacks PASS\n", n,
           rejected);
}
