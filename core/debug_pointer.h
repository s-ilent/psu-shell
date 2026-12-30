#ifndef PSU_DEBUG_POINTER_H
#define PSU_DEBUG_POINTER_H
/* Geometry from the last submitted native ImGui frame, in backbuffer pixels. */
#define PSU_DEBUG_HIT_CAP 512u
typedef struct
{
    float x0, y0, x1, y1;
} PsuHitRect;
typedef struct
{
    PsuHitRect rect[PSU_DEBUG_HIT_CAP];
    unsigned count;
    int overflow;
} PsuHitMap;
static void psu_hit_clear(PsuHitMap* m)
{
    m->count = 0;
    m->overflow = 0;
}
static void psu_hit_add(PsuHitMap* m, PsuHitRect r)
{
    if (!(r.x0 < r.x1 && r.y0 < r.y1))
        return;
    if (m->count == PSU_DEBUG_HIT_CAP)
    {
        m->overflow = 1;
        return;
    }
    m->rect[m->count++] = r;
}
static int psu_hit_test(const PsuHitMap* m, float x, float y)
{
    unsigned i;
    if (m->overflow)
        return 0;
    for (i = 0; i < m->count; i++)
    {
        const PsuHitRect* r = m->rect + i;
        if (x >= r->x0 && x < r->x1 && y >= r->y0 && y < r->y1)
            return 1;
    }
    return 0;
}
/* A held gameplay press cannot migrate into the overlay. A press begun on
   an enabled item stays owned through a drag outside, until release. */
typedef struct
{
    int armed, down, owned;
} PsuPointerGate;
static int psu_pointer_gate(PsuPointerGate* g, int active, int hit, int held)
{
    if (!active)
    {
        g->armed = g->down = g->owned = 0;
        return 0;
    }
    if (!held)
    {
        g->armed = 1;
        g->down = g->owned = 0;
        return hit;
    }
    if (!g->down)
    {
        g->owned = g->armed && hit;
        g->down = 1;
    }
    return g->owned;
}
#endif
