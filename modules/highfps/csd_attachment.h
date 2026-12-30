#ifndef PSU_HIGHFPS_CSD_ATTACHMENT_H
#define PSU_HIGHFPS_CSD_ATTACHMENT_H
#include "csd_hierarchy.h"
/* Native position getter uses its own canvas at query time, not necessarily
   the canvas used when rebuilding geometry. Keep raw identity + exact output. */
#define BCSA_MAX 128u
#define BCSA_CACHED 1u
#define BCSA_DIRECT 2u
#define BCSA_UNKNOWN 0u
#define BCSA_ICON 3u
#define BCSA_MIXED 4u
typedef struct
{
    unsigned inner, cast, site, frame, generation, root, tick, mode, valid, owner, cache_offset, owner_vtable,
        owner_project;
    float numerator, aspect, origin[2], matrix[6], position[2];
} BCSAnchor;
typedef struct
{
    unsigned count, overflow;
    BCSAnchor item[BCSA_MAX];
} BCSAnchors;
static unsigned bcsa_cache_offset(unsigned site)
{
    switch (site)
    {
    case 0x5968f3u:
        return 0xc8;
    case 0x5ae7f3u:
        return 0xbc;
    case 0x5aeb22u:
    case 0x5b3dc0u:
    case 0x5b6b63u:
    case 0x5bb1c3u:
    case 0x5bbccdu:
    case 0x5be073u:
    case 0x69c77bu:
        return 0xcc;
    case 0x5c72d1u:
        return 0x16e8;
    default:
        return 0;
    }
}
static unsigned bcsa_mode(unsigned site)
{
    if (bcsa_cache_offset(site))
        return BCSA_CACHED;
    switch (site)
    {
    case 0x557145u:
        return BCSA_DIRECT;
    case 0x59cbb7u:
        return BCSA_ICON;
    case 0x58a319u:
    case 0x5bec59u:
        return BCSA_MIXED;
    default:
        return BCSA_UNKNOWN;
    }
}
static int bcsa_position(const BCSAnchor* a, const float* m, float* out)
{
    float y, x;
    unsigned i;
    if (!a || !m || !out || !(a->aspect >= .125f && a->aspect <= 16) ||
        !(a->numerator >= .125f && a->numerator <= 16) || !bcsd_number(a->origin[0]) || !bcsd_number(a->origin[1]))
        return 0;
    for (i = 0; i < 6; i++)
        if (!bcsd_number(m[i]))
            return 0;
    /* 789190: transform zero, multiply Y by unrounded aspect ratio,
       store float, then 7855C0 adds pixel origin. */
    y = (float)((double)m[5] * ((double)a->numerator / a->aspect));
    x = (float)((double)m[2] + a->origin[0]);
    y = (float)((double)y + a->origin[1]);
    if (!bcsd_number(x) || !bcsd_number(y))
        return 0;
    out[0] = x;
    out[1] = y;
    return 1;
}
static int bcsa_same(const BCSAnchor* a, const BCSAnchor* b)
{
    unsigned i;
    if (a->cast != b->cast || a->owner != b->owner || a->owner_vtable != b->owner_vtable ||
        a->owner_project != b->owner_project || a->cache_offset != b->cache_offset || a->frame != b->frame ||
        a->generation != b->generation || a->root != b->root || a->tick != b->tick || a->mode != b->mode ||
        bcsd_bits(a->numerator) != bcsd_bits(b->numerator) || bcsd_bits(a->aspect) != bcsd_bits(b->aspect))
        return 0;
    for (i = 0; i < 2; i++)
        if (bcsd_bits(a->origin[i]) != bcsd_bits(b->origin[i]) ||
            bcsd_bits(a->position[i]) != bcsd_bits(b->position[i]))
            return 0;
    for (i = 0; i < 6; i++)
        if (bcsd_bits(a->matrix[i]) != bcsd_bits(b->matrix[i]))
            return 0;
    return 1;
}
static int bcsa_record(BCSAnchors* s, const BCSAnchor* a)
{
    unsigned i;
    float native[2];
    if (!s || !a || !a->inner || !a->cast || !a->site || !a->frame || !a->generation || !a->root ||
        a->mode != bcsa_mode(a->site) || a->cache_offset != bcsa_cache_offset(a->site) ||
        (a->cache_offset && (!a->owner || !a->owner_vtable || !a->owner_project)) || (!a->cache_offset && a->owner) ||
        !bcsa_position(a, a->matrix, native) || bcsd_bits(native[0]) != bcsd_bits(a->position[0]) ||
        bcsd_bits(native[1]) != bcsd_bits(a->position[1]))
        return 0;
    for (i = 0; i < s->count; i++)
        if (s->item[i].inner == a->inner && s->item[i].site == a->site)
        {
            if (!s->item[i].valid || !bcsa_same(s->item + i, a))
            {
                s->item[i].valid = 0;
                return 0;
            }
            return 1;
        }
    if (s->count >= BCSA_MAX)
    {
        s->overflow = 1;
        return 0;
    }
    s->item[s->count] = *a;
    s->item[s->count++].valid = 1;
    return 1;
}
/* Cached producer must still have the exact value observed at the getter.
   Caller checks owner lifetime, vtable and project identity before reading. */
static int bcsa_cached_value(const BCSAnchor* a, unsigned owner, unsigned offset, const unsigned* words)
{
    return a && words && a->valid && a->mode == BCSA_CACHED && a->owner == owner && a->cache_offset == offset &&
           words[0] == bcsd_bits(a->position[0]) && words[1] == bcsd_bits(a->position[1]);
}
/* Only translation, not rotation/scale/tint: a text producer that consumes
   the origin is not known to consume the full affine matrix. */
static int bcsa_delta(const BCSAnchor* a, const BCSHNode* node, const BCSHResult* sample, unsigned frame,
                      unsigned generation, unsigned root, unsigned tick, float* out)
{
    unsigned i;
    float next[2], dx, dy;
    if (!a || !node || !sample || !out || !a->valid || (a->mode != BCSA_DIRECT && a->mode != BCSA_CACHED) ||
        a->cast != node->cast || sample->cast != node->cast || a->frame != frame || a->generation != generation ||
        a->root != root || a->tick != tick || node->geom.native.tint != sample->geom.derived.tint)
        return 0;
    for (i = 0; i < 6; i++)
    {
        if (bcsd_bits(a->matrix[i]) != bcsd_bits(node->geom.native.m[i]))
            return 0;
        if (i != 2 && i != 5 && bcsd_bits(a->matrix[i]) != bcsd_bits(sample->geom.derived.m[i]))
            return 0;
    }
    if (!bcsa_position(a, sample->geom.derived.m, next))
        return 0;
    dx = (float)((double)next[0] - a->position[0]);
    dy = (float)((double)next[1] - a->position[1]);
    if (!bcsd_number(dx) || !bcsd_number(dy))
        return 0;
    out[0] = dx;
    out[1] = dy;
    return 1;
}
#endif
