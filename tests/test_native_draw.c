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
#include <string.h>
#include <stddef.h>
typedef uint32_t u32;
#include "../modules/highfps/native_motion.h"
#include "../modules/highfps/native_draw.h"
static BNClock clocks[BN_CLOCK_CAP];
static BNDraw draws[BN_DRAW_CAP];
static u32 poses[BN_PHASE_CAP][BN_WORDS], base[BN_WORDS];
_Static_assert(offsetof(BNDraw, base) % 16 == 0 && offsetof(BNDraw, pose) % 16 == 0 && sizeof(BNDraw) % 16 == 0,
               "palette alignment");
int main(void)
{
    u32 n = 0, i;
    BNDrawKey k = {2, 3, 4, 5, 6, 7, 1}, other = k;
    HOST_CHECK(!bn_clock_step(clocks, 1, 2, 3, 1, 1.f));
    HOST_CHECK(bn_clock_step(clocks, 1, 2, 3, 2, 1.5f) == 1);
    HOST_CHECK(!bn_clock_step(clocks, 1, 2, 3, 2, 1.5f));
    HOST_CHECK(bn_clock_step(clocks, 1, 2, 3, 2, 2.f) == -1);
    HOST_CHECK(!bn_clock_step(clocks, 1, 2, 3, 3, 2.f));
    HOST_CHECK(!bn_clock_step(clocks, 1, 2, 4, 4, 2.5f));
    HOST_CHECK(bn_clock_step(clocks, 1, 2, 4, 5, 3.f) == 1);
    bn_clock_clear(clocks);
    HOST_CHECK(!bn_clock_step(clocks, 1, 2, 4, 6, 3.5f));
    for (i = 0; i < 3; i++)
        poses[i][12] = i + 1;
    HOST_CHECK(bn_draw_publish(draws, &n, 1, 2, 3, 1, 3, base, poses) && n == 1);
    HOST_CHECK(!bn_draw_replay(draws, n, &k, base, 1));
    HOST_CHECK(bn_draw_observe(draws, n, &k, base));
    for (i = 1; i <= 3; i++)
        HOST_CHECK(bn_draw_replay(draws, n, &k, base, i)[12] == i);
    HOST_CHECK(!bn_draw_replay(draws, n, &k, base, 0) && !bn_draw_replay(draws, n, &k, base, 4));
    other.aux++;
    HOST_CHECK(!bn_draw_replay(draws, n, &other, base, 1));
    HOST_CHECK(!bn_draw_replay(draws, n, &k, base, 1));
    n = 0;
    HOST_CHECK(bn_draw_publish(draws, &n, 1, 2, 3, 1, 3, base, poses));
    HOST_CHECK(bn_draw_observe(draws, n, &k, base));
    base[0] = 1;
    HOST_CHECK(!bn_draw_replay(draws, n, &k, base, 1));
    base[0] = 0;
    HOST_CHECK(!bn_draw_replay(draws, n, &k, base, 1));
    HOST_CHECK(!bn_draw_observe(draws, n, &other, base) && !bn_draw_replay(draws, n, &k, base, 1));
    n = 0;
    HOST_CHECK(bn_draw_publish(draws, &n, 1, 2, 3, 1, 3, base, poses));
    HOST_CHECK(!bn_draw_publish(draws, &n, 1, 2, 3, 1, 3, base, poses));
    HOST_CHECK(!bn_draw_observe(draws, n, &k, base));
    n = 0;
    HOST_CHECK(bn_draw_publish(draws, &n, 1, 2, 3, 1, 3, base, poses));
    bn_invalidate_owner(draws, n, 1);
    HOST_CHECK(!bn_draw_observe(draws, n, &k, base));
    n = 0;
    HOST_CHECK(bn_draw_publish(draws, &n, 1, 2, 3, 1, 3, base, poses));
    bn_invalidate_source(draws, n, 3);
    HOST_CHECK(!bn_draw_observe(draws, n, &k, base));
    for (i = 0, n = 0; i < BN_DRAW_CAP; i++)
        HOST_CHECK(bn_draw_publish(draws, &n, 1, 2, 3 + i, 1, 3, base, poses));
    HOST_CHECK(!bn_draw_publish(draws, &n, 1, 2, 99, 1, 3, base, poses));
    puts("native clock continuity and same-frame draw identity guards PASS");
    return 0;
}
