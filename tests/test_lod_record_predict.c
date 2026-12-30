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
typedef uint32_t u32;
typedef uint8_t u8;
#include "../modules/highfps/lod_replay.h"
#include "../modules/highfps/lod_world.h"
static LWHistory h[LW_HIST];
static LWBinding binding;
static int reference(const LWHistory* h, const LWBinding* b, u32 frame, u32 child, u32 base, u32 root, const u8* rec,
                     const float* world, double phase, float* out)
{
    const LWHistory* s;
    u32 i;
    double len = 0, d[3];
    if (b->frame != frame || b->child != child || b->base != base || b->hist >= LW_HIST || !(phase > 0 && phase < 1))
        return 0;
    s = h + b->hist;
    if (s->frame != frame || !s->valid || s->bad || s->key.root != root)
        return 0;
    for (i = 0; i < B_LOD_STRIDE; i++)
        if (!b_lod_mutable(i) && rec[i] != b->record[i])
            return 0;
    for (i = 0; i < 16; i++)
        if (!lw_finite(world[i]))
            return 0;
    if (world[3] != 0 || world[7] != 0 || world[11] != 0 || world[15] != 1)
        return 0;
    for (i = 0; i < 3; i++)
    {
        union
        {
            float f;
            u8 b[4];
        } p;
        u32 j;
        for (j = 0; j < 4; j++)
            p.b[j] = rec[0x30 + 4 * i + j];
        if (p.f != s->curr[i] || world[12 + i] != p.f)
            return 0;
        d[i] = (double)s->curr[i] - s->prev[i];
        len += d[i] * d[i];
    }
    if (!(len > 0 && len <= 25))
        return 0;
    for (i = 0; i < 16; i++)
        out[i] = world[i];
    for (i = 0; i < 3; i++)
    {
        out[12 + i] = (float)(world[12 + i] + phase * d[i]);
        if (!lw_finite(out[12 + i]))
            return 0;
    }
    return 1;
}
int main(void)
{
    const double phases[] = {.25, 1. / 3, .5, 2. / 3, .75};
    LWKey k = {1, 2, 3, 4};
    float p[3] = {1, 2, 3}, world[16] = {2, 0, 0, 0, 0, 3, 0, 0, 0, 0, .5, 0, 0, 0, 0, 1}, expected[16], actual[16];
    u8 buf[B_LOD_STRIDE + 3], original[B_LOD_STRIDE];
    u32 cases = 0, accepted = 0;
    HOST_CHECK(lw_observe(h, &k, 1, p) < LW_HIST);
    p[0] = 3;
    p[1] = 1;
    u32 idx = lw_observe(h, &k, 2, p);
    HOST_CHECK(idx < LW_HIST);
    for (u32 i = 0; i < B_LOD_STRIDE; i++)
        original[i] = (u8)(i * 17u + 3u);
    memcpy(original + 0x30, p, 12);
    memcpy(world + 12, p, 12);
    HOST_CHECK(lw_bind(&binding, 2, 5, 6, idx, original));
    for (u32 align = 0; align < 4; align++)
    {
        u8* rec = buf + align;
        for (u32 off = 0; off < B_LOD_STRIDE; off++)
            for (u32 val = 0; val < 256; val++)
                for (u32 phase = 0; phase < 5; phase++)
                {
                    memcpy(rec, original, B_LOD_STRIDE);
                    rec[off] = (u8)val;
                    int x = reference(h, &binding, 2, 5, 6, 4, rec, world, phases[phase], expected),
                        y = lw_predict(h, &binding, 2, 5, 6, 4, rec, world, phases[phase], actual);
                    HOST_CHECK(x == y);
                    if (x)
                    {
                        HOST_CHECK(!memcmp(expected, actual, sizeof actual));
                        ++accepted;
                    }
                    ++cases;
                }
        memcpy(rec, original, B_LOD_STRIDE);
        rec[0x22] ^= 0xff;
        rec[0x23] ^= 0xff;
        rec[0x42] ^= 0xff;
        HOST_CHECK(lw_predict(h, &binding, 2, 5, 6, 4, rec, world, .5, actual));
        rec[0x24] ^= 1;
        HOST_CHECK(!lw_predict(h, &binding, 2, 5, 6, 4, rec, world, .5, actual));
    }
    printf("%u differential LOD record predictions, %u exact accepted output bytes PASS\n", cases, accepted);
    return 0;
}
