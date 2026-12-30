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
static BPHWindow w;
int main(void)
{
    static const unsigned ids[BPH_COUNT] = {13, 20, 11, 58, 59, 60, 70, 71, 79, 40};
    unsigned cases = 0;
    for (unsigned p = 0; p < 2; p++)
        for (unsigned f = 0; f < BPH_COUNT; f++)
        {
            BPHToken t, n;
            unsigned expected = 0, q = 0;
            bph_clear(&w);
            for (unsigned i = 0; i < 4096; i++)
            {
                bph_enter(&w, &t, ids[f], p, q);
                HOST_CHECK(t.outer && t.family == f && t.phase == p);
                expected += t.sample;
                bph_enter(&w, &n, ids[(f + 1) % BPH_COUNT], p, q);
                HOST_CHECK(!n.outer && !n.sample);
                bph_leave(&w, &n, q + 2, 1, 1, 2);
                q += 3;
                bph_leave(&w, &t, q, 1, 100, 107);
                HOST_CHECK(!w.active);
                cases++;
            }
            BPHStats* s = &w.stats[p][f];
            HOST_CHECK(expected == 64 && s->calls == 4096 && s->samples == 64 && s->total == 448 && s->peak == 7 &&
                   s->queries == 12288 && !s->missed);
            HOST_CHECK(w.stats[p][(f + 1) % BPH_COUNT].nested == 4096 && !w.stats[p][(f + 1) % BPH_COUNT].queries);
            for (unsigned block = 0; block < 64; block++)
            {
                unsigned n = 0;
                for (unsigned i = 0; i < 64; i++)
                    n += bph_sample(block * 64 + i, f, p);
                HOST_CHECK(n == 1);
                cases++;
            }
        }
    for (unsigned id = 0; id < 100; id++)
    {
        BPHToken t;
        bph_clear(&w);
        bph_enter(&w, &t, id, 0, 0);
        HOST_CHECK(t.outer == (bph_family(id) != BPH_COUNT));
        bph_leave(&w, &t, 0, 0, 0, 0);
        cases++;
    }
    BPHToken t;
    bph_clear(&w);
    bph_enter(&w, &t, 58, 0, 5);
    HOST_CHECK(t.sample);
    bph_leave(&w, &t, 6, 0, 100, 110);
    HOST_CHECK(w.stats[0][BPH_LOD].missed == 1);
    bph_clear(&w);
    bph_enter(&w, &t, 58, 0, 5);
    bph_leave(&w, &t, 5, 1, 100, 99);
    HOST_CHECK(w.stats[0][BPH_LOD].missed == 1);
    bph_clear(&w);
    bph_enter(&w, &t, 58, 0, 5);
    w.stats[0][BPH_LOD].total = ~0ULL;
    bph_leave(&w, &t, 6, 1, 0, 1);
    HOST_CHECK(w.stats[0][BPH_LOD].missed == 1);
    bph_clear(&w);
    bph_enter(&w, &t, 58, 0, 0);
    bph_clear(&w);
    bph_leave(&w, &t, 2, 1, 0, 2);
    HOST_CHECK(!w.stats[0][BPH_LOD].calls && !w.active);
    unsigned n = ~0u - 1;
    bph_add(&n, 2);
    HOST_CHECK(n == ~0u);
#ifdef PSU_PERF_TRACE
    static BPerfWindow perf;
    bperf_reset(&perf);
    bpt_arm(&perf.trace, 1);
    bph_enter(&perf.trace.hooks, &t, 58, 0, 0);
    bph_leave(&perf.trace.hooks, &t, 1, 1, 0, 4);
    HOST_CHECK(perf.trace.hooks.stats[0][BPH_LOD].calls == 1);
    bperf_reset(&perf);
    HOST_CHECK(perf.trace.armed && !perf.trace.hooks.stats[0][BPH_LOD].calls);
#endif
    printf("%u hook attribution cases PASS\n", cases + 6);
    return 0;
}
