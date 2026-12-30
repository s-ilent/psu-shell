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
#include <stdio.h>
#include <string.h>
#include "../modules/world_fog_policy.inc"
static double sat(double x)
{
    return fmax(0, fmin(1, x));
}
static double visibility(const float c[12], double eye)
{
    double z = c[11] ? fabs(eye) : (c[8] * eye + c[9]) / (c[10] * eye);
    if (c[3] == 1)
        return sat(exp(-c[2] * z));
    if (c[3] == 2)
        return sat(exp(-pow(c[2] * z, 2)));
    if (c[3] == 3)
        return sat((c[1] - z) / (c[1] - c[0]));
    return 1;
}
int main(void)
{
    float c[12], p[16] = {2, 0, 0, 0, 0, 3, 0, 0, 0, 0, 1.001f, 1, 0, 0, -1.001f, 0};
    unsigned checks = 0;
    memset(c, 255, sizeof c);
    HOST_CHECK(wf_constants(c, 0, 99, 0, NAN, NAN, NAN, 0, 0));
    for (unsigned i = 0; i < 12; i++)
        HOST_CHECK(c[i] == 0);
    HOST_CHECK(!wf_constants(c, 1, 0, 0, 0, 1, 1, p, 1));
    HOST_CHECK(!wf_constants(c, 1, 4, 0, 0, 1, 1, p, 1));
    HOST_CHECK(!wf_constants(c, 1, 3, 0, 1, 1, 0, p, 1));
    HOST_CHECK(!wf_constants(c, 1, 3, 0, NAN, 1, 0, p, 1));
    HOST_CHECK(!wf_constants(c, 1, 2, 0, 0, 1, -1, p, 1));
    HOST_CHECK(!wf_constants(c, 1, 1, 0, 0, 1, INFINITY, p, 1));
    for (unsigned sign = 0; sign < 2; sign++)
    {
        p[11] = sign ? 1 : -1;
        p[10] = p[11] * 1.001f;
        for (unsigned w = 0; w < 2; w++)
            for (unsigned mode = 1; mode <= 3; mode++)
            {
                float start = w ? 10 : .2f, end = w ? 100 : 1, density = w ? .02f : 2.f;
                HOST_CHECK(wf_constants(c, 1, mode, 0xff4080c0, start, end, density, p, w));
                HOST_CHECK(fabs(c[4] - 64 / 255.0) < 1e-7 && fabs(c[5] - 128 / 255.0) < 1e-7 &&
                       fabs(c[6] - 192 / 255.0) < 1e-7);
                for (unsigned i = 1; i <= 1000; i++)
                {
                    double eye = p[11] * (double)i, z = w ? i : (p[10] * eye + p[14]) / (p[11] * eye);
                    double f = mode == 1   ? sat(exp(-density * z))
                               : mode == 2 ? sat(exp(-pow(density * z, 2)))
                                           : sat((end - z) / (end - start));
                    HOST_CHECK(fabs(visibility(c, eye) - f) < 1e-7);
                    for (unsigned a = 0; a <= 10; a++)
                    {
                        double ao = a / 10.0, base = .8, add = .1, fog = c[5], vis = 1 - .65 * (1 - ao);
                        double original = fog * (1 - f) + sat(base + add) * f,
                               shaded = fog * (1 - f) + sat(base * vis + add) * f;
                        HOST_CHECK(shaded <= original + 1e-12);
                        HOST_CHECK(fabs((original - shaded) - base * (1 - vis) * f) < 1e-12);
                        if (a == 10 || f == 0)
                            HOST_CHECK(shaded == original);
                        checks++;
                    }
                }
            }
    }
    p[11] = 0;
    HOST_CHECK(!wf_constants(c, 1, 3, 0, 0, 1, 0, p, 0));
    printf("%u fog/material checks, both handedness conventions and W/Z depth PASS\n", checks);
    return 0;
}
