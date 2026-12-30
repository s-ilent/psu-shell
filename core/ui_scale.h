#ifndef PSU_UI_SCALE_H
#define PSU_UI_SCALE_H
#include "display_domain.h"
#include "ui_affine.h"
/* Startup or native-frame-boundary factor relative to the existing 720p-to-display mapping.
   Recover its fixed physical anchor from d = A*(1-reference/extent).
   Classification and native layout continue using the original rebase. */
static unsigned int ui_scale_percent = 100;
static float ui_scale_factor(void)
{
    return (float)ui_scale_percent / 100.0f;
}
static float ui_axis_scale(float extent, float reference)
{
    return (extent / reference) * ui_scale_factor();
}
static float ui_axis_map(float p, float d, float extent, float reference)
{
    float old = (p - d) * (extent / reference), anchor;
    UiAffineAxis a;
    if (ui_scale_percent == 100 || extent <= reference)
        return old;
    anchor = d * extent / (extent - reference);
    a.source = a.destination = anchor;
    a.scale = ui_scale_factor();
    return ui_affine_forward_axis(a, old);
}
static float ui_axis_inverse(float p, float d, float extent, float reference)
{
    float anchor;
    UiAffineAxis a;
    if (ui_scale_percent == 100 || extent <= reference)
        return p * reference / extent + d;
    anchor = d * extent / (extent - reference);
    a.source = a.destination = anchor;
    a.scale = ui_scale_factor();
    return ui_affine_inverse_axis(a, p) * reference / extent + d;
}
/* Pair-aware physical UI mapping. Keep the old scalar operations exactly
   for rounded 16:9; only the new landscape domain uses a uniform scale.
   The mapping parameter is the physical pivot in fit mode and the old
   rebase in legacy mode. Native bounds always use a separate rebase. */
static float ui_display_extent(unsigned w, unsigned h, float reference)
{
    return (float)(reference == 1280.0f ? w : h);
}
static float ui_display_axis_scale(unsigned w, unsigned h, float reference)
{
    if (psu_uniform_fit_display(w, h))
        return ui_affine_fit_scale(w, h, ui_scale_percent);
    return ui_axis_scale(ui_display_extent(w, h, reference), reference);
}
static float ui_display_anchor_fraction(unsigned w, unsigned h, float reference, float fraction)
{
    float extent = ui_display_extent(w, h, reference);
    return psu_uniform_fit_display(w, h) ? extent * fraction : (extent - reference) * fraction;
}
static float ui_display_native_rebase(float parameter, unsigned w, unsigned h, float reference)
{
    float extent = ui_display_extent(w, h, reference);
    return psu_uniform_fit_display(w, h) ? parameter * ((extent - reference) / extent) : parameter;
}
static UiAffineAxis ui_display_fit_axis(float pivot, unsigned w, unsigned h, float reference)
{
    UiAffineAxis a;
    (void)reference;
    a.source = a.destination = pivot;
    a.scale = ui_affine_fit_scale(w, h, ui_scale_percent);
    return a;
}
static float ui_display_axis_map(float p, float d, unsigned w, unsigned h, float reference)
{
    if (psu_uniform_fit_display(w, h))
        return ui_affine_forward_axis(ui_display_fit_axis(d, w, h, reference), p);
    return ui_axis_map(p, d, ui_display_extent(w, h, reference), reference);
}
static float ui_display_axis_inverse(float p, float d, unsigned w, unsigned h, float reference)
{
    if (psu_uniform_fit_display(w, h))
        return ui_affine_inverse_axis(ui_display_fit_axis(d, w, h, reference), p);
    return ui_axis_inverse(p, d, ui_display_extent(w, h, reference), reference);
}
/* Telop already uses a virtual 1280x720 source, not native physical XY. */
static UiAffineAxis ui_display_virtual_axis(float d, unsigned w, unsigned h, float reference, float pivot)
{
    UiAffineAxis a;
    a.source = pivot + d;
    a.destination = pivot * ui_display_extent(w, h, reference) / reference;
    a.scale = ui_affine_fit_scale(w, h, ui_scale_percent);
    return a;
}
#endif
