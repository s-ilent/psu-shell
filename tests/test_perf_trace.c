#define PSU_PERF_TRACE 1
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
#include "../modules/highfps/perf_window.h"
static BPerfWindow p;
static void before(unsigned f, unsigned t, BPerfTick q)
{
    bperf_before(&p, f, t, 7, 8, 240, 1000000, q);
}
static int after(unsigned f, unsigned t, BPerfTick q)
{
    return bperf_after(&p, f, t, 7, 8, 240, 1000000, q);
}
int main(int argc, char** argv)
{
    unsigned h[BPT_HEADER], frame = 0xffffff80u, tick = 0xffffff80u;
    BPerfTick now = 0xfffffff000ULL;
    bperf_reset(&p);
    bpt_arm(&p.trace, 1);
    before(frame, tick, now);
    HOST_CHECK(!after(frame, tick, now + 100));
    now += 100;
    for (unsigned i = 0; i < 120; i++)
    {
        ++frame;
        ++tick;
        before(frame, tick, now + 4000);
        HOST_CHECK(p.collect);
        BPerfTick q = now + 4000;
        for (unsigned slot = 1; slot <= 3; slot++)
        {
            p.trace.slot = slot;
            for (unsigned s = BP_SETUP; s <= BP_RESTORE; s++)
            {
                HOST_CHECK(bperf_span(&p, s, q, q + 400));
                q += 400;
            }
        }
        bperf_replay_done(&p, q);
        HOST_CHECK(after(frame, tick, now + 16667) == (i == 119));
        now += 16667;
    }
    HOST_CHECK(p.trace.count == 2160 && p.intervals == 120);
    HOST_CHECK(
        bpt_header(&p.trace, h, p.freq, p.rate, p.intervals, p.ticks, p.queries[0], p.queries[1], p.last, p.elapsed));
    HOST_CHECK(h[0] == BPT_MAGIC && h[8] == 2160 && h[7] == 120 && h[13]);
    if (argc == 2)
    {
        FILE* f = fopen(argv[1], "wb");
        HOST_CHECK(f);
        HOST_CHECK(fwrite(h, sizeof h, 1, f) == 1);
        HOST_CHECK(fwrite(p.trace.rows, sizeof p.trace.rows[0], p.trace.count, f) == p.trace.count);
        HOST_CHECK(!fclose(f));
    }
    bperf_reset(&p);
    HOST_CHECK(p.trace.armed && !p.trace.count);
    for (unsigned i = 0; i < BPT_CAP + 1; i++)
        bpt_span(&p.trace, 0, 1, 2, 0, i, i + 1);
    HOST_CHECK(p.trace.count == BPT_CAP && p.trace.overflow &&
           !bpt_header(&p.trace, h, 1000000, 240, 120, 120, 0, 0, 10000, 10000));
    bpt_arm(&p.trace, 0);
    bpt_span(&p.trace, 0, 1, 2, 0, 1, 2);
    HOST_CHECK(!p.trace.count && !p.trace.overflow);
    bpt_arm(&p.trace, 1);
    bpt_span(&p.trace, 0, 1, 2, 0, 2, 1);
    HOST_CHECK(p.trace.overflow && !p.trace.count);
    puts("2160 complete timeline records; overflow, disarm and invalid-time checks PASS");
    return 0;
}
