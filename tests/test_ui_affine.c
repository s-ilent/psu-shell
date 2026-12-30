#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "../core/ui_scale.h"

static unsigned checks;
static void near(float a, float b)
{
    HOST_CHECK(fabsf(a - b) <= 0.008f);
    ++checks;
}
static void exact(float a, float b)
{
    HOST_CHECK(memcmp(&a, &b, sizeof a) == 0);
    ++checks;
}
static float old_map(float p, float d, float e, float r)
{
    float old = (p - d) * (e / r), anchor;
    if (ui_scale_percent == 100 || e <= r)
        return old;
    anchor = d * e / (e - r);
    return anchor + (old - anchor) * ui_scale_factor();
}
static float old_inverse(float p, float d, float e, float r)
{
    float anchor;
    if (ui_scale_percent == 100 || e <= r)
        return p * r / e + d;
    anchor = d * e / (e - r);
    return (anchor + (p - anchor) / ui_scale_factor()) * r / e + d;
}
int main(void)
{
    const unsigned raster[][2] = {{1280, 720},  {1366, 768},  {1920, 1080}, {2560, 1440}, {3840, 2160},
                                  {7680, 4320}, {3440, 1440}, {2560, 1080}, {5120, 1440}, {1920, 1200},
                                  {1280, 960},  {1280, 1024}, {2560, 720},  {1280, 2160}};
    const float fractions[] = {0.0f, .075f, .5f, .925f, 1.0f, -.2f, 1.2f};
    const float offsets[] = {-640, -100, -1, 0, 1, 100, 640};
    for (unsigned i = 0; i < sizeof raster / sizeof raster[0]; ++i)
    {
        unsigned w = raster[i][0], h = raster[i][1];
        for (unsigned pct = 50; pct <= 100; ++pct)
        {
            ui_scale_percent = pct;
            for (unsigned j = 0; j < sizeof fractions / sizeof fractions[0]; ++j)
            {
                float f = fractions[j], ax = w * f, ay = h * f;
                for (unsigned mode = 0; mode < 2; ++mode)
                {
                    UiAffine a;
                    float sx = mode ? 1280 * f : ax, sy = mode ? 720 * f : ay;
                    HOST_CHECK(ui_affine_make(&a, w, h, pct, sx, sy, ax, ay));
                    ++checks;
                    exact(a.x.scale, a.y.scale);
                    near(a.x.scale, fminf(w / 1280.0f, h / 720.0f) * pct / 100.0f);
                    near(ui_affine_forward_axis(a.x, sx), ax);
                    near(ui_affine_forward_axis(a.y, sy), ay);
                    for (unsigned k = 0; k < sizeof offsets / sizeof offsets[0]; ++k)
                    {
                        float d = offsets[k], x = ui_affine_forward_axis(a.x, sx + d),
                              y = ui_affine_forward_axis(a.y, sy + d);
                        near(x - ax, y - ay);
                        near(ui_affine_inverse_axis(a.x, x), sx + d);
                        near(ui_affine_inverse_axis(a.y, y), sy + d);
                        near(ui_affine_forward_axis(a.x, sx + d + 18) - x, 18 * a.x.scale);
                        near(ui_affine_forward_axis(a.y, sy + d + 18) - y, 18 * a.y.scale);
                    }
                }
                /* Existing scalar path, including rounded and reference axes,
                   retains its exact operation order; no new mode is enabled. */
                float dx = (w - 1280.0f) * f, dy = (h - 720.0f) * f;
                for (unsigned k = 0; k < sizeof offsets / sizeof offsets[0]; ++k)
                {
                    float x = ax + offsets[k], y = ay + offsets[k];
                    exact(ui_axis_map(x, dx, w, 1280), old_map(x, dx, w, 1280));
                    exact(ui_axis_map(y, dy, h, 720), old_map(y, dy, h, 720));
                    exact(ui_axis_inverse(x, dx, w, 1280), old_inverse(x, dx, w, 1280));
                    exact(ui_axis_inverse(y, dy, h, 720), old_inverse(y, dy, h, 720));
                }
            }
        }
    }
    UiAffine a, b;
    HOST_CHECK(ui_affine_make(&a, 3440, 1440, 100, 0, 0, 0, 0));
    b = a;
    HOST_CHECK(!ui_affine_make(&a, 1279, 720, 100, 0, 0, 0, 0));
    HOST_CHECK(!ui_affine_make(&a, 1280, 719, 100, 0, 0, 0, 0));
    HOST_CHECK(!ui_affine_make(&a, 7681, 4320, 100, 0, 0, 0, 0));
    HOST_CHECK(!ui_affine_make(&a, 7680, 4321, 100, 0, 0, 0, 0));
    HOST_CHECK(!ui_affine_make(&a, ~0u, ~0u, 100, 0, 0, 0, 0));
    HOST_CHECK(!ui_affine_make(&a, 1280, 720, 49, 0, 0, 0, 0));
    HOST_CHECK(!ui_affine_make(&a, 1280, 720, 101, 0, 0, 0, 0));
    HOST_CHECK(!ui_affine_make(&a, 1280, 720, 100, NAN, 0, 0, 0));
    HOST_CHECK(!ui_affine_make(&a, 1280, 720, 100, 0, INFINITY, 0, 0));
    HOST_CHECK(!ui_affine_make(&a, 1280, 720, 100, 0, 0, -INFINITY, 0));
    HOST_CHECK(!ui_affine_make(&a, 1280, 720, 100, 0, 0, 0, NAN));
    HOST_CHECK(!ui_affine_make(NULL, 1280, 720, 100, 0, 0, 0, 0));
    HOST_CHECK(memcmp(&a, &b, sizeof a) == 0);
    exact(ui_axis_scale(1440, 720), 2.0f);
    printf("PASS: %u arithmetic/parity checks plus 12 rejected constructors and unchanged output\n", checks);
}
