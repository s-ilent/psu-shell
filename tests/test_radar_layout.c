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
#include "../modules/radar_layout.h"
static unsigned checks;
static void ck(int v)
{
    HOST_CHECK(v);
    ++checks;
}
static void near(float a, float b)
{
    ck(fabsf(a - b) < .006f);
}
int main(void)
{
    const unsigned modes[][2] = {{1280, 720},  {1366, 768},  {1600, 900},  {1920, 1080}, {2560, 1440},
                                 {3840, 2160}, {7680, 4320}, {3440, 1440}, {2560, 1080}, {5120, 1440},
                                 {1920, 1200}, {1280, 960},  {1280, 1024}, {2560, 720},  {1280, 2160}};
    const float offsets[] = {-1, -.4f, 0, .5f, 1};
    for (unsigned i = 0; i < sizeof modes / sizeof modes[0]; i++)
    {
        unsigned w = modes[i][0], h = modes[i][1];
        for (unsigned pct = 50; pct <= 100; pct++)
            for (unsigned large = 0; large < 2; large++)
            {
                UiRadarLayout r;
                ck(ui_radar_layout(&r, w, h, pct, large));
                float s = fminf(w / 1280.0f, h / 720.0f) * pct / 100.0f;
                float ax = large ? .075f : .925f;
                near(r.mask[0], w * ax + ((large ? 111 : 1058) - 1280 * ax) * s);
                near(r.mask[1], h * .075f + ((large ? 107 : 56) - 54) * s);
                near(r.mask[2], (large ? 514 : 124) * s);
                near(r.mask[3], (large ? 176 : 124) * s);
                near(ui_affine_inverse_axis(r.logical.x, r.mask[0]), large ? 111 : 1058);
                near(ui_affine_inverse_axis(r.logical.y, r.mask[1]), large ? 107 : 56);
                float cx = (r.projection[0] + 1) * w / 2, cy = (r.projection[1] + 1) * h / 2;
                near(cx, r.mask[0] + r.mask[2] / 2);
                near(cy, r.mask[1] + r.mask[3] / 2 + (large ? s : 0));
                near(w * r.projection[2] / (4.0f / 3), h * r.projection[3]);
                for (unsigned j = 0; j < 5; j++)
                {
                    float v = offsets[j];
                    float px = (v * r.projection[2] + r.projection[0] + 1) * w / 2;
                    float py = (v * r.projection[3] + r.projection[1] + 1) * h / 2;
                    near(px, ui_affine_forward_axis(r.logical.x, (large ? 368 : 1120) + 320 * v));
                    near(py, ui_affine_forward_axis(r.logical.y, (large ? 196 : 118) + 240 * v));
                    near(px - cx, 320 * v * s);
                    near(py - cy, 240 * v * s);
                }
                ck(r.clear[0] + r.clear[2] <= w && r.clear[1] + r.clear[3] <= h);
                near((float)r.clear[0], roundf(r.mask[0] + (large ? s : -s)));
                near((float)r.clear[1], roundf(r.mask[1] + (large ? s : -s)));
                near((float)r.clear[2], roundf(r.mask[2] + (large ? -s : 3 * s)));
                near((float)r.clear[3], roundf(r.mask[3] + (large ? -s : 3 * s)));
                if (w * 9 == h * 16)
                {
                    float k = pct / 100.0f, pivot = large ? -.85f : .85f;
                    float oldx = large ? -.425f : .75f, oldy = large ? -.45555556f : -.6722222f;
                    near((r.projection[0] - (pivot + (oldx - pivot) * k)) * w / 2, 0);
                    near((r.projection[1] - (-.85f + (oldy + .85f) * k)) * h / 2, 0);
                    near((r.projection[2] - .5f * k) * w / 2, 0);
                    near((r.projection[3] - .6666667f * k) * h / 2, 0);
                }
            }
    }
    UiRadarLayout a, b;
    ck(ui_radar_layout(&a, 3440, 1440, 75, 0));
    b = a;
    ck(!ui_radar_layout(&a, 1279, 720, 100, 0));
    ck(!ui_radar_layout(&a, 1280, 719, 100, 0));
    ck(!ui_radar_layout(&a, 7681, 4320, 100, 0));
    ck(!ui_radar_layout(&a, 7680, 4321, 100, 0));
    ck(!ui_radar_layout(&a, ~0u, ~0u, 100, 0));
    ck(!ui_radar_layout(&a, 1280, 720, 49, 0));
    ck(!ui_radar_layout(&a, 1280, 720, 101, 0));
    ck(!ui_radar_layout(&a, 1280, 720, 100, 2));
    ck(!ui_radar_layout(NULL, 1280, 720, 100, 0));
    ck(memcmp(&a, &b, sizeof a) == 0);
    printf("PASS: %u radar layout, projection, inverse, clear and legacy parity checks\n", checks);
}
