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
#include "../modules/highfps/csd_submit.h"
static BCSHScene s;
static BCSHNode n[2];
static unsigned native[2][40], compact[12], out[20];
static void init(unsigned stride)
{
    unsigned i, j, k, step = stride / 4;
    memset(&s, 0, sizeof s);
    memset(n, 0, sizeof n);
    s.count = 2;
    for (i = 0; i < 2; i++)
    {
        BCSGeometry* g = &s.node[i].geom;
        n[i].cast = s.node[i].cast = i + 1;
        n[i].geom.count = g->count = 2;
        n[i].geom.stride = g->stride = stride;
        n[i].geom.draw = native[i];
        n[i].geom.native.tint = g->derived.tint = 0xffffffff;
        for (j = 0; j < 4; j++)
            n[i].words[8 + j] = 0x10203040 + j;
        for (j = 0; j < 8; j++)
            for (k = 0; k < step; k++)
                native[i][j * step + k] = g->words[j * step + k] = k == 2 ? n[i].words[8 + j % 4] : j * 13 + k;
        if (i)
            for (j = 0; j < 8; j++)
                g->words[j * step + 2] ^= 0x10000;
    }
}
int main(void)
{
    unsigned pass = 0, reject = 0, st, i, j, k, old[20];
    for (st = 12; st <= 20; st += 8)
        for (i = 0; i < 2; i++)
        {
            init(st);
            HOST_CHECK(bcsv_colours_only(&s, n, 2));
            HOST_CHECK(!bcsv_quad(n, &s.node[0].geom, i, st, native[0] + i * st, out));
            HOST_CHECK(bcsv_quad(n + 1, &s.node[1].geom, i, st, native[1] + i * st, out));
            HOST_CHECK(!memcmp(out, s.node[1].geom.words + i * st, st * 4));
            pass++;
            if (st == 20)
            {
                for (j = 0; j < 4; j++)
                    for (k = 0; k < 3; k++)
                        compact[j * 3 + k] = native[1][i * st + j * 5 + k];
                HOST_CHECK(bcsv_quad(n + 1, &s.node[1].geom, i, 12, compact, out));
                for (j = 0; j < 4; j++)
                    for (k = 0; k < 3; k++)
                        HOST_CHECK(out[j * 3 + k] == s.node[1].geom.words[i * st + j * 5 + k]);
                pass++;
            }
            for (j = 0; j < st; j++)
            {
                native[1][i * st + j] ^= 1;
                memset(out, 0xa5, sizeof out);
                memcpy(old, out, sizeof out);
                HOST_CHECK(!bcsv_quad(n + 1, &s.node[1].geom, i, st, native[1] + i * st, out));
                HOST_CHECK(!memcmp(old, out, sizeof out));
                native[1][i * st + j] ^= 1;
                reject++;
            }
            for (j = 0; j < st; j++)
                if (j % (st / 4) != 2)
                {
                    s.node[1].geom.words[i * st + j] ^= 1;
                    HOST_CHECK(!bcsv_colours_only(&s, n, 2));
                    s.node[1].geom.words[i * st + j] ^= 1;
                    reject++;
                }
        }
    init(20);
    s.node[1].geom.derived.m[2] = 1;
    HOST_CHECK(!bcsv_colours_only(&s, n, 2));
    s.node[1].geom.derived.m[2] = 0;
    s.node[1].geom.derived.tint = 0;
    HOST_CHECK(!bcsv_colours_only(&s, n, 2));
    s.node[1].geom.derived.tint = 0xffffffff;
    HOST_CHECK(!bcsv_quad(n + 1, &s.node[1].geom, 2, 20, native[1], out));
    HOST_CHECK(!bcsv_quad(n + 1, &s.node[1].geom, 0, 16, native[1], out));
    reject += 4;
    printf("%u CSD colour draw routes, %u stale/unsupported rejections PASS\n", pass, reject);
    return 0;
}
