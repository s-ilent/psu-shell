#define PSU_PERF_TRACE 1
#include "../modules/highfps/perf_window.h"
static BPerfWindow stats;
static unsigned h[BPT_HEADER];
void arm(int active)
{
    bpt_arm(&stats.trace, active);
}
void before(unsigned frame, unsigned tick, unsigned long long now)
{
    bperf_before(&stats, frame, tick, 7, 8, 240, 1000000, now);
}
void stage(unsigned s, unsigned slot, unsigned long long start, unsigned long long end)
{
    stats.trace.slot = slot;
    bperf_span(&stats, s, start, end);
}
void done(unsigned long long now)
{
    bperf_replay_done(&stats, now);
}
int after(unsigned frame, unsigned tick, unsigned long long now)
{
    return bperf_after(&stats, frame, tick, 7, 8, 240, 1000000, now);
}
unsigned* header(void)
{
    return bpt_header(&stats.trace, h, stats.freq, stats.rate, stats.intervals, stats.ticks, stats.queries[0],
                      stats.queries[1], stats.last, stats.elapsed)
               ? h
               : 0;
}
