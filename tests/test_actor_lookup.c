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
#include <stddef.h>
#include <string.h>
#include <math.h>
typedef uint32_t u32;
typedef uint8_t u8;
#define B_NATIVE_BONES 256u
#include "../modules/highfps/lod_replay.h"
#include "../modules/highfps/native_draw.h"
#include "../modules/highfps/lod_world.h"
static BNClock clocks[BN_CLOCK_CAP], cref[BN_CLOCK_CAP];
static LWHistory actors[LW_HIST], aref[LW_HIST];
static unsigned cases, cp, ap, cf, af, ch, ah;
static u32 rng = 0x12345678;
static u32 rnd(void)
{
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return rng;
}
static int ref_clock(BNClock* h, u32 owner, u32 model, u32 clip, u32 frame, float time)
{
    u32 i;
    BNClock *s = 0, *free_slot = 0;
    int ok;
    if (!owner || !model || !clip || !frame || !(time >= -1e7f && time <= 1e7f))
        return -1;
    for (i = 0; i < BN_CLOCK_CAP; i++)
    {
        ++cp;
        if (h[i].frame && h[i].owner == owner)
        {
            s = h + i;
            break;
        }
        if (!free_slot && (!h[i].frame || frame - h[i].frame > 1u))
            free_slot = h + i;
    }
    if (!s)
    {
        s = free_slot;
        if (!s)
            return -1;
        s->frame = 0;
    }
    if (s->frame == frame)
    {
        if (s->model != model || s->clip != clip || s->time != time)
            s->bad = 1;
        return s->bad ? -1 : 0;
    }
    ok = s->frame && frame - s->frame == 1u && !s->bad && s->model == model && s->clip == clip && time - s->time == .5f;
    s->owner = owner;
    s->model = model;
    s->clip = clip;
    s->frame = frame;
    s->time = time;
    s->bad = 0;
    s->continuous = ok;
    return ok;
}
static u32 ref_actor(LWHistory* h, const LWKey* k, u32 frame, const float* pos)
{
    u32 i, j = LW_HIST, free_slot = LW_HIST;
    LWHistory* s;
    if (!frame || !k->actor || !k->vtable || !k->root)
        return LW_HIST;
    for (i = 0; i < LW_HIST; i++)
    {
        ++ap;
        if (h[i].frame && h[i].key.actor == k->actor)
        {
            j = i;
            break;
        }
        if (free_slot == LW_HIST && (!h[i].frame || frame - h[i].frame > 1u))
            free_slot = i;
    }
    if (j == LW_HIST)
        j = free_slot;
    if (j == LW_HIST)
        return j;
    s = h + j;
    if (s->frame == frame)
    {
        s->bad = 1;
        return LW_HIST;
    }
    for (i = 0; i < 3; i++)
        if (!lw_finite(pos[i]))
        {
            s->frame = 0;
            return LW_HIST;
        }
    s->valid = s->frame && frame - s->frame == 1u && !s->bad && lw_same_key(&s->key, k);
    for (i = 0; i < 3; i++)
    {
        s->prev[i] = s->curr[i];
        s->curr[i] = pos[i];
    }
    s->key = *k;
    s->frame = frame;
    s->bad = 0;
    return j;
}
static void clock_case(u32 owner, u32 model, u32 clip, u32 frame, float time)
{
    u32 index = clocks[bn_clock_bucket(owner)].hint;
    unsigned before = cp;
    int hit = index && index <= BN_CLOCK_CAP && clocks[index - 1].frame && clocks[index - 1].owner == owner;
    int x = ref_clock(cref, owner, model, clip, frame, time),
        y = bn_clock_step(clocks, owner, model, clip, frame, time);
    HOST_CHECK(x == y);
    if (owner && model && clip && frame && time >= -1e7f && time <= 1e7f)
    {
        cf += 1 + (hit ? 0 : cp - before);
        ch += hit;
    }
    ++cases;
}
static void actor_case(LWKey k, u32 frame, float* p)
{
    u32 index = actors[lw_bucket(k.actor)].hint;
    unsigned before = ap;
    int hit = index && index <= LW_HIST && actors[index - 1].frame && actors[index - 1].key.actor == k.actor;
    u32 x = ref_actor(aref, &k, frame, p), y = lw_observe(actors, &k, frame, p);
    HOST_CHECK(x == y);
    if (frame && k.actor && k.vtable && k.root)
    {
        af += 1 + (hit ? 0 : ap - before);
        ah += hit;
    }
    ++cases;
}
static void state(void)
{
    for (u32 i = 0; i < BN_CLOCK_CAP; i++)
        HOST_CHECK(!memcmp(clocks + i, cref + i, offsetof(BNClock, hint)));
    for (u32 i = 0; i < LW_HIST; i++)
        HOST_CHECK(!memcmp(actors + i, aref + i, offsetof(LWHistory, hint)));
}
static void clear(void)
{
    bn_clock_clear(clocks);
    bn_clock_clear(cref);
    lw_clear(actors);
    lw_clear(aref);
}
int main(void)
{
    float p[3] = {1, 2, 3};
    for (u32 f = 1; f <= 61; f++)
    {
        if (f == 2)
            cp = ap = cf = af = ch = ah = 0;
        for (u32 i = 0; i < BN_CLOCK_CAP; i++)
            clock_case(0x10000 + i * 64, 2, 3, f, f * .5f);
        for (u32 i = 0; i < LW_HIST; i++)
        {
            LWKey k = {0x20000 + i * 128, 2, 3, 4};
            actor_case(k, f, p);
        }
        state();
    }
    printf("stable: clock %u -> %u probes (%u hits); actor %u -> %u probes (%u hits)\n", cp, cf, ch, ap, af, ah);
    HOST_CHECK(cf < cp && af < ap);
    for (u32 round = 0; round < 500; round++)
    {
        u32 f = round < 400 ? 62 + round : 0xffffffd0u + round - 400u;
        if (round % 37 == 0)
            clear();
        for (u32 j = 0; j < 300; j++)
        {
            u32 id = rnd() % 400, mode = rnd() % 16;
            LWKey k = {0x20000 + id * 128, 2 + (mode == 1), 3 + (mode == 2), 4 + (mode == 3)};
            p[0] = mode == 4 ? NAN : (float)id;
            p[1] = (float)round;
            p[2] = 0;
            if (mode == 5)
                k.actor = 0;
            if (mode == 6)
                k.vtable = 0;
            if (mode == 7)
                k.root = 0;
            actor_case(k, f, p);
            clock_case(mode == 5 ? 0 : 0x10000 + id * 64, mode == 6 ? 0 : 2 + (mode == 1), 3 + (mode == 2), f,
                       mode == 4 ? NAN : f * .5f + (mode == 3));
        }
        state();
    }
    printf("%u differential decisions and full authoritative slot comparisons PASS\n", cases);
    return 0;
}
