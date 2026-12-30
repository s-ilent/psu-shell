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
    const unsigned rates[] = {90, 144, 165}, freqs[] = {1000000, 10000000, UINT_MAX};
    unsigned cases = 0, improved = 0;
    for (unsigned f = 0; f < 3; f++)
        for (unsigned r = 0; r < 3; r++)
            for (unsigned frame = 1; frame <= 60; frame++)
            {
                unsigned freq = freqs[f], rate = rates[r], tick = freq / 60;
                for (unsigned slot = 1; slot <= b_cadence_slots(rate, frame); slot++)
                {
                    unsigned offset = b_cadence_offset(freq, rate, frame, slot);
                    for (unsigned fraction = 0; fraction <= 8; fraction++)
                        for (unsigned ms = 1; ms <= 8; ms++)
                        {
                            unsigned start = (offset / 8) * fraction, work = (freq / 1000) * ms;
                            unsigned wait = offset - start, oversleep = freq / 2000;
                            unsigned long long base = 0xffffffff000ULL, first = base + start, target = base + offset,
                                               end = target + oversleep;
                            BReplayBudget b = {freq, 0}, old = {freq, 0};
                            unsigned credit = b_budget_wait_credit(first, target, end, 1);
                            HOST_CHECK(credit == wait);
                            unsigned long long wall = (unsigned long long)work + wait + oversleep;
                            b_budget_observe_work(&b, wall, credit);
                            b_budget_observe_work(&old, wall, 0);
                            unsigned long long actual = (unsigned long long)work + oversleep;
                            HOST_CHECK(b.estimate == (actual > tick ? tick : actual));
                            HOST_CHECK(old.estimate >= b.estimate);
                            if (b_budget_allow(&b, offset, start) && !b_budget_allow(&old, offset, start))
                                improved++;
                            HOST_CHECK(!b_budget_wait_credit(first, target, end, 0));
                            HOST_CHECK(!b_budget_wait_credit(first, target, target - 1, 1));
                            cases++;
                        }
                }
            }
    HOST_CHECK(improved > 0);
    BReplayBudget b = {1000000, 0};
    b_budget_observe_work(&b, 1000, 1001);
    HOST_CHECK(b.estimate == 1000);
    b.estimate = 0;
    b_budget_observe_work(&b, 0x100000000ULL, 4000);
    HOST_CHECK(b.estimate == 16666);
    b.estimate = 0;
    b_budget_observe_work(&b, 8000, 3000);
    HOST_CHECK(b.estimate == 5000);
    HOST_CHECK(!b_budget_wait_credit(0, 0x100000000ULL, 0x100000001ULL, 1));
    HOST_CHECK(!b_budget_wait_credit(100, 99, 100, 1));
    printf("%u fractional-grid wait cases PASS; %u synthetic admissions recover from double counting\n", cases,
           improved);
    return 0;
}
