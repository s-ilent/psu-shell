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
#include "../modules/highfps/csd_hierarchy.h"
static BCSHNode n[3];
static BCSHScene stage;
static BCSGeometry scratch;
static BCSReceipts s;
static unsigned base[3][20], draw[3][20];
static const BCSDerived root = {{1, 0, 0, 0, 1, 0}, 0xffffffff};
static void init(void)
{
    BCSKey keys[2] = {{0, 0, 1, 0, 0, 0}, {20, 0, 1, 0, 0, 0}};
    unsigned i, j, k, step;
    float xy[2];
    memset(n, 0, sizeof n);
    bcsr_begin(&s, 1, 2, 3, 4);
    HOST_CHECK(bcsr_open(&s, 5, 6, 7, 10));
    keys[0].value = bcsd_bits(0);
    keys[1].value = bcsd_bits(1);
    HOST_CHECK(bcsr_track(&s, 100, 1, keys, 2, 10, bcsd_bits(.5f)));
    for (i = 0; i < 3; i++)
    {
        BCSHNode* p = n + i;
        p->cast = 100 + i;
        p->parent = i ? 99 + i : 0;
        p->matrix_parent = i ? 99 + i : 999;
        p->parent_native = i ? n[i - 1].geom.native : root;
        p->motion_mask = i ? 0 : 2;
        p->geom.cast = p->cast;
        p->geom.flags = 15;
        p->geom.count = i ? 1 : 0;
        p->geom.stride = i == 2 ? 20 : 12;
        p->geom.canvas = (BCSCanvas){640, 480, 4.f / 3, 4.f / 3, 0, 0};
        p->words[1] = bcsd_bits(i ? .125f : .5f);
        p->words[4] = p->words[5] = bcsd_bits(1);
        p->words[7] = 0xffffffff;
        for (j = 8; j <= 11; j++)
            p->words[j] = 0xff80ff80;
        HOST_CHECK(bcsd_derive(&p->geom.canvas, 15, &p->parent_native, p->words, &p->geom.native));
        p->geom.base = base[i];
        p->geom.draw = draw[i];
        step = p->geom.stride / 4;
        for (j = 0; j < 4; j++)
        {
            k = j * step;
            base[i][k] = bcsd_bits((float)(j & 1) * 10);
            base[i][k + 1] = bcsd_bits((float)(j >> 1) * 10);
            base[i][k + 2] = p->words[8 + j];
            HOST_CHECK(bcsd_position(&p->geom.canvas, &p->geom.native, bcsd_value(base[i][k]), bcsd_value(base[i][k + 1]),
                                 xy));
            draw[i][k] = bcsd_bits(xy[0]);
            draw[i][k + 1] = bcsd_bits(xy[1]);
            draw[i][k + 2] = bcsd_mul_color(base[i][k + 2], p->geom.native.tint);
            if (step == 5)
            {
                draw[i][k + 3] = 0x12345678;
                draw[i][k + 4] = 0x87654321;
            }
        }
    }
    bcsr_close(&s, 5);
    HOST_CHECK(bcsr_seal(&s, 5, 6, 7, 10, 11, 0, 20, 1, 60, 1.f / 60, 0));
    HOST_CHECK(bcsr_draw(&s, 5, 6, 7, 1, 2, 3, 4, 0, 10, 11, 0));
}
static int build(double p)
{
    return bcsh_build(&s, s.scene, n, 3, p, &scratch, &stage);
}
int main(void)
{
    unsigned ok = 0, bad = 0, compact[12];
    const unsigned* v;
    init();
    for (unsigned i = 1; i < 240; i++)
    {
        double phase = i / 240.;
        float x = (float)((float)(10 + phase) / 20.0);
        HOST_CHECK(build(phase) && stage.count == 3 && stage.changed == 3);
        HOST_CHECK(stage.node[0].geom.derived.m[2] == x * 640);
        HOST_CHECK(stage.node[1].geom.derived.m[2] == (float)((double)x * 640 + 80));
        HOST_CHECK(stage.node[2].geom.derived.m[2] == (float)((double)stage.node[1].geom.derived.m[2] + 80));
        v = bcsh_quad(&stage, 5, 6, 7, 1, 2, 102, 0, 20, 0);
        HOST_CHECK(v && v[3] == 0x12345678 && v[4] == 0x87654321);
        HOST_CHECK(bcsh_quad(&stage, 5, 6, 7, 1, 2, 102, 0, 12, compact) == compact);
        for (unsigned j = 0; j < 4; j++)
            for (unsigned k = 0; k < 3; k++)
                HOST_CHECK(compact[j * 3 + k] == v[j * 5 + k]);
        HOST_CHECK(bcsh_quad(&stage, 5, 6, 7, 1, 2, 101, 0, 12, 0));
        HOST_CHECK(!bcsh_quad(&stage, 5, 6, 7, 2, 2, 101, 0, 12, 0));
        HOST_CHECK(!bcsh_quad(&stage, 5, 6, 7, 1, 2, 102, 1, 20, 0));
        ok++;
    }
#define REJECT(expr)                                                                                                   \
    do                                                                                                                 \
    {                                                                                                                  \
        init();                                                                                                        \
        expr;                                                                                                          \
        HOST_CHECK(!build(.5) && !stage.count && !bcsh_quad(&stage, 5, 6, 7, 1, 2, 101, 0, 12, 0));                        \
        bad++;                                                                                                         \
    } while (0)
    REJECT(n[1].parent = 102);
    REJECT(n[1].matrix_parent = 999);
    REJECT(n[1].parent_native.m[2] += 1);
    REJECT(n[2].cast = 101);
    REJECT(n[0].matrix_parent = 100);
    REJECT(n[0].matrix_parent = 101);
    REJECT(n[0].parent_native.tint = 0);
    REJECT(n[0].motion_mask = 0);
    REJECT(n[0].motion_mask |= 4);
    REJECT(n[0].override_mask = 2);
    REJECT(n[0].words[1] ^= 1);
    REJECT(s.track[0].valid = 0);
    REJECT(s.track[0].channel = 15);
    REJECT(s.track[0].cast = 999);
    REJECT(s.track[1] = s.track[0]; s.tracks = 2);
    REJECT(n[2].geom.native.m[2] += 1);
    REJECT(draw[2][0] ^= 1);
    REJECT(n[2].geom.flags = 3);
    REJECT(s.frame++);
    REJECT(s.generation++);
    REJECT(s.root++);
    REJECT(s.tick++);
    REJECT(s.scene[0].state = 4);
    init();
    n[2].override_mask = n[2].motion_mask = 4;
    HOST_CHECK(build(.5));
    ok++;
    printf("%u CSD hierarchy and draw routes, %u atomic rejects PASS\n", ok, bad);
}
