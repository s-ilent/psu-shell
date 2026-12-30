#ifndef PSU_HIGHFPS_PERF_WINDOW_H
#define PSU_HIGHFPS_PERF_WINDOW_H
/* One native pacing owner, one game thread. Measurements never influence
   eligibility, pacing, queue mutation, or native restoration. */
#ifdef PSU_PERF_TRACE
#include "perf_trace.h"
#endif
typedef unsigned long long BPerfTick;
enum
{
    BP_NATIVE,
    BP_REPLAY,
    BP_SETUP,
    BP_DRAW_A,
    BP_DRAW_B,
    BP_PRESENT,
    BP_RESTORE,
    BP_PACE,
    BP_STAGE_COUNT
};
#define BP_WINDOW 120u
typedef struct
{
    BPerfTick total, peak;
    unsigned n;
} BPerfSpan;
typedef struct
{
    unsigned valid, pending, collect, in_replay, frame, tick, root, generation, rate, freq;
    unsigned intervals, ticks, queries[2];
    BPerfTick last, before, after_replay, elapsed;
    BPerfSpan stage[BP_STAGE_COUNT];
#ifdef PSU_PERF_TRACE
    BPerfTrace trace;
#endif
} BPerfWindow;
static void bperf_clear_stats(BPerfWindow* p)
{
    unsigned i;
#ifdef PSU_PERF_TRACE
    bpt_clear(&p->trace);
#endif
    p->intervals = p->ticks = p->queries[0] = p->queries[1] = 0;
    p->elapsed = 0;
    for (i = 0; i < BP_STAGE_COUNT; i++)
    {
        p->stage[i].n = 0;
        p->stage[i].total = p->stage[i].peak = 0;
    }
}
static void bperf_reset(BPerfWindow* p)
{
    p->valid = p->pending = p->collect = p->in_replay = 0;
    bperf_clear_stats(p);
}
static int bperf_span(BPerfWindow* p, unsigned stage, BPerfTick start, BPerfTick end)
{
    BPerfSpan* s;
    BPerfTick d;
    if (!p->collect)
        return 0;
    if (stage >= BP_STAGE_COUNT || end < start)
    {
        bperf_reset(p);
        return 0;
    }
    d = end - start;
    s = p->stage + stage;
    if (s->total > ~0ULL - d || s->n == ~0u)
    {
        bperf_reset(p);
        return 0;
    }
    s->total += d;
    if (d > s->peak)
        s->peak = d;
    ++s->n;
#ifdef PSU_PERF_TRACE
    bpt_span(&p->trace, stage, p->frame, p->tick, stage >= BP_SETUP && stage <= BP_RESTORE ? p->trace.slot : 0, start,
             end);
#endif
    return 1;
}
static void bperf_before(BPerfWindow* p, unsigned frame, unsigned tick, unsigned root, unsigned generation,
                         unsigned rate, unsigned freq, BPerfTick now)
{
    unsigned advance = tick - p->tick;
    if (!root || freq < 240u)
    {
        bperf_reset(p);
        return;
    }
    if (p->pending || !p->valid || frame - p->frame != 1u || root != p->root || generation != p->generation ||
        rate != p->rate || freq != p->freq || advance > 4u || now < p->last)
        bperf_reset(p);
    p->collect = p->valid;
    p->pending = 1;
    p->frame = frame;
    p->tick = tick;
    p->root = root;
    p->generation = generation;
    p->rate = rate;
    p->freq = freq;
    p->before = p->after_replay = now;
    if (p->collect)
    {
        p->ticks += advance;
        bperf_span(p, BP_NATIVE, p->last, now);
    }
}
static void bperf_replay_done(BPerfWindow* p, BPerfTick now)
{
    if (!p->pending)
        return;
    if (now < p->before)
    {
        bperf_reset(p);
        return;
    }
    p->after_replay = now;
    bperf_span(p, BP_REPLAY, p->before, now);
}
static int bperf_after(BPerfWindow* p, unsigned frame, unsigned tick, unsigned root, unsigned generation, unsigned rate,
                       unsigned freq, BPerfTick now)
{
    BPerfTick d;
    if (!p->pending || frame != p->frame || tick != p->tick || root != p->root || generation != p->generation ||
        rate != p->rate || freq != p->freq || now < p->after_replay)
    {
        bperf_reset(p);
        return 0;
    }
    p->pending = 0;
    p->in_replay = 0;
    if (p->collect)
    {
        d = now - p->last;
        if (p->elapsed > ~0ULL - d || !bperf_span(p, BP_PACE, p->after_replay, now))
        {
            bperf_reset(p);
            return 0;
        }
        p->elapsed += d;
        ++p->intervals;
    }
    p->last = now;
    p->valid = 1;
    p->collect = 0;
    return p->intervals == BP_WINDOW;
}
/* Count actual OS query invocations, not cache hits or rejected spans. */
static void bperf_query(BPerfWindow* p)
{
    if (p->valid)
    {
        unsigned* n = p->queries + (p->in_replay != 0);
        if (*n != ~0u)
            ++*n;
    }
}
#endif
