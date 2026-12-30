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
static void before(unsigned frame, unsigned tick, unsigned rate, BPerfTick now)
{
    bperf_before(&p, frame, tick, 7, 8, rate, 1000000, now);
}
static int after(unsigned frame, unsigned tick, unsigned rate, BPerfTick now)
{
    return bperf_after(&p, frame, tick, 7, 8, rate, 1000000, now);
}
static void init(void)
{
    bperf_reset(&p);
    before(100, 200, 120, 1000);
    HOST_CHECK(!p.collect && !after(100, 200, 120, 2000) && p.valid);
}
int main(void)
{
    unsigned cases = 0;
    for (unsigned rate = 60; rate <= 240; rate += 60)
        for (unsigned slow = 0; slow < 2; slow++)
        {
            bperf_reset(&p);
            unsigned frame = 0xffffff80u, tick = 0xffffff80u;
            BPerfTick now = 0xfffffff000ULL, dt = slow ? 33334 : 16667;
            before(frame, tick, rate, now);
            HOST_CHECK(!after(frame, tick, rate, now + 100));
            now += 100;
            for (unsigned batch = 0; batch < 5; batch++)
            {
                for (unsigned i = 0; i < BP_WINDOW; i++)
                {
                    unsigned q = rate / 60 - 1;
                    frame++;
                    tick += i % 11 ? 1 : 0;
                    for (unsigned j = 0; j < 7; j++)
                        bperf_query(&p);
                    before(frame, tick, rate, now + 5000);
                    HOST_CHECK(p.collect);
                    p.in_replay = 1;
                    BPerfTick t = now + 5000;
                    for (unsigned j = 0; j < q; j++)
                    {
                        bperf_query(&p);
                        bperf_query(&p);
                        for (unsigned s = BP_SETUP; s <= BP_RESTORE; s++)
                        {
                            HOST_CHECK(bperf_span(&p, s, t, t + 500));
                            t += 500;
                            cases++;
                        }
                    }
                    p.in_replay = 0;
                    bperf_replay_done(&p, t);
                    HOST_CHECK(after(frame, tick, rate, now + dt) == (i + 1 == BP_WINDOW));
                    now += dt;
                    cases++;
                }
                HOST_CHECK(p.intervals == 120 && p.ticks == 109 && p.elapsed == 120 * dt);
                HOST_CHECK(p.queries[0] == 840 && p.queries[1] == 240 * (rate / 60 - 1));
                HOST_CHECK(p.stage[BP_NATIVE].total == 600000 && p.stage[BP_NATIVE].peak == 5000);
                HOST_CHECK(p.stage[BP_REPLAY].total == 120 * 2500 * (rate / 60 - 1));
                HOST_CHECK(p.stage[BP_PACE].total + p.stage[BP_REPLAY].total + p.stage[BP_NATIVE].total == p.elapsed);
                for (unsigned s = BP_SETUP; s <= BP_RESTORE; s++)
                    HOST_CHECK(p.stage[s].n == 120 * (rate / 60 - 1) && p.stage[s].total == 60000 * (rate / 60 - 1));
                bperf_clear_stats(&p);
                HOST_CHECK(p.valid && !p.collect && !p.intervals);
            }
        }
    for (unsigned fault = 0; fault < 8; fault++)
    {
        init();
        unsigned f = 101, t = 201, root = 7, g = 8, rate = 120, freq = 1000000;
        BPerfTick now = 3000;
        switch (fault)
        {
        case 0:
            f++;
            break;
        case 1:
            t += 5;
            break;
        case 2:
            root++;
            break;
        case 3:
            g++;
            break;
        case 4:
            rate = 144;
            break;
        case 5:
            freq++;
            break;
        case 6:
            now = 100;
            break;
        case 7:
            p.pending = 1;
            break;
        }
        bperf_before(&p, f, t, root, g, rate, freq, now);
        HOST_CHECK(!p.collect && !p.intervals);
        HOST_CHECK(!bperf_after(&p, f, t, root, g, rate, freq, now + 1));
        HOST_CHECK(p.valid);
        cases++;
    }
    init();
    before(101, 201, 120, 3000);
    HOST_CHECK(!after(101, 202, 120, 4000) && !p.valid);
    cases++;
    init();
    before(101, 201, 120, 3000);
    HOST_CHECK(!bperf_span(&p, BP_DRAW_A, 4000, 3999) && !p.valid);
    cases++;
    init();
    before(101, 201, 120, 3000);
    p.stage[BP_DRAW_A].total = ~0ULL;
    HOST_CHECK(!bperf_span(&p, BP_DRAW_A, 4000, 4001) && !p.valid);
    cases++;
    init();
    before(101, 201, 120, 3000);
    bperf_replay_done(&p, 2999);
    HOST_CHECK(!p.valid);
    cases++;
    init();
    p.queries[0] = ~0u;
    bperf_query(&p);
    HOST_CHECK(p.queries[0] == ~0u);
    cases++;
    printf("%u aggregate pacing and replay stage cases PASS\n", cases);
    return 0;
}
