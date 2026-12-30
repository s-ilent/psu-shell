#ifndef PSU_HIGHFPS_PERF_HOOKS_H
#define PSU_HIGHFPS_PERF_HOOKS_H
/* Developer capture only: outer callback attribution, not native function
   duration. Nested callback entries are counted but their time/queries belong
   to the outer callback. No per-invocation clock unless selected for sampling. */
enum
{
    BPH_CAMERA,
    BPH_GROUP,
    BPH_FONT,
    BPH_LOD,
    BPH_MODEL,
    BPH_MOTION,
    BPH_MATERIAL,
    BPH_PARTICLE,
    BPH_CSD,
    BPH_LOCK,
    BPH_COUNT
};
typedef struct
{
    unsigned calls, nested, queries, samples, missed;
    unsigned long long total, peak;
} BPHStats;
typedef struct
{
    unsigned epoch, active;
    BPHStats stats[2][BPH_COUNT];
} BPHWindow;
typedef struct
{
    unsigned epoch, phase, family, queries, outer, sample;
} BPHToken;
static unsigned bph_family(unsigned id)
{
    if (id == 13 || id == 16 || id == 17 || id == 77 || id == 78)
        return BPH_CAMERA;
    if (id == 20)
        return BPH_GROUP;
    if (id == 11)
        return BPH_FONT;
    if (id == 58 || id == 68 || id == 69)
        return BPH_LOD;
    if (id == 59)
        return BPH_MODEL;
    if (id >= 60 && id <= 67)
        return BPH_MOTION;
    if (id == 70 || id == 76)
        return BPH_MATERIAL;
    if (id >= 71 && id <= 75)
        return BPH_PARTICLE;
    if (id >= 79 && id <= 93)
        return BPH_CSD;
    if (id == 40)
        return BPH_LOCK;
    return BPH_COUNT;
}
static void bph_clear(BPHWindow* w)
{
    unsigned p, i;
    ++w->epoch;
    w->active = 0;
    for (p = 0; p < 2; p++)
        for (i = 0; i < BPH_COUNT; i++)
        {
            BPHStats* s = &w->stats[p][i];
            s->calls = s->nested = s->queries = s->samples = s->missed = 0;
            s->total = s->peak = 0;
        }
}
static void bph_add(unsigned* n, unsigned d)
{
    *n = d > ~0u - *n ? ~0u : *n + d;
}
/* First call, then one dispersed sample per complete 64-call block. */
static int bph_sample(unsigned seq, unsigned family, unsigned phase)
{
    if (seq < 64u)
        return seq == 0;
    return (seq & 63u) == ((((seq >> 6) + family * 11u + phase * 23u) * 0x9e3779b9u) >> 26);
}
static void bph_enter(BPHWindow* w, BPHToken* t, unsigned id, unsigned phase, unsigned queries)
{
    unsigned f = bph_family(id);
    BPHStats* s;
    t->outer = t->sample = 0;
    if (f == BPH_COUNT || phase > 1)
        return;
    s = &w->stats[phase][f];
    if (w->active)
    {
        bph_add(&s->nested, 1);
        return;
    }
    t->epoch = w->epoch;
    t->phase = phase;
    t->family = f;
    t->queries = queries;
    t->outer = 1;
    t->sample = s->calls != ~0u && bph_sample(s->calls, f, phase);
    bph_add(&s->calls, 1);
    w->active = 1;
}
static void bph_leave(BPHWindow* w, const BPHToken* t, unsigned queries, int clock_ok, unsigned long long start,
                      unsigned long long end)
{
    BPHStats* s;
    unsigned long long d;
    if (!t->outer || !w->active || t->epoch != w->epoch)
        return;
    w->active = 0;
    s = &w->stats[t->phase][t->family];
    if (queries >= t->queries)
        bph_add(&s->queries, queries - t->queries);
    if (!t->sample)
        return;
    if (!clock_ok || end < start || s->samples == ~0u)
    {
        bph_add(&s->missed, 1);
        return;
    }
    d = end - start;
    if (s->total > ~0ULL - d)
    {
        bph_add(&s->missed, 1);
        return;
    }
    ++s->samples;
    s->total += d;
    if (d > s->peak)
        s->peak = d;
}
#endif
