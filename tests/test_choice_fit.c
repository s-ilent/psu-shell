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
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t u32;
#define PSU_VA_8B85F4 0x8b85f4
#define PSU_SCRIPT_SELECT_CSD_VTABLE 0x8b85e8
#include "../core/ui_scale.h"
#include "geometry.inc"
#include "owner.inc"
static unsigned checks;
static void ck(int x)
{
    HOST_CHECK(x);
    checks++;
}
static void near(float a, float b)
{
    ck(fabsf(a - b) < .02f);
}
static u32 bits(float f)
{
    u32 x;
    memcpy(&x, &f, 4);
    return x;
}
int main(void)
{
    const u32 dims[][2] = {{1296, 729},  {1600, 900},  {1920, 1080}, {2560, 1440},
                           {3840, 2160}, {7680, 4320}, {16384, 9216},
                           {1280, 800}, {1920, 1200}, {2560, 1080}, {3440, 1440},
                           {5120, 1440}, {7680, 720}, {1280, 1280}, {3840, 2161}, {1366, 768}};
    const float widths[] = {1, 64, 228, 400, 640}, heights[] = {1, 18, 84, 240, 480};
    u32 obj[0x118 / 4] = {0}, before[0x118 / 4];
    obj[0] = PSU_VA_8B85F4;
    obj[0x88 / 4] = PSU_SCRIPT_SELECT_CSD_VTABLE;
    obj[0xa4 / 4] = 0x18;
    obj[0x90 / 4] = 1;
    for (unsigned r = 0; r < sizeof dims / sizeof dims[0]; r++)
        for (unsigned wi = 0; wi < 5; wi++)
            for (unsigned hi = 0; hi < 5; hi++)
                for (unsigned i = 0; i <= 10; i++)
                    for (unsigned j = 0; j <= 10; j++)
                    {
                        u32 w = dims[r][0], h = dims[r][1];
                        float ww = widths[wi], hh = heights[hi], x = (w - ww) * (i / 10.f), y = (h - hh) * (j / 10.f);
                        float sx = w / 1280.f, sy = h / 720.f;
                        if (psu_uniform_fit_display(w, h))
                            sx = sy = fminf(sx, sy);
                        obj[0x38 / 4] = bits(x);
                        obj[0x3c / 4] = bits(y);
                        obj[0x40 / 4] = bits(ww);
                        obj[0x44 / 4] = bits(hh);
                        memcpy(before, obj, sizeof obj);
                        OwnerTransform full, t;
                        ui_scale_percent = 100;
                        ck(choice_transform(obj, w, h, &full) && full.kind == 28);
                        for (unsigned pct = 50; pct <= 100; pct++)
                        {
                            float ax, ay, bx, by, ux, uy, k = pct / 100.f;
                            ui_scale_percent = pct;
                            ck(choice_transform(obj, w, h, &t) && t.kind == 28);
                            ck(t.dx == full.dx && t.dy == full.dy);
                            ck(owner_map_point(&t, w, h, x, y, &ax, &ay));
                            ck(owner_map_point(&t, w, h, x + ww, y + hh, &bx, &by));
                            ck(ax >= -.02f && ay >= -.02f && bx <= w + .02f && by <= h + .02f);
                            near(bx - ax, ww * sx * k);
                            near(by - ay, hh * sy * k);
                            ck(owner_unmap_point(&t, w, h, bx, by, &ux, &uy));
                            near(ux, x + ww);
                            near(uy, y + hh);
                            if (x + ww * sx <= w)
                                near(ax, x);
                            if (y + hh * sy <= h)
                                near(ay, y);
                            if (pct == 100)
                            {
                                near(ax, fminf(x, w - ww * sx));
                                near(ay, fminf(y, h - hh * sy));
                            }
                        }
                        ck(!memcmp(obj, before, sizeof obj));
                    }
    OwnerTransform t;
    float x, y;
    ui_scale_percent = 100;
    obj[0x38 / 4] = bits(3420);
    obj[0x3c / 4] = bits(1282);
    obj[0x40 / 4] = bits(228);
    obj[0x44 / 4] = bits(84);
    ck(choice_transform(obj, 3840, 2160, &t));
    ck(owner_map_point(&t, 3840, 2160, 3420, 1282, &x, &y));
    near(x, 3156);
    near(y, 1282);
    obj[0x88 / 4] = 0;
    ck(choice_transform(obj, 3840, 2160, &t));
    ck(owner_map_point(&t, 3840, 2160, 3534, 1324, &x, &y));
    near(x, 3534);
    near(y, 1324);
    obj[0x88 / 4] = PSU_SCRIPT_SELECT_CSD_VTABLE;
    ck(!choice_transform(obj, 1280, 1600, &t));
    ck(!choice_transform(obj, 1280, 720, &t));
    ck(!choice_transform(NULL, 3840, 2160, &t));
    obj[0x38 / 4] = bits(NAN);
    ck(!choice_transform(obj, 3840, 2160, &t));
    printf("%u selector edge, extent, inverse, live-scale and guard checks PASS\n", checks);
}
