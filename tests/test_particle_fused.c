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
#include "../modules/highfps/particle_audit.h"
#include "../modules/highfps/particle_move.h"
static BPMEntry history[BPM_CAP];
static u32 a[BPM_WORDS], b[BPM_WORDS], expected[BPM_WORDS], actual[BPM_WORDS];
static unsigned cases, accepted;
static int reference_predict(BPMEntry* h, const BPMKey* k, u32 frame, u32 clock, const u32* data, double phase,
                             u32* out)
{
    BPMEntry* s;
    u32 i, j;
    float v;
    if (!frame || !bpm_valid(k) || !(phase > 0 && phase < 1))
        return 0;
    s = bpm_find(h, k);
    if (s->frame != frame || !s->valid || s->bad || !bpm_key(&s->key, k) || s->clock != clock ||
        !bpm_same(s->curr, data, k->count * k->stride))
        return 0;
    bpm_copy(out, data, k->count * k->stride);
    for (i = 0; i < k->count; i++)
        for (j = 0; j < 3; j++)
        {
            v = (float)(bpm_float(data[i * k->stride + j]) + phase * s->delta[j]);
            if (!bpm_finite(v))
                return 0;
            out[i * k->stride + j] = bpm_bits(v);
        }
    return 1;
}
static void check(BPMKey* k, u32 frame, u32 clock, double phase)
{
    int x = reference_predict(history, k, frame, clock, b, phase, expected),
        y = bpm_predict(history, k, frame, clock, b, phase, actual);
    HOST_CHECK(x == y);
    if (x)
    {
        HOST_CHECK(!memcmp(expected, actual, k->count * k->stride * 4));
        ++accepted;
    }
    ++cases;
}
int main(void)
{
    const double phases[] = {.25, 1. / 3, .5, 2. / 3, .75, .999, 0, 1, -.1, NAN};
    BPMKey k = {{1, 2, 0, 3, 4, 0, 5}, 6, 7, 2, 0, 8, 4};
    for (u32 stride = 4; stride <= 6; stride += 2)
        for (u32 n = 2; n <= 128; n++)
            for (u32 mode = 0; mode < 8; mode++)
            {
                k.count = n;
                k.stride = stride;
                bpm_clear(history);
                for (u32 i = 0; i < n; i++)
                    for (u32 j = 0; j < stride; j++)
                    {
                        u32 off = i * stride + j;
                        if (j < 3)
                        {
                            float v = mode == 1 ? 99999.f : ((float)i - 64) * .125f + j;
                            float d = mode == 2 ? -2.f : 1.f;
                            a[off] = bpm_bits(v);
                            b[off] = bpm_bits(v + d);
                        }
                        else
                            a[off] = b[off] = 0x7fc00000u ^ (i * 0x12345u + j);
                    }
                if (mode == 3)
                    b[(n - 1) * stride + 3] ^= 1;
                if (mode == 4)
                    b[(n - 1) * stride] = bpm_bits(100.f);
                if (mode == 5)
                    b[(n - 1) * stride] = 0x7fc00000u;
                HOST_CHECK(!bpm_observe(history, &k, 1, 8, a));
                bpm_observe(history, &k, 2, mode == 6 ? 17 : 16, b);
                for (u32 p = 0; p < 10; p++)
                    check(&k, 2, 16, phases[p]);
                b[(n - 1) * stride + 3] ^= 1;
                check(&k, 2, 16, .5);
                b[(n - 1) * stride + 3] ^= 1;
                check(&k, 3, 16, .5);
                check(&k, 2, 17, .5);
                HOST_CHECK(!bpm_observe(history, &k, 2, 16, b));
                check(&k, 2, 16, .5);
            }
    printf("%u particle decisions, %u exact accepted outputs PASS; 3 fewer output writes per vertex\n", cases,
           accepted);
    return 0;
}
