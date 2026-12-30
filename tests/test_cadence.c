#include <stdint.h>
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
typedef uint32_t u32;
#include "../modules/highfps/schedule.h"
int main(void)
{
    const u32 rates[] = {60, 90, 120, 144, 165, 180, 240}, freqs[] = {10000000, 3579545, UINT32_MAX};
    unsigned long long checked = 0;
    for (u32 r = 0; r < 7; r++)
    {
        u32 rate = rates[r];
        uint64_t count = 0;
        for (u32 frame = 1; frame <= 6000; frame++)
        {
            u32 n = b_cadence_slots(rate, frame);
            HOST_CHECK(n <= 3);
            for (u32 slot = 0; slot <= n; slot++)
            {
                u32 num = b_cadence_num(rate, frame, slot);
                HOST_CHECK(num < rate);
                HOST_CHECK((uint64_t)(frame - 1) * rate + num == count * 60u);
                for (u32 j = 0; j < 3; j++)
                {
                    u32 f = freqs[j], off = b_cadence_offset(f, rate, frame, slot),
                        late = b_cadence_late(f, rate, frame, slot);
                    HOST_CHECK(off == (uint64_t)f * num / (rate * 60u));
                    HOST_CHECK(off + late < f / 60u);
                    ++checked;
                }
                count++;
            }
        }
        HOST_CHECK(count == (uint64_t)rate * 100u);
        if (rate % 60 == 0)
            HOST_CHECK(b_cadence_slots(rate, 1) == b_rate_slots(rate));
    }
    HOST_CHECK(!b_cadence_valid(143) && !b_cadence_slots(143, 1) && !b_cadence_offset(10000000, 144, 0, 1));
    printf("Rational cadence: %llu exact deadline/phase checks across 700 simulated seconds PASS\n", checked);
    return 0;
}
