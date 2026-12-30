#ifndef PSU_HIGHFPS_CSD_RECEIPT_H
#define PSU_HIGHFPS_CSD_RECEIPT_H
#include "csd_clock.h"
#include "csd_channels.h"
/* Same-frame, bounded receipts. No live pointers retained by channel data.
   States: 1 evaluating, 2 evaluated, 3 sealed, 4 poisoned. */
#define BCSD_SCENES 32u
#define BCSD_TRACKS 64u
#define BCSD_SCAN_MAX 128u
typedef struct
{
    BCSClockReceipt clock;
    unsigned state, root, tick, draws;
} BCSScene;
typedef struct
{
    unsigned scene, cast, channel, base, valid;
    BCSKey pair[2];
} BCSTrack;
typedef struct
{
    unsigned frame, generation, root, tick, count, tracks, scope;
    BCSScene scene[BCSD_SCENES];
    BCSTrack track[BCSD_TRACKS];
} BCSReceipts;
static void bcsr_begin(BCSReceipts* s, unsigned frame, unsigned generation, unsigned root, unsigned tick)
{
    s->frame = frame;
    s->generation = generation;
    s->root = root;
    s->tick = tick;
    s->count = s->tracks = s->scope = 0;
}
static BCSScene* bcsr_find(BCSReceipts* s, unsigned scene)
{
    unsigned i;
    for (i = 0; i < s->count; i++)
        if (s->scene[i].clock.scene == scene)
            return s->scene + i;
    return 0;
}
static int bcsr_open(BCSReceipts* s, unsigned scene, unsigned resource, unsigned workspace, float evaluated)
{
    BCSScene* p;
    BCSClockReceipt zero = {0};
    if (s->scope)
    {
        s->scene[s->scope - 1].state = 4;
        s->scope = 0;
        return 0;
    }
    if ((p = bcsr_find(s, scene)) != 0)
    {
        p->state = 4;
        return 0;
    }
    if (!s->frame || !s->generation || !s->root || !scene || !resource || !workspace || !bcsd_finite(evaluated) ||
        s->count == BCSD_SCENES)
        return 0;
    p = s->scene + s->count;
    p->clock = zero;
    p->clock.scene = scene;
    p->clock.resource = resource;
    p->clock.workspace = workspace;
    p->clock.frame = s->frame;
    p->clock.generation = s->generation;
    p->clock.evaluated = evaluated;
    p->root = s->root;
    p->tick = s->tick;
    p->draws = 0;
    p->state = 1;
    s->scope = ++s->count;
    return 1;
}
static void bcsr_close(BCSReceipts* s, unsigned scene)
{
    if (s->scope)
    {
        BCSScene* p = s->scene + s->scope - 1;
        p->state = p->state == 1 && p->clock.scene == scene ? 2 : 4;
        s->scope = 0;
    }
}
static int bcsr_track(BCSReceipts* s, unsigned cast, unsigned channel, const BCSKey* key, unsigned n, float time,
                      unsigned value)
{
    unsigned i, base, lo;
    BCSTrack* t;
    BCSScene* p;
    if (!s->scope || !cast || s->tracks == BCSD_TRACKS || n < 2 || n > BCSD_SCAN_MAX)
        return 0;
    p = s->scene + s->scope - 1;
    if (p->state != 1 || time != p->clock.evaluated || !bcsd_channel_sample(channel, key, n, time, &base) ||
        base != value)
        return 0;
    for (i = 0; i < s->tracks; i++)
        if (s->track[i].scene == p->clock.scene && s->track[i].cast == cast && s->track[i].channel == channel)
        {
            s->track[i].valid = 0;
            return 0;
        }
    for (lo = 0; lo + 1 < n && time >= (float)key[lo + 1].tick; lo++)
    {
    }
    if (lo + 1 >= n)
        return 0;
    t = s->track + s->tracks++;
    t->scene = p->clock.scene;
    t->cast = cast;
    t->channel = channel;
    t->base = value;
    t->valid = 1;
    t->pair[0] = key[lo];
    t->pair[1] = key[lo + 1];
    return 1;
}
static int bcsr_seal(BCSReceipts* s, unsigned scene, unsigned resource, unsigned workspace, float previous, float next,
                     float lower, float upper, float speed, float rate, float delta, unsigned blocked)
{
    BCSScene* p = bcsr_find(s, scene);
    float v;
    if (!p)
        return 0;
    if (p->state != 2 || p->clock.resource != resource || p->clock.workspace != workspace)
    {
        p->state = 4;
        return 0;
    }
    p->clock.previous = previous;
    p->clock.next = next;
    p->clock.lower = lower;
    p->clock.upper = upper;
    p->clock.speed = speed;
    p->clock.resource_rate = rate;
    p->clock.delta = delta;
    p->clock.blocked = blocked;
    if (!bcsd_sample(&p->clock, .5, &v))
    {
        p->state = 4;
        return 0;
    }
    p->state = 3;
    return 1;
}
static BCSScene* bcsr_draw(BCSReceipts* s, unsigned scene, unsigned resource, unsigned workspace, unsigned frame,
                           unsigned generation, unsigned root, unsigned tick, int replay, float previous, float next,
                           unsigned blocked)
{
    BCSScene* p = bcsr_find(s, scene);
    if (!p || p->state != 3 || frame != s->frame || generation != s->generation || root != s->root ||
        tick - s->tick != (unsigned)(replay != 0) || resource != p->clock.resource || workspace != p->clock.workspace ||
        previous != p->clock.previous || next != p->clock.next || blocked)
        return 0;
    if (!replay)
    {
        if (p->draws)
        {
            p->state = 4;
            return 0;
        }
        p->draws = 1;
    }
    else if (p->draws != 1)
        return 0;
    return p;
}
static int bcsr_value(const BCSTrack* t, const BCSScene* p, double phase, unsigned* out)
{
    float sample;
    if (!t || !p || !t->valid || !t->scene || t->scene != p->clock.scene || p->state != 3 ||
        !bcsd_sample(&p->clock, phase, &sample))
        return 0;
    return bcsd_channel_pair(t->channel, t->pair, 2, p->clock.evaluated, t->base, sample, out);
}
#endif
