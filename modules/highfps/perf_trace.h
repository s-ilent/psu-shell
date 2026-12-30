#ifndef PSU_HIGHFPS_PERF_TRACE_H
#define PSU_HIGHFPS_PERF_TRACE_H
/* Optional bounded offline capture. All binary words are little-endian
   unsigned 32-bit on the supported x86 build. No allocation or I/O here. */
#include "perf_hooks.h"
#define BPT_CAP 4096u
#define BPT_HEADER 16u
#define BPT_WORDS 8u
#define BPT_MAGIC 0x54555350u
#define BPT_VERSION 1u
typedef struct
{
    unsigned armed, count, overflow, slot;
    unsigned rows[BPT_CAP][BPT_WORDS];
    BPHWindow hooks;
} BPerfTrace;
static void bpt_clear(BPerfTrace* t)
{
    t->count = t->overflow = t->slot = 0;
    bph_clear(&t->hooks);
}
static void bpt_arm(BPerfTrace* t, int armed)
{
    bpt_clear(t);
    t->armed = armed != 0;
}
static void bpt_span(BPerfTrace* t, unsigned stage, unsigned frame, unsigned tick, unsigned slot,
                     unsigned long long start, unsigned long long end)
{
    unsigned* r;
    if (!t->armed || t->overflow)
        return;
    if (t->count >= BPT_CAP || end < start)
    {
        t->overflow = 1;
        return;
    }
    r = t->rows[t->count++];
    r[0] = stage;
    r[1] = frame;
    r[2] = tick;
    r[3] = slot;
    r[4] = (unsigned)start;
    r[5] = (unsigned)(start >> 32);
    r[6] = (unsigned)end;
    r[7] = (unsigned)(end >> 32);
}
/* Called only after a complete aggregate window. First row is native work;
   elapsed already partitions the measured interval. Header and rows are
   written separately, and the offline decoder rejects truncated files. */
static int bpt_header(BPerfTrace* t, unsigned* h, unsigned freq, unsigned rate, unsigned intervals, unsigned ticks,
                      unsigned native_queries, unsigned replay_queries, unsigned long long end,
                      unsigned long long elapsed)
{
    unsigned long long start;
    if (!t->armed || t->overflow || !freq || !intervals || !elapsed || end < elapsed || t->count < 3u * intervals ||
        t->count > BPT_CAP || t->rows[0][0] != 0)
        return 0;
    start = end - elapsed;
    if (t->rows[0][4] != (unsigned)start || t->rows[0][5] != (unsigned)(start >> 32))
        return 0;
    h[0] = BPT_MAGIC;
    h[1] = BPT_VERSION;
    h[2] = BPT_HEADER;
    h[3] = BPT_WORDS;
    h[4] = freq;
    h[5] = rate;
    h[6] = intervals;
    h[7] = ticks;
    h[8] = t->count;
    h[9] = native_queries;
    h[10] = replay_queries;
    h[11] = 0;
    h[12] = (unsigned)start;
    h[13] = (unsigned)(start >> 32);
    h[14] = (unsigned)end;
    h[15] = (unsigned)(end >> 32);
    return 1;
}
#endif
