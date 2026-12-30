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
#include <stddef.h>
typedef uint32_t u32;
#include "../modules/highfps/camera_predict.h"
static unsigned decodes;
static int counted_decode(const float* m, double r[3][3], double* p)
{
    ++decodes;
    return bca_decode(m, r, p);
}
#define bca_decode counted_decode
#include "../modules/highfps/model_pose.h"
#undef bca_decode
static BModelHistory history[B_MODEL_SLOTS];
static float prev[B_MODEL_WORDS], curr[B_MODEL_WORDS], expected[B_MODEL_WORDS];
static unsigned cases;
_Static_assert(sizeof(BModelHistory) % 16 == 0 && offsetof(BModelHistory, scratch) % 16 == 0, "scratch alignment");
/* Pre-optimization scalar reference, independent of the prepared helper. */
static int reference_matrix(const float* prev, const float* curr, float* out, double phase)
{
    double a[3][3], b[3][3], c[3][3], p[3], q[3], d[3], dot, trace = 0;
    int i, j;
    if (!(phase > 0 && phase < 1) || !bca_decode(prev, a, p) || !bca_decode(curr, b, q))
        return 0;
    for (i = 0; i < 3; i++)
    {
        d[i] = (double)curr[12 + i] - prev[12 + i];
        trace += bca_dot(a[i], b[i]);
    }
    if (bca_dot(d, d) > 25 || trace < 2.931851653)
        return 0;
    for (i = 0; i < 2; i++)
        for (j = 0; j < 3; j++)
            c[i][j] = b[i][j] + phase * (b[i][j] - a[i][j]);
    if (!bca_normalize(c[0]))
        return 0;
    dot = bca_dot(c[0], c[1]);
    for (j = 0; j < 3; j++)
        c[1][j] -= dot * c[0][j];
    if (!bca_normalize(c[1]))
        return 0;
    c[2][0] = c[0][1] * c[1][2] - c[0][2] * c[1][1];
    c[2][1] = c[0][2] * c[1][0] - c[0][0] * c[1][2];
    c[2][2] = c[0][0] * c[1][1] - c[0][1] * c[1][0];
    for (i = 0; i < 16; i++)
        out[i] = 0;
    for (i = 0; i < 3; i++)
    {
        for (j = 0; j < 3; j++)
            out[4 * i + j] = (float)c[i][j];
        out[12 + i] = (float)(curr[12 + i] + phase * d[i]);
    }
    out[15] = 1;
    return 1;
}
static int reference(u32 n, double phase)
{
    for (u32 i = 0; i < n; i++)
    {
        const float *a = prev + 16 * i, *b = curr + 16 * i;
        float* out = expected + 16 * i;
        if (bm_same(a, b, 16))
        {
            double r[3][3], p[3];
            if (!bca_decode(b, r, p))
                return 0;
            bm_copy(out, b, 16);
        }
        else if (!reference_matrix(a, b, out, phase))
            return 0;
    }
    return 1;
}
static void matrix(float* m, double angle, float x, float y, float z)
{
    memset(m, 0, 16 * sizeof(float));
    m[0] = m[5] = (float)cos(angle);
    m[1] = (float)sin(angle);
    m[4] = -m[1];
    m[10] = m[15] = 1;
    m[12] = x;
    m[13] = y;
    m[14] = z;
}
static void compare(BModelKey* k, u32 frame, double phase)
{
    int ok = reference(k->n, phase);
    float* p = bm_replay_at(history, k, frame, curr, phase);
    HOST_CHECK(ok == (p != 0));
    if (ok)
        HOST_CHECK(!memcmp(expected, p, k->n * 16 * sizeof(float)));
    ++cases;
}
int main(void)
{
    const double phases[] = {0, .25, 1. / 3, .5, 2. / 3, .75, .999, 1, -.1, NAN};
    BModelKey k = {1, 2, 3, 4, 5, 6, 1};
    for (u32 j = 0; j < 800; j++)
    {
        k.n = j % 19 == 0 ? 256 : 1 + j % 13;
        bm_clear(history);
        for (u32 i = 0; i < k.n; i++)
        {
            double angle = ((j * 17 + i * 7) % 360) * .017453292519943295;
            matrix(prev + 16 * i, angle, (float)i, (float)j * .25f, -.25f * i);
            if (i % 3 == 0 && j % 2 == 0)
                memcpy(curr + 16 * i, prev + 16 * i, 64);
            else
                matrix(curr + 16 * i, angle + ((int)(j % 31) - 15) * .01, (float)i + (float)(j % 11) * .5f,
                       (float)j * .25f, -.25f * i);
        }
        if (j % 7 == 0)
            curr[(k.n - 1) * 16 + 3] = .1f;
        if (j % 11 == 0)
            curr[(k.n - 1) * 16 + 0] = NAN;
        if (j % 17 == 0)
            prev[(k.n - 1) * 16 + 0] = 2;
        if (j % 23 == 0)
            curr[(k.n - 1) * 16 + 12] += 6;
        if (j % 29 == 0)
            curr[(k.n - 1) * 16 + 15] = -1;
        HOST_CHECK(bm_observe(history, &k, 1, prev));
        HOST_CHECK(bm_observe(history, &k, 2, curr));
        for (unsigned p = 0; p < sizeof(phases) / sizeof(phases[0]); p++)
            compare(&k, 2, phases[p]);
        compare(&k, 2, .5);
    }
    bm_clear(history);
    k.n = 256;
    for (u32 i = 0; i < k.n; i++)
    {
        matrix(prev + 16 * i, 0, 0, 0, 0);
        matrix(curr + 16 * i, .1, 1, 0, 0);
    }
    HOST_CHECK(bm_observe(history, &k, 1, prev));
    HOST_CHECK(bm_observe(history, &k, 2, curr));
    decodes = 0;
    compare(&k, 2, .25);
    HOST_CHECK(decodes == 512);
    compare(&k, 2, .5);
    compare(&k, 2, .75);
    HOST_CHECK(decodes == 512);
    HOST_CHECK(history[0].prepared);
    curr[12] = 2;
    HOST_CHECK(!bm_replay_at(history, &k, 2, curr, .5));
    HOST_CHECK(!bm_observe(history, &k, 2, curr));
    curr[12] = 1;
    HOST_CHECK(!bm_replay_at(history, &k, 2, curr, .5));
    HOST_CHECK(bm_observe(history, &k, 3, curr) && !history[0].prepared);
    HOST_CHECK(!bm_replay_at(history, &k, 3, curr, .5));
    memcpy(prev, curr, sizeof prev);
    curr[12] += 6;
    HOST_CHECK(bm_observe(history, &k, 4, curr));
    compare(&k, 4, .5);
    HOST_CHECK(!history[0].prepared);
    bm_clear(history);
    HOST_CHECK(!bm_replay_at(history, &k, 4, curr, .5));
    printf("%u palette decisions with exact accepted bytes; 1536 -> 512 decode calls for 256 moving bones / 3 phases; "
           "source mutation, poison, next-tick and clear PASS\n",
           cases);
    return 0;
}
