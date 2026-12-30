typedef unsigned long u32;
typedef unsigned long long TimingTick;
#include "../modules/highfps/perf_window.h"
static BPerfWindow stats;
void before(u32 frame, u32 tick, u32 root, u32 gen, u32 rate, u32 freq, TimingTick now)
{
    bperf_before(&stats, frame, tick, root, gen, rate, freq, now);
}
void query(int replay)
{
    stats.in_replay = replay;
    bperf_query(&stats);
}
void stage(u32 s, TimingTick start, TimingTick end)
{
    bperf_span(&stats, s, start, end);
}
void done(TimingTick now)
{
    bperf_replay_done(&stats, now);
}
int after(u32 frame, u32 tick, u32 root, u32 gen, u32 rate, u32 freq, TimingTick now)
{
    return bperf_after(&stats, frame, tick, root, gen, rate, freq, now);
}
void reset(void)
{
    bperf_reset(&stats);
}
