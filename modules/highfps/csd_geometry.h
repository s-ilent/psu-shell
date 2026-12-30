#ifndef PSU_HIGHFPS_CSD_GEOMETRY_H
#define PSU_HIGHFPS_CSD_GEOMETRY_H
#include "csd_cast_sample.h"
/* Pure subset of 787700/7872F0/786FE0/7870A0. All three transform
   inheritance bits must be set. No encoded geometry/topology changes. */
#define BCSD_QUADS_MAX 64u
#define BCSD_GEOMETRY_WORDS (BCSD_QUADS_MAX * 20u)
typedef struct
{
    float m[6];
    unsigned tint;
} BCSDerived;
typedef struct
{
    float width, height, aspect, resource_aspect, origin_x, origin_y;
} BCSCanvas;
typedef struct
{
    unsigned cast, flags, count, stride;
    BCSCanvas canvas;
    BCSDerived native;
    const unsigned *base, *draw;
} BCSGeometryInput;
typedef struct
{
    BCSDerived derived;
    float anchor[2];
    unsigned count, stride, words[BCSD_GEOMETRY_WORDS];
} BCSGeometry;
static int bcsd_matrix_valid(const BCSDerived* m)
{
    unsigned i;
    if (!m)
        return 0;
    for (i = 0; i < 6; i++)
        if (!bcsd_number(m->m[i]))
            return 0;
    return 1;
}
static int bcsd_canvas_valid(const BCSCanvas* c)
{
    return c && c->width > 0 && c->width <= 16384 && c->height > 0 && c->height <= 16384 && c->aspect >= .125f &&
           c->aspect <= 16 && c->resource_aspect >= .125f && c->resource_aspect <= 16 && bcsd_number(c->origin_x) &&
           bcsd_number(c->origin_y);
}
static unsigned bcsd_mul_color(unsigned a, unsigned b)
{
    unsigned i, r = 0;
    for (i = 0; i < 32; i += 8)
        r |= ((((a >> i) & 255u) * ((b >> i) & 255u)) / 255u) << i;
    return r;
}
/* Mirror the verified x87 leaf, including its float angle constant and
   rounding of the two trig results. Only x86/x64 builds are supported. */
static int bcsd_trig(float degrees, float* co, float* si)
{
    float multiplier = bcsd_value(0x3c8efa35u), cosine, sine;
    if (!(degrees >= -360 && degrees <= 360))
        return 0;
#if defined(_MSC_VER) && defined(_M_IX86)
    __asm { fld degrees }
    __asm
    {
        fmul multiplier
    }
    __asm { fld st(0) }
    __asm
    {
        fcos
    }
    __asm { fstp cosine }
    __asm
    {
        fsin
    }
    __asm { fstp sine }
#elif defined(__i386__) || defined(__x86_64__)
    __asm__ volatile("flds %2; fmuls %3; fld %%st(0); fcos; fstps %0; fsin; fstps %1"
                     : "=m"(cosine), "=m"(sine)
                     : "m"(degrees), "m"(multiplier)
                     : "st", "st(1)");
#else
    return 0;
#endif
    *co = cosine;
    *si = sine;
    return 1;
}
static int bcsd_derive(const BCSCanvas* c, unsigned flags, const BCSDerived* p, const unsigned* v, BCSDerived* out)
{
    BCSDerived d;
    float x, y, sx, sy, co, si, a, b;
    unsigned i;
    if (!bcsd_canvas_valid(c) || !bcsd_matrix_valid(p) || !v || !out || (flags & 7u) != 7u)
        return 0;
    for (i = 1; i <= 5; i++)
        if (!bcsd_number(bcsd_value(v[i])))
            return 0;
    x = (float)((double)bcsd_value(v[1]) * c->width);
    y = (float)((double)bcsd_value(v[2]) * c->height);
    y = (float)((double)y * c->aspect / c->resource_aspect);
    sx = bcsd_value(v[4]);
    sy = bcsd_value(v[5]);
    if (!bcsd_trig(bcsd_value(v[3]), &co, &si))
        return 0;
    for (i = 0; i < 6; i += 3)
    {
        d.m[i + 2] = (float)((double)p->m[i] * x + (double)p->m[i + 1] * y + p->m[i + 2]);
        a = (float)((double)p->m[i] * co - (double)p->m[i + 1] * si);
        b = (float)((double)p->m[i] * si + (double)p->m[i + 1] * co);
        d.m[i] = (float)((double)a * sx);
        d.m[i + 1] = (float)((double)b * sy);
    }
    d.tint = (flags & 8u) ? bcsd_mul_color(p->tint, v[7]) : v[7];
    if (!bcsd_matrix_valid(&d))
        return 0;
    *out = d;
    return 1;
}
static int bcsd_derived_equal(const BCSDerived* a, const BCSDerived* b)
{
    unsigned i;
    if (a->tint != b->tint)
        return 0;
    for (i = 0; i < 6; i++)
        if (bcsd_bits(a->m[i]) != bcsd_bits(b->m[i]))
            return 0;
    return 1;
}
static int bcsd_position(const BCSCanvas* c, const BCSDerived* d, float x, float y, float* out)
{
    float ratio = (float)((double)c->resource_aspect / c->aspect), inv = (float)(1.0 / (double)ratio), a, b;
    if (!bcsd_number(x) || !bcsd_number(y))
        return 0;
    y = (float)((double)y * inv);
    a = (float)((double)d->m[0] * x + (double)d->m[1] * y + d->m[2]);
    b = (float)((double)d->m[3] * x + (double)d->m[4] * y + d->m[5]);
    b = (float)((double)b * ratio);
    a = (float)((double)a + c->origin_x);
    b = (float)((double)b + c->origin_y);
    if (!bcsd_number(a) || !bcsd_number(b))
        return 0;
    out[0] = a;
    out[1] = b;
    return 1;
}
/* The input record is immutable. Start from the native draw words so UV,
   secondary fields and padding are preserved. Reconstruct X/Y/color only. */
static int bcsd_geometry(const BCSGeometryInput* in, const BCSCastInput* cast, const BCSCastSample* sample,
                         const BCSDerived* parent0, const BCSDerived* parent1, BCSGeometry* scratch, BCSGeometry* out)
{
    /* Caller provides disjoint private scratch and publication storage. */ BCSDerived base;
    unsigned i, j, n, step, off, oldcolor, newcolor;
    float old[2], next[2];
    if (!in || !cast || !sample || !scratch || !out || scratch == out || !in->cast || in->cast != cast->cast ||
        sample->cast != cast->cast || sample->scene != cast->scene || sample->resource != cast->resource ||
        sample->workspace != cast->workspace || sample->frame != cast->frame ||
        sample->generation != cast->generation || sample->mask != cast->mask || !bcsd_number(sample->time) ||
        in->count > BCSD_QUADS_MAX || (in->stride != 12 && in->stride != 20) || (in->count && (!in->base || !in->draw)))
        return 0;
    /* Channels outside transform/tint/corner colors must remain unchanged. */
    for (i = 0; i < BCSD_CHANNELS; i++)
        if ((i == 0 || i == 6 || i >= 12 || !(cast->mask & (1u << i))) && cast->native[i] != sample->words[i])
            return 0;
    if (!bcsd_derive(&in->canvas, in->flags, parent0, cast->native, &base) || !bcsd_derived_equal(&base, &in->native) ||
        !bcsd_derive(&in->canvas, in->flags, parent1, sample->words, &scratch->derived))
        return 0;
    if (!bcsd_position(&in->canvas, &scratch->derived, 0, 0, scratch->anchor))
        return 0;
    n = in->count * in->stride;
    step = in->stride / 4;
    scratch->count = in->count;
    scratch->stride = in->stride;
    /* The unused tail is not part of the published packet. */
    for (i = 0; i < n; i++)
        ((volatile unsigned*)scratch->words)[i] = in->draw[i];
    for (i = 0; i < in->count; i++)
        for (j = 0; j < 4; j++)
        {
            off = i * in->stride + j * step;
            if (!bcsd_position(&in->canvas, &base, bcsd_value(in->base[off]), bcsd_value(in->base[off + 1]), old) ||
                !bcsd_position(&in->canvas, &scratch->derived, bcsd_value(in->base[off]), bcsd_value(in->base[off + 1]),
                               next))
                return 0;
            oldcolor = bcsd_mul_color(cast->native[8 + j], base.tint);
            newcolor = bcsd_mul_color(sample->words[8 + j], scratch->derived.tint);
            if (in->base[off + 2] != cast->native[8 + j] || in->draw[off] != bcsd_bits(old[0]) ||
                in->draw[off + 1] != bcsd_bits(old[1]) || in->draw[off + 2] != oldcolor)
                return 0;
            scratch->words[off] = bcsd_bits(next[0]);
            scratch->words[off + 1] = bcsd_bits(next[1]);
            scratch->words[off + 2] = newcolor;
        }
    /* The lean x86 proxy has no CRT. Publish the complete private packet
       with bounded scalar/word stores instead of a compiler-emitted memcpy. */
    out->derived = scratch->derived;
    out->anchor[0] = scratch->anchor[0];
    out->anchor[1] = scratch->anchor[1];
    out->count = scratch->count;
    out->stride = scratch->stride;
    for (i = 0; i < n; i++)
        ((volatile unsigned*)out->words)[i] = scratch->words[i];
    return 1;
}
#endif
