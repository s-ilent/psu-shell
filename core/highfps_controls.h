#ifndef PSU_HIGHFPS_CONTROLS_H
#define PSU_HIGHFPS_CONTROLS_H
#include "../debug/highfps_debug.h"
typedef struct
{
    unsigned int rate, flags;
} BControl;
/* Commands are session-local. Reset counters is not recovery from a failed
   native restoration. No command can clear the hard failure latch. */
static int b_control_apply(BControl* s, unsigned int row)
{
    switch (row)
    {
    case B_CTL_RATE:
        s->rate = s->rate == 60    ? 90
                  : s->rate == 90  ? 120
                  : s->rate == 120 ? 144
                  : s->rate == 144 ? 165
                  : s->rate == 165 ? 180
                  : s->rate == 180 ? 240
                                   : 60;
        break;
    case B_CTL_CAMERA:
        s->flags ^= B_OPT_CAMERA;
        break;
    case B_CTL_LOD:
        s->flags ^= B_OPT_LOD;
        break;
    case B_CTL_MODEL:
        s->flags ^= B_OPT_MODEL;
        break;
    case B_CTL_AUDIT:
        s->flags ^= B_OPT_AUDIT;
        break;
    case B_CTL_NATIVE:
        s->flags ^= B_OPT_NATIVE;
        break;
    case B_CTL_LOD_WORLD:
        s->flags ^= B_OPT_LOD_WORLD;
        break;
    case B_CTL_MATERIAL:
        s->flags ^= B_OPT_MATERIAL;
        break;
    case B_CTL_PARTICLE:
        s->flags ^= B_OPT_PARTICLE;
        break;
    case B_CTL_PARTICLE_MOVE:
        s->flags ^= B_OPT_PARTICLE_MOVE;
        break;
    case B_CTL_CSD_RESEARCH:
        s->flags ^= B_OPT_CSD_RESEARCH;
        break;
    case B_CTL_RESET:
        return 2;
    default:
        return 0;
    }
    return 1;
}
/* 1 selects next row, 2 requests its action. Physical key edges are
   tracked even when hidden, unfocused, or Ctrl is not held. */
static unsigned int b_control_edge(unsigned int* held, unsigned int keys, int allowed, int ctrl)
{
    unsigned int edge = (keys & 3u) & ~*held;
    *held = keys & 3u;
    return allowed && ctrl && (keys & 3u) != 3u ? edge : 0;
}
static int b_control_queue(unsigned int* pending, unsigned int row, int enabled)
{
    if (!enabled || row >= B_CTL_COUNT || *pending)
        return 0;
    *pending = row + 1;
    return 1;
}
#endif
