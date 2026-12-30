#include <stdint.h>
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
#include <string.h>
#include <math.h>
typedef uint32_t u32;
#include "../modules/highfps/camera_predict.h"
static unsigned decodes;
static int counted_decode(const float* m, double r[3][3], double* p)
{
    ++decodes;
    return bca_decode(m, r, p);
}
#define bca_decode counted_decode
#include "../modules/highfps/lod_pose.h"
#undef bca_decode
static int reference_pose_at(const float* a, const float* b, float* out, double phase)
{
    double x[3][3], y[3][3], p[3], q[3], r[3][3], d, trace = 0;
    int i, j;
    if (!(phase > 0 && phase < 1) || !bca_decode(a, x, p) || !bca_decode(b, y, q))
        return 0;
    for (i = 0; i < 3; i++)
        trace += bca_dot(x[i], y[i]);
    if (trace < 2.0)
        return 0;
    for (i = 0; i < 2; i++)
        for (j = 0; j < 3; j++)
            r[i][j] = x[i][j] + phase * (y[i][j] - x[i][j]);
    for (i = 0; i < 2; i++)
    {
        double n = bca_dot(r[i], r[i]), s = 1;
        int k;
        if (!(n > .74 && n < 1.01))
            return 0;
        for (k = 0; k < 6; k++)
            s *= 1.5 - .5 * n * s * s;
        for (j = 0; j < 3; j++)
            r[i][j] *= s;
    }
    d = bca_dot(r[0], r[1]);
    for (j = 0; j < 3; j++)
        r[1][j] -= d * r[0][j];
    if (!bca_normalize(r[1]))
        return 0;
    r[2][0] = r[0][1] * r[1][2] - r[0][2] * r[1][1];
    r[2][1] = r[0][2] * r[1][0] - r[0][0] * r[1][2];
    r[2][2] = r[0][0] * r[1][1] - r[0][1] * r[1][0];
    for (i = 0; i < 16; i++)
        out[i] = 0;
    for (i = 0; i < 3; i++)
    {
        for (j = 0; j < 3; j++)
            out[4 * i + j] = (float)r[i][j];
        out[12 + i] = (float)((double)a[12 + i] + phase * ((double)b[12 + i] - a[12 + i]));
    }
    out[15] = 1;
    return 1;
}
static int reference_palette_at(const float* a, const float* b, float* out, u32 n, double phase)
{
    u32 i;
    if (!a || !b || !out || !n || n > B_POSE_MAX)
        return 0;
    for (i = 0; i < n; i++)
        if (!reference_pose_at(a + 16 * i, b + 16 * i, out + 16 * i, phase))
            return 0;
    return 1;
}
static BPoseCache cache[B_POSE_CACHE_CAP];
static float a[B_POSE_WORDS], b[B_POSE_WORDS], expected[B_POSE_WORDS], actual[B_POSE_WORDS];
static unsigned cases;
static void matrix(float* m, double angle, float x)
{
    memset(m, 0, 64);
    m[0] = m[5] = (float)cos(angle);
    m[1] = (float)sin(angle);
    m[4] = -m[1];
    m[10] = m[15] = 1;
    m[12] = x;
}
static void compare(u32 frame, u32 src, u32 next, u32 n, double phase)
{
    int x = reference_palette_at(a, b, expected, n, phase),
        y = b_pose_cached_at(cache, frame, src, next, a, b, actual, n, phase);
    HOST_CHECK(x == y);
    if (x)
        HOST_CHECK(!memcmp(expected, actual, n * 64u));
    ++cases;
}
int main(void)
{
    const double phases[] = {.25, 1. / 3, .5, 2. / 3, .75, .999, 0, 1, -.25, NAN};
    for (u32 j = 1; j <= 512; j++)
    {
        u32 n = j % 19 == 0 ? 256 : 1 + j % 13;
        for (u32 i = 0; i < n; i++)
        {
            double theta = (j + i) * .03;
            matrix(a + 16 * i, theta, (float)i);
            matrix(b + 16 * i, theta + (j % 31) * .04, (float)i + 1);
        }
        if (j % 7 == 0)
            b[(n - 1) * 16 + 3] = .1f;
        if (j % 11 == 0)
            a[(n - 1) * 16] = NAN;
        if (j % 13 == 0)
            b[(n - 1) * 16 + 15] = -1;
        if (j % 17 == 0)
            b[(n - 1) * 16] = 2;
        for (u32 p = 0; p < 10; p++)
            compare(j, 0x10000, 0x20000, n, phases[p]);
        b[12] += 1;
        compare(j, 0x10000, 0x20000, n, .5);
        compare(j, 0x10000, 0x20000, n, .75);
        compare(j, 0x11000, 0x20000, n, .5);
        compare(j, 0x10000, 0x20000, n, .5);
    }
    for (u32 i = 0; i < 256; i++)
    {
        matrix(a + 16 * i, .1, 1);
        matrix(b + 16 * i, .3, 2);
    }
    memset(cache, 0, sizeof cache);
    decodes = 0;
    HOST_CHECK(b_pose_cached_at(cache, 1000, 0x10000, 0x20000, a, b, actual, 256, .25));
    HOST_CHECK(decodes == 512);
    HOST_CHECK(b_pose_cached_at(cache, 1000, 0x10000, 0x20000, a, b, actual, 256, .5));
    HOST_CHECK(b_pose_cached_at(cache, 1000, 0x10000, 0x20000, a, b, actual, 256, .75));
    HOST_CHECK(decodes == 512);
    /* Mutation, frame boundary, and direct-map collision require fresh admission. */
    b[12] = 3;
    HOST_CHECK(b_pose_cached_at(cache, 1000, 0x10000, 0x20000, a, b, actual, 256, .5));
    HOST_CHECK(decodes == 1024);
    HOST_CHECK(b_pose_cached_at(cache, 1001, 0x10000, 0x20000, a, b, actual, 256, .5));
    HOST_CHECK(decodes == 1536);
    HOST_CHECK(b_pose_cached_at(cache, 1001, 0x10200, 0x20000, a, b, actual, 256, .5));
    HOST_CHECK(decodes == 2048);
    HOST_CHECK(b_pose_cached_at(cache, 1001, 0x10000, 0x20000, a, b, actual, 256, .5));
    HOST_CHECK(decodes == 2560);
    b[0] = NAN;
    HOST_CHECK(!b_pose_cached_at(cache, 1001, 0x10000, 0x20000, a, b, actual, 256, .5));
    HOST_CHECK(!b_pose_cached_at(cache, 1001, 0x10000, 0x20000, a, b, actual, 0, .5));
    printf("%u LOD palette decisions and exact accepted bytes PASS; 1536 -> 512 decodes for 256 bones / 3 phases; "
           "mutation, frame, collision and invalid source PASS\n",
           cases);
    return 0;
}
