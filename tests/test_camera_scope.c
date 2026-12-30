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
#include <string.h>
typedef uint32_t u32;
#include "camera_predict.h"
#include "camera_scope.h"
static void camera(float* v, float* i, float* d, float x)
{
    for (u32 k = 0; k < 16; k++)
        v[k] = 0;
    v[0] = v[5] = v[10] = v[15] = 1;
    v[12] = -x;
    double p[3] = {x, 0, 0};
    bca_derived(v, p, i, d);
}
int main(void)
{
    BCameraScope s = {0};
    float prev[16], v[16], inv[16], dir[6], proj[16] = {0}, g[16], gp[16], tmp[16], td[6], old[38];
    u32 tested = 0;
    proj[0] = proj[5] = proj[10] = proj[15] = 1;
    memcpy(gp, proj, sizeof proj);
    for (u32 n = 1; n < 60; n++)
    {
        camera(prev, tmp, td, 0);
        camera(v, inv, dir, 1);
        memcpy(g, v, sizeof v);
        memcpy(old, v, 64);
        memcpy(old + 16, inv, 64);
        memcpy(old + 32, dir, 24);
        HOST_CHECK(bcs_prepare(&s, prev, v, inv, dir, proj, g, gp, (double)n / 60));
        bcs_install(&s, v, inv, dir);
        HOST_CHECK(bcs_owned(&s, v, inv, dir));
        HOST_CHECK(v[12] == -(float)(1 + (double)n / 60));
        HOST_CHECK(inv[12] == -v[12]);
        HOST_CHECK(!bcs_prepare(&s, prev, v, inv, dir, proj, g, gp, .5));
        HOST_CHECK(bcs_restore(&s, v, inv, dir) && !s.active);
        HOST_CHECK(!memcmp(v, old, 64) && !memcmp(inv, old + 16, 64) && !memcmp(dir, old + 32, 24));
        ++tested;
    }
    for (u32 word = 0; word < 38; word++)
    {
        camera(v, inv, dir, 1);
        memcpy(g, v, sizeof v);
        HOST_CHECK(bcs_prepare(&s, prev, v, inv, dir, proj, g, gp, .5));
        bcs_install(&s, v, inv, dir);
        float* ptr = word < 16 ? v + word : word < 32 ? inv + (word - 16) : dir + (word - 32);
        *ptr = 42;
        HOST_CHECK(!bcs_owned(&s, v, inv, dir) && !bcs_restore(&s, v, inv, dir) && !s.active && *ptr == 42);
        if (word >= 16)
            HOST_CHECK(!memcmp(v, old, 64));
        if (word < 16 || word >= 32)
            HOST_CHECK(!memcmp(inv, old + 16, 64));
        if (word < 32)
            HOST_CHECK(!memcmp(dir, old + 32, 24));
        ++tested;
    }
    camera(v, inv, dir, 1);
    memcpy(g, v, sizeof v);
    HOST_CHECK(!bcs_prepare(&s, prev, v, inv, dir, proj, g, gp, 0));
    HOST_CHECK(!bcs_prepare(&s, prev, v, inv, dir, proj, g, gp, 1));
    g[0] = 2;
    HOST_CHECK(!bcs_prepare(&s, prev, v, inv, dir, proj, g, gp, .5));
    g[0] = 1;
    gp[0] = 2;
    HOST_CHECK(!bcs_prepare(&s, prev, v, inv, dir, proj, g, gp, .5));
    gp[0] = 1;
    inv[12] = 4;
    HOST_CHECK(!bcs_prepare(&s, prev, v, inv, dir, proj, g, gp, .5));
    printf("%u camera scope phase/mutation cases, baseline and ownership guards PASS\n", tested);
}
