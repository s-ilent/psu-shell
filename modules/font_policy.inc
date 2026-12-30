#include "../core/trace_samples.h"
/* Exact producer calls in list-window helpers 5af0e0/5af230/5af2d0.
   Their glyph positions add the window's cc/d0 origin. Top-left domain is
   deliberately guarded, because the native comparison did not exercise these menus. */
static int menu_font_delta(u32 origin, u32 w, u32 h, int active, float minx, float miny, float maxx, float maxy,
                           float* dx, float* dy)
{
    float ox, oy;
    if (!active || !psu_ui_scaled_display(w, h))
        return 0;
    if (origin != PSU_VA_5AF1E9 && origin != PSU_VA_5AF2B6 && origin != PSU_VA_5AF408)
        return 0;
    ox = ((float)w - 1280) * 0.075f;
    oy = ((float)h - 720) * 0.075f;
    if (minx < ox || miny < oy || maxx > ox + 640 || maxy > oy + 480)
        return 0;
    *dx = psu_uniform_fit_display(w, h) ? w * .075f : ox;
    *dy = psu_uniform_fit_display(w, h) ? h * .075f : oy;
    return 6;
}
/* Static evidence: 56f0dd gets glyph origin via CSD cast position 785690;
   same window family as 56f186. Only accept bottom-right domain. */
static int hud_font_delta(u32 outer, u32 w, u32 h, int active, float minx, float miny, float maxx, float maxy,
                          float* dx, float* dy)
{
    int cp = (outer == PSU_VA_570941 || outer == PSU_VA_570A11 || outer == PSU_VA_570A95);
    if ((outer != PSU_VA_56F0E2 && !cp) || !active || !psu_ui_scaled_display(w, h))
        return 0;
    /* CP has an exclusive verified producer; never split its text at a viewport boundary. */
    if (!cp && (minx < (float)w * 0.5f || miny < (float)h * 0.5f || maxx > (float)w || maxy > (float)h))
        return 0;
    *dx = ui_display_anchor_fraction(w, h, 1280.0f, .925f);
    *dy = ui_display_anchor_fraction(w, h, 720.0f, .925f);
    return 7;
}
static int coherent_font_delta(u32 origin, u32 outer, int scoped, u32 w, u32 h, int active, float minx, float miny,
                               float maxx, float maxy, float* dx, float* dy)
{
    int r;
    if (menu_producer(origin, outer, scoped))
        return menu_delta(w, h, active, dx, dy);
    if (origin == PSU_TEXT_WRAPPER_INNER_RETURN && outer == PSU_VA_5910DF)
        return menu_delta(w, h, active, dx, dy);
    if (origin == PSU_TEXT_WRAPPER_INNER_RETURN && outer == PSU_VA_593789 && menu_delta(w, h, active, dx, dy))
    {
        *dy = ui_display_anchor_fraction(w, h, 720.0f, .925f);
        return 9;
    }
    r = hud_font_delta(outer, w, h, active, minx, miny, maxx, maxy, dx, dy);
    return r;
}
static unsigned font_samples[4096 * 6], font_count;
static void log_font(u32 site, u32 origin, u32 enqueue, float x, float y, float xx, float yy, u32 w, u32 h,
                     int transform, int changed, float dx, float dy)
{
    u32 region = (x > (float)w * 0.5f ? 1 : 0) | (y > (float)h * 0.5f ? 2 : 0);
    unsigned key[5] = {origin, glyph_outer, site, region, glyph_menu};
    char line[400], *p = line;
    if (!trace_sample_take(font_samples, 4096, 5, key, 2048, &font_count, 6))
        return;
    p = put(p, line + sizeof(line) - 3, "font glyph site=");
    p = hex(p, line + sizeof(line) - 3, site);
    p = put(p, line + sizeof(line) - 3, " origin_return=");
    p = hex(p, line + sizeof(line) - 3, origin);
    p = put(p, line + sizeof(line) - 3, " outer_return=");
    p = hex(p, line + sizeof(line) - 3, glyph_outer);
    p = put(p, line + sizeof(line) - 3, " enqueue=");
    p = hex(p, line + sizeof(line) - 3, enqueue);
    p = put(p, line + sizeof(line) - 3, " bounds_bits=");
    p = hex(p, line + sizeof(line) - 3, floatbits(x));
    p = put_char(p, line + sizeof(line) - 3, ',');
    p = hex(p, line + sizeof(line) - 3, floatbits(y));
    p = put_char(p, line + sizeof(line) - 3, ',');
    p = hex(p, line + sizeof(line) - 3, floatbits(xx));
    p = put_char(p, line + sizeof(line) - 3, ',');
    p = hex(p, line + sizeof(line) - 3, floatbits(yy));
    p = put(p, line + sizeof(line) - 3, " menu_scope=");
    p = dec(p, line + sizeof(line) - 3, glyph_menu);
#if OWNER_SCOPE
    p = put(p, line + sizeof(line) - 3, " owner_scope=");
    p = dec(p, line + sizeof(line) - 3, glyph_owner_transform.kind);
#endif
    p = put(p, line + sizeof(line) - 3, " transform=");
    p = dec(p, line + sizeof(line) - 3, transform);
    p = put(p, line + sizeof(line) - 3, " scaled=");
    p = dec(p, line + sizeof(line) - 3, changed);
    if (changed)
    {
        p = put(p, line + sizeof(line) - 3, " output_bits=");
        p = hex(p, line + sizeof(line) - 3, floatbits(ui_display_submission_axis(transform, x, dx, w, h, 1280.0f)));
        p = put_char(p, line + sizeof(line) - 3, ',');
        p = hex(p, line + sizeof(line) - 3, floatbits(ui_display_submission_axis(transform, y, dy, w, h, 720.0f)));
        p = put_char(p, line + sizeof(line) - 3, ',');
        p = hex(p, line + sizeof(line) - 3, floatbits(ui_display_submission_axis(transform, xx, dx, w, h, 1280.0f)));
        p = put_char(p, line + sizeof(line) - 3, ',');
        p = hex(p, line + sizeof(line) - 3, floatbits(ui_display_submission_axis(transform, yy, dy, w, h, 720.0f)));
    }
    emit("ui", line, p, sizeof(line));
}
