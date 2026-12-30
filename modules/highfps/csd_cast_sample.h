#ifndef PSU_HIGHFPS_CSD_CAST_SAMPLE_H
#define PSU_HIGHFPS_CSD_CAST_SAMPLE_H
#include "csd_clock.h"
#include "csd_channels.h"
/* A verified caller supplies the effective motion channels (not static
   overrides or fallback defaults) and native words at evaluator time.
   This is private channel data only, not a cloned cast or draw workspace. */
typedef struct
{
    const BCSKey* keys;
    unsigned count;
} BCSChannel;
typedef struct
{
    unsigned scene, resource, workspace, frame, generation, cast, mask;
    unsigned native[BCSD_CHANNELS];
    BCSChannel track[BCSD_CHANNELS];
} BCSCastInput;
typedef struct
{
    unsigned scene, resource, workspace, frame, generation, cast, mask;
    float time;
    unsigned words[BCSD_CHANNELS];
} BCSCastSample;
static int bcsd_cast_sample(const BCSClockReceipt* r, const BCSCastInput* in, double phase, BCSCastSample* out)
{
    BCSCastSample s;
    unsigned i;
    float time;
    if (!r || !in || !out || !in->cast || !in->mask || (in->mask & ~0x7fffu) || in->scene != r->scene ||
        in->resource != r->resource || in->workspace != r->workspace || in->frame != r->frame ||
        in->generation != r->generation || !bcsd_sample(r, phase, &time))
        return 0;
    s.scene = in->scene;
    s.resource = in->resource;
    s.workspace = in->workspace;
    s.frame = in->frame;
    s.generation = in->generation;
    s.cast = in->cast;
    s.mask = in->mask;
    s.time = time;
    for (i = 0; i < BCSD_CHANNELS; i++)
    {
        s.words[i] = in->native[i];
        if ((in->mask & (1u << i)) && !bcsd_channel_pair(i, in->track[i].keys, in->track[i].count, r->evaluated,
                                                         in->native[i], time, s.words + i))
            return 0;
    }
    *out = s;
    return 1;
}
#endif
