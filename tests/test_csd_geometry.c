#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "../modules/highfps/csd_geometry.h"
static unsigned rng = 12345;
static unsigned next(void)
{
    rng = rng * 1664525u + 1013904223u;
    return rng;
}
static unsigned color(unsigned a, unsigned b)
{
    unsigned r = 0;
    for (unsigned j = 0; j < 4; j++)
    {
        unsigned x = (a >> (8 * j)) % 256, y = (b >> (8 * j)) % 256;
        r += ((x * y) / 255) << (8 * j);
    }
    return r;
}
/* Independent affine composition and staged float conversion reference. */
static BCSDerived reference(BCSCanvas c, unsigned flags, BCSDerived p, const unsigned* v)
{
    double angle = (double)bcsd_value(v[3]) * bcsd_value(0x3c8efa35u);
    float co = cos(angle), si = sin(angle);
    float x = (double)bcsd_value(v[1]) * c.width, y = (double)bcsd_value(v[2]) * c.height;
    y = (double)y * c.aspect / c.resource_aspect;
    BCSDerived d = {{0}, flags & 8 ? color(p.tint, v[7]) : v[7]};
    float rot[6] = {co, si, 0, -si, co, 0};
    for (unsigned r = 0; r < 2; r++)
        for (unsigned j = 0; j < 2; j++)
        {
            float z = (double)p.m[3 * r] * rot[j] + (double)p.m[3 * r + 1] * rot[3 + j];
            d.m[3 * r + j] = (double)z * bcsd_value(v[4 + j]);
        }
    for (unsigned r = 0; r < 2; r++)
        d.m[3 * r + 2] = (double)p.m[3 * r] * x + (double)p.m[3 * r + 1] * y + p.m[3 * r + 2];
    return d;
}
static void position(BCSCanvas c, BCSDerived d, float x, float y, unsigned* out)
{
    float r = (double)c.resource_aspect / c.aspect, inv = 1.0 / (double)r;
    float q = (double)y * inv, a = (double)d.m[0] * x + (double)d.m[1] * q + d.m[2],
          b = (double)d.m[3] * x + (double)d.m[4] * q + d.m[5];
    b = (double)b * r;
    a = (double)a + c.origin_x;
    b = (double)b + c.origin_y;
    out[0] = bcsd_bits(a);
    out[1] = bcsd_bits(b);
}
int main(void)
{
    unsigned matrices = 0, vertices = 0, packets = 0, reject = 0;
    BCSGeometry out, saved, scratch;
    unsigned base[40], draw[40], original[40];
    BCSDerived root = {{1, 0, 0, 0, 1, 0}, 0xffffffff};
    for (unsigned j = 0; j < 2048; j++)
    {
        BCSCanvas c = {j % 2 ? 640 : 3840, j % 2 ? 480 : 2160, j % 2 ? 1.3333f : 1.7778f, 1.3333f, 8, 16};
        BCSCastInput parent = {1, 2, 3, 4, 5, 6, 0x0fbe, {0}, {{0}}};
        BCSCastInput child = parent;
        child.cast = 7;
        for (unsigned i = 1; i <= 5; i++)
        {
            parent.native[i] = bcsd_bits(i < 3    ? ((int)(next() % 101) - 50) / 100.f
                                         : i == 3 ? ((int)(next() % 719) - 359)
                                                  : .5f + (next() % 64) / 32.f);
            child.native[i] = bcsd_bits(i < 3    ? ((int)(next() % 101) - 50) / 100.f
                                        : i == 3 ? ((int)(next() % 719) - 359)
                                                 : .5f + (next() % 64) / 32.f);
        }
        for (unsigned i = 7; i < 12; i++)
        {
            parent.native[i] = next();
            child.native[i] = next();
        }
        unsigned pv[15];
        memcpy(pv, parent.native, sizeof pv);
        pv[1] = bcsd_bits(bcsd_value(pv[1]) + .125f);
        pv[3] = bcsd_bits(bcsd_value(pv[3]) + .25f);
        pv[7] = next();
        BCSDerived p0 = reference(c, 15, root, parent.native), p1 = reference(c, 15, root, pv), check;
        HOST_CHECK(bcsd_derive(&c, 15, &root, parent.native, &check) && bcsd_derived_equal(&p0, &check));
        HOST_CHECK(bcsd_derive(&c, 15, &root, pv, &check) && bcsd_derived_equal(&p1, &check));
        matrices += 2;
        BCSCastSample sample = {1, 2, 3, 4, 5, 7, child.mask, 10.5f, {0}};
        memcpy(sample.words, child.native, sizeof sample.words);
        sample.words[1] = bcsd_bits(bcsd_value(sample.words[1]) - .125f);
        sample.words[4] = bcsd_bits(1.5f);
        sample.words[7] = next();
        sample.words[8] = next();
        unsigned stride = j % 2 ? 12 : 20, n = 2 * stride, step = stride / 4, flags = j % 4 ? 15 : 7;
        BCSDerived d0 = reference(c, flags, p0, child.native), d1 = reference(c, flags, p1, sample.words);
        BCSGeometryInput in = {7, flags, 2, stride, c, d0, base, draw};
        for (unsigned i = 0; i < n; i++)
            base[i] = draw[i] = next();
        for (unsigned i = 0; i < 8; i++)
        {
            unsigned off = (i / 4) * stride + (i % 4) * step;
            base[off] = bcsd_bits((float)(i % 4) * 16 - 32);
            base[off + 1] = bcsd_bits((float)(i / 4) * 12 - 6);
            base[off + 2] = child.native[8 + i % 4];
            position(c, d0, bcsd_value(base[off]), bcsd_value(base[off + 1]), draw + off);
            draw[off + 2] = color(base[off + 2], d0.tint);
        }
        memset(&out, 0xa5, sizeof out);
        memset(&scratch, 0x5a, sizeof scratch);
        memcpy(original, draw, n * 4);
        HOST_CHECK(bcsd_geometry(&in, &child, &sample, &p0, &p1, &scratch, &out));
        HOST_CHECK(bcsd_derived_equal(&out.derived, &d1));
        packets++;
        matrices += 2;
        for (unsigned i = 0; i < 8; i++)
        {
            unsigned off = (i / 4) * stride + (i % 4) * step, expect[2];
            position(c, d1, bcsd_value(base[off]), bcsd_value(base[off + 1]), expect);
            HOST_CHECK(out.words[off] == expect[0] && out.words[off + 1] == expect[1] &&
                   out.words[off + 2] == color(sample.words[8 + i % 4], d1.tint));
            for (unsigned k = 3; k < step; k++)
                HOST_CHECK(out.words[off + k] == draw[off + k]);
            vertices++;
        }
        unsigned anchor[2];
        position(c, d1, 0, 0, anchor);
        HOST_CHECK(bcsd_bits(out.anchor[0]) == anchor[0] && bcsd_bits(out.anchor[1]) == anchor[1]);
        HOST_CHECK(!memcmp(original, draw, n * 4));
        for (unsigned i = n; i < BCSD_GEOMETRY_WORDS; i++)
        {
            HOST_CHECK(out.words[i] == 0xa5a5a5a5u);
            HOST_CHECK(scratch.words[i] == 0x5a5a5a5au);
        }
        saved = out;
#define BAD()                                                                                                          \
    do                                                                                                                 \
    {                                                                                                                  \
        HOST_CHECK(!bcsd_geometry(&in, &child, &sample, &p0, &p1, &scratch, &out) && !memcmp(&saved, &out, sizeof out));   \
        reject++;                                                                                                      \
    } while (0)
        draw[(j % 8 / 4) * stride + (j % 4) * step + j % 3] ^= 1;
        BAD();
        memcpy(draw, original, n * 4);
        in.native.tint ^= 1;
        BAD();
        in.native.tint ^= 1;
        in.flags &= ~1u;
        BAD();
        in.flags = flags;
        sample.words[6] ^= 1;
        BAD();
        sample.words[6] ^= 1;
        sample.frame++;
        BAD();
        sample.frame--;
        in.count = 65;
        BAD();
        in.count = 2;
        in.canvas.aspect = 0;
        BAD();
        in.canvas = c;
    }
    for (unsigned a = 0; a < 256; a++)
        for (unsigned b = 0; b < 256; b++)
            HOST_CHECK((bcsd_mul_color(a, b) & 255) == a * b / 255);
    printf("CSD geometry: %u matrices, %u vertices, %u private packets, %u atomic rejects, 65536 byte products PASS\n",
           matrices, vertices, packets, reject);
}
