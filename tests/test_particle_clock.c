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
#include "../modules/highfps/particle_clock.h"
#include "../modules/highfps/particle_audit.h"
#include "../modules/highfps/particle_move.h"
static BPCEntry h[BPC_CAP];
static BPMEntry m[BPM_CAP];
int main(void)
{
    BPCKey k = {1, 0x2000, 3, 4, 5, 6}, other = k;
    BPMKey mk = {{1, 0x2000, 0, 3, 7, 0, 6}, 4, 8, 2, 5, 0, 4};
    u32 a[8], b[8], out[8];
    for (u32 i = 0; i < 8; i++)
    {
        a[i] = bpm_bits((float)i);
        b[i] = i % 4 == 3 ? a[i] : bpm_bits((float)i + 1);
    }
    HOST_CHECK(bpc_begin(h, &k, 1, 0, 8));
    HOST_CHECK(!bpc_step(h, &k, 1, 8));
    HOST_CHECK(bpc_finish(h, &k, 1, 8, 0));
    mk.step = bpc_step(h, &k, 1, 8);
    HOST_CHECK(mk.step == 8 && !bpm_observe(m, &mk, 1, 8, a));
    HOST_CHECK(bpc_begin(h, &k, 2, 8, 8) && bpc_finish(h, &k, 2, 16, 0));
    mk.step = bpc_step(h, &k, 2, 16);
    HOST_CHECK(mk.step == 8 && bpm_observe(m, &mk, 2, 16, b) && bpm_predict(m, &mk, 2, 16, b, .5, out));
    HOST_CHECK(bpm_float(out[0]) == 1.5f);
    HOST_CHECK(!bpc_step(h, &k, 2, 17) && !bpc_step(h, &k, 3, 16));
    other.renderer++;
    HOST_CHECK(!bpc_step(h, &other, 2, 16));
    HOST_CHECK(!bpc_begin(h, &k, 2, 16, 8) && !bpc_step(h, &k, 2, 16));
    HOST_CHECK(!bpc_finish(h, &k, 2, 24, 0));
    HOST_CHECK(bpc_begin(h, &k, 3, 16, 8) && !bpc_finish(h, &k, 3, 20, 0) && !bpc_step(h, &k, 3, 20));
    HOST_CHECK(bpc_begin(h, &k, 4, 24, 8) && !bpc_finish(h, &k, 4, 32, 8) && !bpc_step(h, &k, 4, 32));
    HOST_CHECK(bpc_begin(h, &k, 5, 32, 8) && !bpc_finish(h, &other, 5, 40, 0));
    HOST_CHECK(!bpc_step(h, &k, 5, 40));
    HOST_CHECK(!bpc_begin(h, &k, 6, 40, 0) && !bpc_finish(h, &k, 6, 40, 0));
    HOST_CHECK(!bpc_begin(h, &k, 7, 0x7ffffffe, 8));
    HOST_CHECK(bpc_begin(h, &k, 8, 40, 8));
    for (other = k, other.effect += 16; bpc_find(h, other.effect) != bpc_find(h, k.effect); other.effect += 16)
    {
    }
    HOST_CHECK(!bpc_begin(h, &other, 8, 40, 8) && !bpc_finish(h, &k, 8, 48, 0));
    HOST_CHECK(bpc_begin(h, &k, 9, 40, 8) && bpc_finish(h, &k, 9, 48, 0));
    bpc_clear(h);
    HOST_CHECK(!bpc_step(h, &k, 9, 48));
    puts("particle native-update receipts: consumed increment, same-tick draw, duplicate/clamp/identity/collision "
         "guards PASS");
    return 0;
}
