#ifndef PSU_HIGHFPS_CSD_GLYPH_H
#define PSU_HIGHFPS_CSD_GLYPH_H
#include "csd_attachment.h"
/* Link one native glyph slot to a direct subtitle origin receipt. The caller
   must prove getter output-address identity, not merely matching XY. */
#define BCSG_CAP 2000u
#define BCSG_WORDS 15u
#define BCSG_BYTES 60u
typedef struct
{
    unsigned ptr, frame, anchor, inner, cast, x, y, valid;
} BCSGlyphLink;
typedef struct
{
    unsigned frame, slot, state;
    float dx, dy;
} BCSGlyphDelta;
static int bcsg_link(BCSGlyphLink* l, const BCSAnchor* a, unsigned index, unsigned frame, unsigned ptr, unsigned output,
                     unsigned caller_output, const unsigned* p, unsigned x, unsigned y)
{
    float w, layout, expected, error;
    if (!l)
        return 0;
    l->valid = 0;
    if (!a || !p || !ptr || !output || output != caller_output || index >= BCSA_MAX || !a->valid || a->frame != frame ||
        a->site != 0x557145u || a->mode != BCSA_DIRECT || p[0] != 0x557209u || p[8] != bcsd_bits(a->position[0]) ||
        p[9] != bcsd_bits(a->position[1]) || p[11] != p[9])
        return 0;
    w = bcsd_value(p[6]);
    layout = bcsd_value(p[10]);
    if (!(w > 0 && w <= 16384) || !bcsd_number(layout) || !bcsd_number(bcsd_value(x)) || !bcsd_number(bcsd_value(y)))
        return 0;
    expected = (float)((double)a->position[0] - (double)w * .5);
    error = layout - expected;
    if (!(error >= -.125f && error <= .125f))
        return 0;
    l->ptr = ptr;
    l->frame = frame;
    l->anchor = index;
    l->inner = a->inner;
    l->cast = a->cast;
    l->x = x;
    l->y = y;
    l->valid = 1;
    return 1;
}
static int bcsg_record_match(const BCSGlyphLink* l, const BCSAnchor* a, unsigned frame, unsigned ptr,
                             const unsigned* record)
{
    return l && a && record && l->valid && a->valid && a->frame == frame && l->frame == frame && l->ptr == ptr &&
           l->inner == a->inner && l->cast == a->cast && a->mode == BCSA_DIRECT && a->site == 0x557145u &&
           record[0] == l->x && record[1] == l->y;
}
static int bcsg_delta_record(BCSGlyphDelta* d, unsigned frame, unsigned slot, const float* v)
{
    if (!d || !v || !frame || !slot || !bcsd_number(v[0]) || !bcsd_number(v[1]))
        return 0;
    if (d->state)
    {
        if (d->state != 1 || d->frame != frame || d->slot != slot || bcsd_bits(d->dx) != bcsd_bits(v[0]) ||
            bcsd_bits(d->dy) != bcsd_bits(v[1]))
        {
            d->state = 2;
            return 0;
        }
        return 1;
    }
    d->frame = frame;
    d->slot = slot;
    d->dx = v[0];
    d->dy = v[1];
    d->state = 1;
    return 1;
}
/* Run on a private post-layout quad. Moving the physical anchor and its
   glyph together leaves their already-scaled relative positions unchanged. */
static int bcsg_quad(const BCSGlyphDelta* d, unsigned frame, unsigned slot, const unsigned* src, unsigned stride,
                     unsigned* out)
{
    unsigned i, j;
    float xy[8];
    if (!d || !src || !out || src == out || d->state != 1 || d->frame != frame || d->slot != slot ||
        (stride != 3 && stride != 5) || (!d->dx && !d->dy))
        return 0;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 2; j++)
        {
            float x = bcsd_value(src[i * stride + j]);
            if (!bcsd_number(x))
                return 0;
            xy[i * 2 + j] = (float)((double)x + (j ? d->dy : d->dx));
            if (!bcsd_number(xy[i * 2 + j]))
                return 0;
        }
    for (i = 0; i < 4; i++)
    {
        for (j = 0; j < stride; j++)
            out[i * stride + j] = src[i * stride + j];
        out[i * stride] = bcsd_bits(xy[i * 2]);
        out[i * stride + 1] = bcsd_bits(xy[i * 2 + 1]);
    }
    return 1;
}
#endif
