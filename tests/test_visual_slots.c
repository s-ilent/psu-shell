#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <stdint.h>
#include <stdio.h>
typedef uint32_t u32;
#include "../modules/highfps/schedule.h"
int main(void)
{
    const u32 rates[] = {60, 90, 120, 144, 165, 180, 240};
    unsigned frames = 0, extras = 0, ordinary = 0, only = 0;
    for (u32 r = 0; r < 7; r++)
        for (u32 f = 1; f <= 600; f++)
        {
            u32 rate = rates[r], start = (f - 1u) * rate, first = ((start + 59u) / 60u) * 60u - start;
            u32 count = (rate - 1u - first) / 60u, os = b_visual_ordinary_slot(rate, f), n = b_visual_slots(rate, f);
            HOST_CHECK(n <= 3 && count == b_cadence_slots(rate, f));
            HOST_CHECK(os == (first ? count + 1u : 0u) && n == count + (first != 0));
            for (u32 slot = 1; slot <= count; slot++)
            {
                HOST_CHECK(b_visual_fraction(rate, f, slot) == (double)(first + 60u * slot) / rate);
                ++extras;
            }
            if (os)
            {
                HOST_CHECK(b_visual_fraction(rate, f, os) == (double)first / rate);
                ++ordinary;
                if (!count)
                    ++only;
            }
            for (u32 slot = 1; slot <= n; slot++)
            {
                double phase = b_visual_fraction(rate, f, slot);
                HOST_CHECK(phase > 0 && phase < 1);
                for (u32 j = 1; j < slot; j++)
                    HOST_CHECK(phase != b_visual_fraction(rate, f, j));
            }
            HOST_CHECK(!b_visual_fraction(rate, f, 0) && !b_visual_fraction(rate, f, n + 1));
            ++frames;
        }
    HOST_CHECK(!b_visual_slots(0, 1) && !b_visual_slots(144, 0) && !b_visual_slots(121, 1));
    HOST_CHECK(!b_visual_fraction(0, 1, 1) && !b_visual_fraction(144, 0, 1));
    printf("%u frame grids, %u extra and %u ordinary samples (%u ordinary-only frames) PASS\n", frames, extras,
           ordinary, only);
}
