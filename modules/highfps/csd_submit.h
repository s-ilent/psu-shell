#ifndef PSU_HIGHFPS_CSD_SUBMIT_H
#define PSU_HIGHFPS_CSD_SUBMIT_H
#include "csd_hierarchy.h"
/* First live subset: corner colours only. Keep transform, inherited tint,
   position, UV, topology and all external attachment coordinates native. */
static int bcsv_colours_only(const BCSHScene* s, const BCSHNode* n, unsigned count)
{
    unsigned i, j, step, changed = 0;
    const BCSGeometry* g;
    if (!s || !n || !count || count > BCSH_MAX || s->count != count)
        return 0;
    for (i = 0; i < count; i++)
    {
        g = &s->node[i].geom;
        if (s->node[i].cast != n[i].cast || g->count != n[i].geom.count || g->stride != n[i].geom.stride ||
            g->count > BCSD_QUADS_MAX || (g->stride != 12 && g->stride != 20) ||
            !bcsd_derived_equal(&g->derived, &n[i].geom.native) || (g->count && !n[i].geom.draw))
            return 0;
        step = g->stride / 4;
        for (j = 0; j < g->count * g->stride; j++)
            if (g->words[j] != n[i].geom.draw[j])
            {
                if (j % step != 2)
                    return 0;
                changed = 1;
            }
    }
    return changed != 0;
}
/* Verify the actual native source (including compact copies) before changing
   the argument. Output storage is disjoint and borrowed only synchronously. */
static int bcsv_quad(const BCSHNode* n, const BCSGeometry* g, unsigned index, unsigned stride, const unsigned* source,
                     unsigned* out)
{
    unsigned i, j, srcstep, dststep, off, expected, changed = 0;
    if (!n || !g || !source || !out || source == out || !n->geom.draw || g->count != n->geom.count ||
        g->stride != n->geom.stride || g->count > BCSD_QUADS_MAX || index >= g->count ||
        (g->stride != 12 && g->stride != 20) || (stride != g->stride && !(stride == 12 && g->stride == 20)) ||
        !bcsd_derived_equal(&g->derived, &n->geom.native))
        return 0;
    srcstep = g->stride / 4;
    dststep = stride / 4;
    off = index * g->stride;
    for (i = 0; i < 4; i++)
        for (j = 0; j < srcstep; j++)
        {
            unsigned k = off + i * srcstep + j;
            expected = j == 2 ? bcsd_mul_color(n->words[8 + i], n->geom.native.tint) : g->words[k];
            if (n->geom.draw[k] != expected || (j < dststep && source[i * dststep + j] != expected))
                return 0;
            if (j == 2 && g->words[k] != expected)
                changed = 1;
        }
    if (!changed)
        return 0;
    for (i = 0; i < 4; i++)
        for (j = 0; j < dststep; j++)
            out[i * dststep + j] = g->words[off + i * srcstep + j];
    return 1;
}
#endif
