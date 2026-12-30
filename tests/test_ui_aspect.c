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
typedef unsigned int u32;
#include "geometry.inc"
#include "radar.inc"
static unsigned checks;
static void ck(int b)
{
    HOST_CHECK(b);
    ++checks;
}
static void near(float a, float b)
{
    ck(fabsf(a - b) < .012f);
}
static void exact(float a, float b)
{
    ck(!memcmp(&a, &b, sizeof a));
}
static void test_mode(u32 w, u32 h)
{
    int fit = psu_uniform_fit_display(w, h);
    ck(psu_display_pair(w, h));
    for (unsigned pct = 50; pct <= 100; pct++)
    {
        ui_scale_percent = pct;
        float s = ui_affine_fit_scale(w, h, pct);
        float sx = ui_display_axis_scale(w, h, 1280), sy = ui_display_axis_scale(w, h, 720);
        if (fit)
            exact(sx, sy);
        for (unsigned j = 0; j < 7; j++)
        {
            const float fractions[] = {0, .075f, .5f, .925f, 1, -.2f, 1.2f};
            float f = fractions[j], ax = w * f, ay = h * f, dx = ui_display_anchor_fraction(w, h, 1280, f),
                  dy = ui_display_anchor_fraction(w, h, 720, f);
            for (int i = -4; i <= 4; i++)
            {
                float off = 18.0f * i, x = ax + off, y = ay + off;
                float X = ui_display_axis_map(x, dx, w, h, 1280), Y = ui_display_axis_map(y, dy, w, h, 720);
                if (fit)
                {
                    near(X, ax + off * s);
                    near(Y, ay + off * s);
                    near(X - ax, Y - ay);
                }
                else
                {
                    exact(X, ui_axis_map(x, dx, w, 1280));
                    exact(Y, ui_axis_map(y, dy, h, 720));
                }
                near(ui_display_axis_inverse(X, dx, w, h, 1280), x);
                near(ui_display_axis_inverse(Y, dy, w, h, 720), y);
            }
        }
        /* Actual copied raw/CSD records preserve payload and source. */
        for (unsigned kind = 1; kind <= 31; kind++)
            for (unsigned stride = 3; stride <= 5; stride += 2)
            {
                union
                {
                    u32 u[20];
                    float f[20];
                } src, dst, before;
                memset(&src, 0x6b, sizeof src);
                for (unsigned i = 0; i < 4; i++)
                {
                    src.f[i * stride] = w * .5f + i * 18;
                    src.f[i * stride + 1] = h * .5f + i * 18;
                }
                before = src;
                ui_copy_submission(dst.u, src.u, 4, stride, kind, ui_display_anchor_fraction(w, h, 1280, .5f),
                                   ui_display_anchor_fraction(w, h, 720, .5f), w, h);
                ck(!memcmp(&src, &before, sizeof src));
                for (unsigned i = 0; i < 4; i++)
                {
                    near(dst.f[i * stride],
                         ui_display_submission_axis(kind, src.f[i * stride],
                                                    ui_display_anchor_fraction(w, h, 1280, .5f), w, h, 1280));
                    near(dst.f[i * stride + 1],
                         ui_display_submission_axis(kind, src.f[i * stride + 1],
                                                    ui_display_anchor_fraction(w, h, 720, .5f), w, h, 720));
                    for (unsigned j = 2; j < stride; j++)
                        ck(dst.u[i * stride + j] == src.u[i * stride + j]);
                }
            }
        for (unsigned large = 0; large < 2; large++)
        {
            float f = large ? .075f : .925f, dx = (w - 1280.0f) * f, dy = (h - 720.0f) * .075f;
            float in[] = {dx + (large ? 111 : 1058), dy + (large ? 107 : 56), large ? 514 : 124, large ? 176 : 124},
                  out[4], p[4];
            u32 clear[4];
            ck(large ? radar_large_rect(w, h, 1, in, out) : radar_map_rect(w, h, 1, in, out));
            ck(large ? radar_large_clear(w, h, out, clear) : radar_clear_rect(w, h, out, clear));
            radar_projection_value(large, 100, p);
            int changed = radar_rescale_projection(w, h, 28, 1, large, p);
            ck(changed == (fit || pct != 100));
            near((p[0] + 1) * w * .5f, out[0] + out[2] * .5f);
            near((p[1] + 1) * h * .5f, out[1] + out[3] * .5f + (large ? sy : 0));
            if (fit)
            {
                near(out[2], in[2] * s);
                near(out[3], in[3] * s);
                near(w * p[2] / (4.0f / 3), h * p[3]);
            }
            ck(clear[0] + clear[2] <= w && clear[1] + clear[3] <= h);
            ck(!radar_rescale_projection(w, h, 28, 1, large, p));
            float before[4];
            memcpy(before, p, sizeof p);
            p[0] += .005f;
            ck(!radar_rescale_projection(w, h, 28, 1, large, p));
            memcpy(p, before, sizeof p);
            for (unsigned next = 50; next <= 100; next++)
            {
                ui_scale_percent = next;
                float expected[4];
                radar_projection_for_display(w, h, 1, large, next, expected);
                radar_rescale_projection(w, h, 28, 1, large, p);
                ck(radar_projection_equal(p, expected));
            }
            ui_scale_percent = pct;
        }
        if (fit)
        {
            /* Safe-off native right/top opening: no (48,18) reference
               margin. Camera aspect is 1, not the safe-on 4/3. */
            float in[] = {w - 174.0f, 38.0f, 124, 124}, out[4], p[4];
            u32 clear[4];
            ck(radar_map_rect(w, h, 0, in, out));
            ck(radar_clear_rect(w, h, out, clear));
            radar_projection_value(0, 100, p);
            ck(radar_rescale_projection(w, h, 28, 0, 0, p));
            near(out[0], w - 174.0f * s);
            near(out[1], 38.0f * s);
            near((p[0] + 1) * w * .5f, out[0] + out[2] * .5f);
            near((p[1] + 1) * h * .5f, out[1] + out[3] * .5f);
            near(w * p[2], h * p[3]);
            ck(!radar_rescale_projection(w, h, 28, 0, 0, p));
            for (unsigned next = 50; next <= 100; next++)
            {
                ui_scale_percent = next;
                float expected[4];
                radar_projection_for_display(w, h, 0, 0, next, expected);
                radar_rescale_projection(w, h, 28, 0, 0, p);
                ck(radar_projection_equal(p, expected));
            }
            radar_projection_value(1, 100, p);
            ck(!radar_rescale_projection(w, h, 28, 0, 1, p));
            ui_scale_percent = pct;
        }
    }
}
int main(void)
{
    const u32 modes[][2] = {{1366, 768},  {1920, 1080}, {3840, 2160}, {7680, 4320}, {1600, 1200}, {1920, 1200},
                            {2560, 1080}, {3440, 1440}, {5120, 1440}, {3840, 1600}, {2560, 2048}, {7680, 2160},
                            {1281, 721},  {1281, 1281}, {2560, 720},  {3440, 720},  {7680, 720},  {1280, 800},
                            {1280, 900},  {1280, 1080}, {1280, 1280}};
    for (unsigned i = 0; i < sizeof modes / sizeof modes[0]; i++)
        test_mode(modes[i][0], modes[i][1]);
    ck(psu_display_pair(0, 0) && psu_display_pair(1280, 720));
    ck(!psu_display_pair(1280, 960) && psu_display_pair(2560, 720) && !psu_display_pair(0, 1080) &&
       !psu_display_pair(1920, 2560) && !psu_display_pair(7681, 2160));
    printf("PASS: %u shared fit, legacy parity, vertex payload and radar transition checks\n", checks);
}
