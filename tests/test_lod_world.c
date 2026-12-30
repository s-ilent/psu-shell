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
#include <string.h>
#include <math.h>
#include <stdio.h>
typedef uint32_t u32;
typedef uint8_t u8;
#include "../modules/highfps/lod_replay.h"
#include "../modules/highfps/lod_world.h"
#include "../modules/highfps/schedule.h"
static LWHistory hist[LW_HIST];
static LWBinding binding;
int main(void)
{
    LWKey key = {1, 2, 3, 4};
    u32 h, rate, slot;
    float p[3] = {1, 2, 3}, world[16] = {0}, out[16];
    u8 rec[B_LOD_STRIDE] = {0};
    world[0] = 2;
    world[5] = 3;
    world[10] = .5;
    world[15] = 1;
    h = lw_observe(hist, &key, 1, p);
    HOST_CHECK(h < LW_HIST && !hist[h].valid);
    p[0] = 3;
    p[1] = 1;
    h = lw_observe(hist, &key, 2, p);
    HOST_CHECK(hist[h].valid);
    memcpy(rec + 0x30, p, 12);
    memcpy(world + 12, p, 12);
    HOST_CHECK(lw_bind(&binding, 2, 5, 6, h, rec));
    for (rate = 120; rate <= 240; rate += 60)
        for (slot = 1; slot <= b_rate_slots(rate); slot++)
        {
            double phase = b_rate_fraction(rate, slot);
            HOST_CHECK(lw_predict(hist, &binding, 2, 5, 6, 4, rec, world, phase, out));
            HOST_CHECK(fabs(out[12] - (3 + 2 * phase)) < 1e-6 && fabs(out[13] - (1 - phase)) < 1e-6 && out[14] == 3);
            HOST_CHECK(!memcmp(world, out, 12 * sizeof(float)) && world[12] == 3 && world[13] == 1);
        }
    rec[0x22] = 3;
    rec[0x42] = 1;
    HOST_CHECK(lw_predict(hist, &binding, 2, 5, 6, 4, rec, world, .5, out));
    rec[0x24] = 1;
    HOST_CHECK(!lw_predict(hist, &binding, 2, 5, 6, 4, rec, world, .5, out));
    rec[0x24] = 0;
    HOST_CHECK(!lw_predict(hist, &binding, 3, 5, 6, 4, rec, world, .5, out));
    HOST_CHECK(!lw_predict(hist, &binding, 2, 7, 6, 4, rec, world, .5, out));
    HOST_CHECK(!lw_predict(hist, &binding, 2, 5, 6, 7, rec, world, .5, out));
    world[12] = 4;
    HOST_CHECK(!lw_predict(hist, &binding, 2, 5, 6, 4, rec, world, .5, out));
    world[12] = 3;
    HOST_CHECK(lw_observe(hist, &key, 2, p) == LW_HIST && !lw_predict(hist, &binding, 2, 5, 6, 4, rec, world, .5, out));
    h = lw_observe(hist, &key, 3, p);
    HOST_CHECK(!hist[h].valid);
    h = lw_observe(hist, &key, 5, p);
    HOST_CHECK(!hist[h].valid);
    key.model = 10;
    h = lw_observe(hist, &key, 6, p);
    HOST_CHECK(!hist[h].valid);
    p[0] = 9;
    h = lw_observe(hist, &key, 7, p);
    memcpy(rec + 0x30, p, 12);
    memcpy(world + 12, p, 12);
    HOST_CHECK(lw_bind(&binding, 7, 5, 6, h, rec));
    HOST_CHECK(!lw_predict(hist, &binding, 7, 5, 6, 4, rec, world, .5, out));
    HOST_CHECK(!lw_bind(&binding, 7, 5, 6, h, rec) && binding.hist == LW_HIST);
    p[0] = NAN;
    HOST_CHECK(lw_observe(hist, &key, 8, p) == LW_HIST);
    lw_clear(hist);
    puts("LOD actor-owned world prediction: all rates, scale preservation, identity, discontinuity and reuse guards "
         "PASS");
    return 0;
}
