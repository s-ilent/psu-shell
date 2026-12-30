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
#include <math.h>
#include "../modules/highfps/csd_glyph.h"
int main(void)
{
    BCSAnchor a = {0};
    BCSGlyphLink l = {0};
    BCSGlyphDelta d = {0};
    unsigned p[12] = {0}, r[15] = {0}, src[20], out[20], old[20], pass = 0, bad = 0;
    float v[2] = {.5f, -.25f};
    a.valid = 1;
    a.frame = 1;
    a.inner = 2;
    a.cast = 3;
    a.site = 0x557145;
    a.mode = BCSA_DIRECT;
    a.position[0] = 320;
    a.position[1] = 240;
    p[0] = 0x557209;
    p[6] = bcsd_bits(80);
    p[8] = bcsd_bits(320);
    p[9] = p[11] = bcsd_bits(240);
    p[10] = bcsd_bits(280);
    r[0] = bcsd_bits(281);
    r[1] = bcsd_bits(240);
    for (unsigned i = 0; i < 128; i++)
    {
        HOST_CHECK(bcsg_link(&l, &a, i, 1, 100 + i, 200, 200, p, r[0], r[1]));
        HOST_CHECK(bcsg_record_match(&l, &a, 1, 100 + i, r));
        pass++;
    }
#define REJECT(expr)                                                                                                   \
    do                                                                                                                 \
    {                                                                                                                  \
        HOST_CHECK(!(expr));                                                                                               \
        bad++;                                                                                                         \
    } while (0)
    REJECT(bcsg_link(&l, &a, 0, 1, 100, 200, 201, p, r[0], r[1]));
    HOST_CHECK(!l.valid);
    REJECT(bcsg_link(&l, &a, 128, 1, 100, 200, 200, p, r[0], r[1]));
    REJECT(bcsg_link(&l, &a, 0, 2, 100, 200, 200, p, r[0], r[1]));
    for (unsigned i = 0; i < 5; i++)
    {
        unsigned j = (unsigned[]){0, 6, 8, 9, 10}[i], save = p[j];
        p[j] = 0;
        REJECT(bcsg_link(&l, &a, 0, 1, 100, 200, 200, p, r[0], r[1]));
        p[j] = save;
    }
    HOST_CHECK(bcsg_link(&l, &a, 0, 1, 100, 200, 200, p, r[0], r[1]));
    REJECT(bcsg_record_match(&l, &a, 2, 100, r));
    REJECT(bcsg_record_match(&l, &a, 1, 101, r));
    r[1] ^= 1;
    REJECT(bcsg_record_match(&l, &a, 1, 100, r));
    r[1] ^= 1;
    a.cast++;
    REJECT(bcsg_record_match(&l, &a, 1, 100, r));
    a.cast--;
    for (unsigned slot = 1; slot <= 3; slot++)
    {
        memset(&d, 0, sizeof d);
        HOST_CHECK(bcsg_delta_record(&d, 1, slot, v));
        HOST_CHECK(bcsg_delta_record(&d, 1, slot, v));
        for (unsigned stride = 3; stride <= 5; stride += 2)
        {
            for (unsigned i = 0; i < 4; i++)
                for (unsigned j = 0; j < stride; j++)
                    src[i * stride + j] = j < 2 ? bcsd_bits((float)(i * 10 + j)) : 0xfedcba98u + i + j;
            HOST_CHECK(bcsg_quad(&d, 1, slot, src, stride, out));
            for (unsigned i = 0; i < 4; i++)
                for (unsigned j = 0; j < stride; j++)
                    HOST_CHECK(out[i * stride + j] ==
                           (j < 2 ? bcsd_bits((float)(i * 10 + j) + v[j]) : src[i * stride + j]));
            pass++;
            memset(out, 0xa5, sizeof out);
            memcpy(old, out, sizeof out);
            REJECT(bcsg_quad(&d, 1, slot + 1, src, stride, out));
            HOST_CHECK(!memcmp(old, out, sizeof out));
            src[2 * stride] = bcsd_bits(NAN);
            REJECT(bcsg_quad(&d, 1, slot, src, stride, out));
            HOST_CHECK(!memcmp(old, out, sizeof out));
        }
        v[0] += 1;
        REJECT(bcsg_delta_record(&d, 1, slot, v));
        REJECT(bcsg_quad(&d, 1, slot, src, 5, out));
    }
    printf("%u CSD glyph identity/quad cases, %u rejects PASS\n", pass, bad);
    return 0;
}
