#define PSU_PERF_TRACE 1
#include "../modules/highfps/perf_window.h"
static BPerfWindow perf;
void reset(void)
{
    bperf_reset(&perf);
}
void enter(BPHToken* t, unsigned long id, unsigned long phase, unsigned long q)
{
    bph_enter(&perf.trace.hooks, t, id, phase, q);
}
void leave(BPHToken* t, unsigned long q, int ok, unsigned long long a, unsigned long long b)
{
    bph_leave(&perf.trace.hooks, t, q, ok, a, b);
}
