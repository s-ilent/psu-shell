#ifndef PSU_DISPLAY_DOMAIN_H
#define PSU_DISPLAY_DOMAIN_H
/* Retain the rounded 16:9 policy, including the old operation order. */
static inline int psu_rounded_widescreen(unsigned int w, unsigned int h)
{
    unsigned int x, y;
    if (!w || !h || w > 16384 || h > 16384)
        return 0;
    x = w * 9;
    y = h * 16;
    return x > y ? x - y <= 8 : y - x <= 8;
}
/* Explicit physical pivots also cover either reference axis. Keep stock
   1280x960 and 1280x1024 on the native UI path. */
static inline int psu_uniform_fit_display(unsigned int w, unsigned int h)
{
    return w >= 1280 && h >= 720 && w <= 7680 && h <= 4320 && w >= h && !(w == 1280 && (h == 960 || h == 1024)) &&
           !psu_rounded_widescreen(w, h);
}
static inline int psu_display_pair(unsigned int w, unsigned int h)
{
    return (!w && !h) || (w >= 1280 && h >= 720 && w <= 7680 && h <= 4320 &&
                          (psu_rounded_widescreen(w, h) || psu_uniform_fit_display(w, h)));
}
static inline int psu_ui_scaled_display(unsigned int w, unsigned int h)
{
    return (w > 1280 && h > 720 && psu_rounded_widescreen(w, h)) || psu_uniform_fit_display(w, h);
}
#endif
