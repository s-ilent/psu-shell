#ifndef PSU_DEBUG_CONTROLS_H
#define PSU_DEBUG_CONTROLS_H
#include "../debug/debug_api.h"
/* Reject an invalid request as a whole. Availability is derived from hooks
   installed at startup and fault state, never from frontend input. */
static int debug_command_valid(const PsuDebugCommand* c, unsigned available)
{
    if (!c->mask || (c->mask & ~available) || (c->mask & ~511u))
        return 0;
    if ((c->mask & PSU_TEST_RATE) && c->rate != 60 && c->rate != 90 && c->rate != 120 && c->rate != 144 &&
        c->rate != 165 && c->rate != 180 && c->rate != 240)
        return 0;
    if ((c->mask & PSU_TEST_CAMERA) && c->camera > 1)
        return 0;
    if ((c->mask & PSU_TEST_LOD) && c->lod > 1)
        return 0;
    if ((c->mask & PSU_TEST_AF) && c->af > 1)
        return 0;
    if ((c->mask & PSU_TEST_B_ACTION) && (c->b_action < B_CTL_MODEL || c->b_action >= B_CTL_COUNT))
        return 0;
    if (c->mask & PSU_TEST_GALLERY)
        return c->mask == PSU_TEST_GALLERY && c->gallery_action >= PSU_GALLERY_TYPES && c->gallery_action <= PSU_GALLERY_CLOSE;
    if (c->mask & PSU_TEST_FOV)
        return c->mask == PSU_TEST_FOV && c->fov_percent >= 75 && c->fov_percent <= 150;
    if (c->mask & PSU_TEST_UI_SCALE)
        return c->mask == PSU_TEST_UI_SCALE && c->ui_scale >= 50 && c->ui_scale <= 100;
    if (c->mask & PSU_TEST_GRAPHICS)
        return c->mask == PSU_TEST_GRAPHICS && gl_value_valid(c->graphics_action, c->graphics_value);
    {
        unsigned b = c->mask & ~PSU_TEST_AF;
        if (b && (b & (b - 1)))
            return 0;
    }
    return 1;
}
/* Wait for a release after entering a page, regaining focus, or reset.
   No synthetic click from a button that was already held. */
typedef struct
{
    int armed, down;
} PsuDebugMouseGate;
static int debug_mouse_gate(PsuDebugMouseGate* g, int active, int held)
{
    if (!active)
    {
        g->armed = g->down = 0;
        return 0;
    }
    if (!g->armed)
    {
        if (!held)
            g->armed = 1;
        g->down = 0;
        return 0;
    }
    g->down = held != 0;
    return g->down;
}
#endif
