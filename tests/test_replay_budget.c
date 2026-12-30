#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <limits.h>
#include <stdio.h>
#include "../modules/highfps/replay_budget.h"
typedef unsigned u32;
#include "../modules/highfps/schedule.h"
int main(void)
{
    const unsigned rates[] = {90, 120, 144, 165, 180, 240}, freqs[] = {1000000, 10000000, UINT_MAX};
    unsigned checks = 0;
    BReplayBudget b = {0};
    for (unsigned f = 0; f < 3; f++)
        for (unsigned r = 0; r < 6; r++)
            for (unsigned frame = 1; frame <= 60; frame++)
            {
                unsigned freq = freqs[f], tick = freq / 60, reserve = freq / 1000, rate = rates[r];
                for (unsigned slot = 1; slot <= b_cadence_slots(rate, frame); slot++)
                {
                    unsigned offset = b_cadence_offset(freq, rate, frame, slot);
                    for (unsigned ms = 1; ms <= 20; ms++)
                    {
                        b_budget_reset(&b);
                        b_budget_begin(&b, freq, (freq / 1000) * ms);
                        for (unsigned j = 0; j <= 4; j++)
                        {
                            unsigned elapsed = offset + (freq / 1000) * j, start = elapsed > offset ? elapsed : offset;
                            unsigned long long finish =
                                (unsigned long long)start + b.estimate + b.estimate / 4 + reserve;
                            HOST_CHECK(b_budget_allow(&b, offset, elapsed) == (finish <= tick));
                            checks++;
                        }
                    }
                }
            }
    b_budget_reset(&b);
    b_budget_begin(&b, 1000000, 1000);
    HOST_CHECK(b.estimate == 2000);
    HOST_CHECK(b_budget_allow(&b, 12500, 12500));
    b_budget_observe(&b, 5000);
    HOST_CHECK(!b_budget_allow(&b, 12500, 12500));
    HOST_CHECK(b_budget_allow(&b, 4166, 4166));
    b_budget_observe(&b, UINT_MAX);
    HOST_CHECK(b.estimate == 16666 && !b_budget_allow(&b, 8333, 8333));
    unsigned prev = b.estimate;
    for (unsigned i = 0; i < 1024; i++)
    {
        b_budget_begin(&b, 1000000, 1000);
        HOST_CHECK(b.estimate <= prev && b.estimate >= 2000);
        prev = b.estimate;
        checks++;
    }
    HOST_CHECK(b.estimate == 2000 && b_budget_allow(&b, 12500, 12500));
    b_budget_begin(&b, 10000000, 10000);
    HOST_CHECK(b.estimate == 20000);
    b_budget_begin(&b, 0, 0);
    HOST_CHECK(!b_budget_allow(&b, 0, 0));
    printf("%u replay budget cases PASS\n", checks);
    return 0;
}
