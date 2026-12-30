#ifndef PSU_HIGHFPS_CSD_HIERARCHY_H
#define PSU_HIGHFPS_CSD_HIERARCHY_H
#include "csd_receipt.h"
#include "csd_geometry.h"
/* Complete, parent-first input for one scene. No resource pointers are
   retained in published geometry. Caller must census all draw-visible casts
   and verify the snapshot and parent edges. Missing receipts never imply static. */
#define BCSH_MAX 32u
#define BCSH_CHANNEL_MASK 0x7fffu
typedef struct
{
    unsigned cast, parent, matrix_parent, motion_mask, override_mask;
    BCSDerived parent_native;
    BCSGeometryInput geom;
    unsigned words[BCSD_CHANNELS];
} BCSHNode;
typedef struct
{
    unsigned cast;
    BCSGeometry geom;
} BCSHResult;
typedef struct
{
    unsigned scene, resource, workspace, frame, generation, count, changed;
    float time;
    BCSHResult node[BCSH_MAX];
} BCSHScene;
static int bcsh_build(const BCSReceipts* receipts, const BCSScene* scene, const BCSHNode* nodes, unsigned count,
                      double phase, BCSGeometry* scratch, BCSHScene* stage)
{
    unsigned i, j, k, mask, seen, changed = 0;
    float time;
    BCSCastInput input;
    BCSCastSample sample;
    const BCSDerived* next;
    if (!stage)
        return 0;
    stage->count = 0;
    if (!receipts || !scene || !nodes || !scratch || !count || count > BCSH_MAX || scene->state != 3 ||
        scene->clock.frame != receipts->frame || scene->clock.generation != receipts->generation ||
        scene->root != receipts->root || scene->tick != receipts->tick || receipts->tracks > BCSD_TRACKS ||
        !bcsd_sample(&scene->clock, phase, &time))
        return 0;
    for (i = 0; i < count; i++)
    {
        const BCSHNode* n = nodes + i;
        BCSDerived native_parent = n->parent_native;
        if (!n->cast || n->cast != n->geom.cast || ((n->motion_mask | n->override_mask) & ~BCSH_CHANNEL_MASK) ||
            !bcsd_matrix_valid(&native_parent))
            return 0;
        for (j = 0; j < i; j++)
            if (nodes[j].cast == n->cast)
                return 0;
        /* External parents are not silently assumed stationary. Root traversal
           sentinel must be supplied by the caller; tint is neutral for no logical parent. */
        next = &native_parent;
        if (n->parent)
        {
            if (n->matrix_parent != n->parent)
                return 0;
            for (j = 0; j < i; j++)
                if (nodes[j].cast == n->parent)
                    break;
            if (j == i || !bcsd_derived_equal(&native_parent, &nodes[j].geom.native))
                return 0;
            next = &stage->node[j].geom.derived;
        }
        else
        {
            if (!n->matrix_parent || n->matrix_parent == n->cast || native_parent.tint != 0xffffffffu)
                return 0;
            for (j = 0; j < count; j++)
                if (nodes[j].cast == n->matrix_parent)
                    return 0;
        }
        mask = n->motion_mask & ~n->override_mask;
        seen = 0;
        input.scene = sample.scene = scene->clock.scene;
        input.resource = sample.resource = scene->clock.resource;
        input.workspace = sample.workspace = scene->clock.workspace;
        input.frame = sample.frame = scene->clock.frame;
        input.generation = sample.generation = scene->clock.generation;
        input.cast = sample.cast = n->cast;
        input.mask = sample.mask = mask;
        sample.time = time;
        for (k = 0; k < BCSD_CHANNELS; k++)
            input.native[k] = sample.words[k] = n->words[k];
        for (j = 0; j < receipts->tracks; j++)
        {
            const BCSTrack* t = receipts->track + j;
            unsigned bit;
            if (t->scene != scene->clock.scene || t->cast != n->cast)
                continue;
            if (t->channel >= BCSD_CHANNELS)
                return 0;
            bit = 1u << t->channel;
            if ((seen & bit) || !(mask & bit) || t->base != n->words[t->channel] ||
                !bcsr_value(t, scene, phase, sample.words + t->channel))
                return 0;
            seen |= bit;
        }
        if (seen != mask)
            return 0;
        if (!bcsd_geometry(&n->geom, &input, &sample, &native_parent, next, scratch, &stage->node[i].geom))
            return 0;
        stage->node[i].cast = n->cast;
        if (!bcsd_derived_equal(&stage->node[i].geom.derived, &n->geom.native))
            changed++;
        else
            for (k = 0; k < n->geom.count * n->geom.stride; k++)
                if (stage->node[i].geom.words[k] != n->geom.draw[k])
                {
                    changed++;
                    break;
                }
    }
    /* Reject track receipts from a cast absent from the complete census. */
    for (j = 0; j < receipts->tracks; j++)
        if (receipts->track[j].scene == scene->clock.scene)
        {
            for (i = 0; i < count; i++)
                if (nodes[i].cast == receipts->track[j].cast)
                    break;
            if (i == count)
                return 0;
        }
    stage->scene = scene->clock.scene;
    stage->resource = scene->clock.resource;
    stage->workspace = scene->clock.workspace;
    stage->frame = scene->clock.frame;
    stage->generation = scene->clock.generation;
    stage->time = time;
    stage->changed = changed;
    stage->count = count;
    return 1;
}
/* Native draw route: a 20-byte record can be compacted to the first three
   words for the untextured quad. No borrowing a private buffer on a stale
   scene, wrong cast, format or index. Caller owns compact scratch. */
static const unsigned* bcsh_quad(const BCSHScene* s, unsigned scene, unsigned resource, unsigned workspace,
                                 unsigned frame, unsigned generation, unsigned cast, unsigned index, unsigned stride,
                                 unsigned* compact)
{
    unsigned i, j, k;
    const BCSGeometry* g;
    const unsigned* src;
    if (!s || !s->count || s->count > BCSH_MAX || scene != s->scene || resource != s->resource ||
        workspace != s->workspace || frame != s->frame || generation != s->generation)
        return 0;
    for (i = 0; i < s->count; i++)
        if (s->node[i].cast == cast)
            break;
    if (i == s->count)
        return 0;
    g = &s->node[i].geom;
    if (index >= g->count || g->count > BCSD_QUADS_MAX || (g->stride != 12 && g->stride != 20))
        return 0;
    src = g->words + index * g->stride;
    if (stride == g->stride)
        return src;
    if (stride != 12 || g->stride != 20 || !compact)
        return 0;
    for (j = 0; j < 4; j++)
        for (k = 0; k < 3; k++)
            compact[j * 3 + k] = src[j * 5 + k];
    return compact;
}
#endif
