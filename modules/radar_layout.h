#ifndef PSU_RADAR_LAYOUT_H
#define PSU_RADAR_LAYOUT_H
#include "../core/ui_affine.h"

/* Safe-area radar only. The mask fixture is the original 720p logical mask,
   not an already transformed native frame. Retain the mode-28 camera's
   offset from the mask centre (large map: +1 logical pixel vertically).
   This candidate does not admit a new native resolution or camera owner. */
typedef struct
{
    UiAffine logical;
    float mask[4];
    unsigned clear[4];
    float projection[4];
} UiRadarLayout;

static inline int ui_radar_layout(UiRadarLayout* out, unsigned w, unsigned h, unsigned percent, unsigned large)
{
    UiRadarLayout v;
    float x, y, ww, hh, s, cx, cy, ax;
    if (!out || large > 1)
        return 0;
    ax = large ? .075f : .925f;
    if (!ui_affine_make(&v.logical, w, h, percent, 1280.0f * ax, 54.0f, (float)w * ax, (float)h * .075f))
        return 0;
    s = v.logical.x.scale;
    v.mask[0] = ui_affine_forward_axis(v.logical.x, large ? 111.0f : 1058.0f);
    v.mask[1] = ui_affine_forward_axis(v.logical.y, large ? 107.0f : 56.0f);
    v.mask[2] = (large ? 514.0f : 124.0f) * s;
    v.mask[3] = (large ? 176.0f : 124.0f) * s;
    x = v.mask[0] + (large ? s : -s);
    y = v.mask[1] + (large ? s : -s);
    ww = v.mask[2] + (large ? -s : 3 * s);
    hh = v.mask[3] + (large ? -s : 3 * s);
    if (!(x >= 0 && y >= 0 && ww > 0 && hh > 0 && x + ww <= w && y + hh <= h))
        return 0;
    v.clear[0] = (unsigned)(x + .5f);
    v.clear[1] = (unsigned)(y + .5f);
    v.clear[2] = (unsigned)(ww + .5f);
    v.clear[3] = (unsigned)(hh + .5f);
    if (!v.clear[2] || !v.clear[3] || v.clear[0] + v.clear[2] > w || v.clear[1] + v.clear[3] > h)
        return 0;
    cx = ui_affine_forward_axis(v.logical.x, large ? 368.0f : 1120.0f);
    cy = ui_affine_forward_axis(v.logical.y, large ? 196.0f : 118.0f);
    /* Original post-perspective normalized transform; Y stored down-positive.
       Equal world transverse displacements have equal pixel magnitudes with
       native camera aspect 4/3, independent of the physical raster aspect. */
    v.projection[0] = 2 * cx / (float)w - 1;
    v.projection[1] = 2 * cy / (float)h - 1;
    v.projection[2] = 640.0f * s / (float)w;
    v.projection[3] = 480.0f * s / (float)h;
    *out = v;
    return 1;
}
#endif
