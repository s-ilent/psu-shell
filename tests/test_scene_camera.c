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
#include "../core/scene_camera.h"
static u32 bits(float v)
{
    union
    {
        u32 u;
        float f;
    } x;
    x.f = v;
    return x.u;
}
static float flt(u32 v)
{
    union
    {
        u32 u;
        float f;
    } x;
    x.u = v;
    return x.f;
}
static unsigned checks;
#define CK(x)                                                                                                          \
    do                                                                                                                 \
    {                                                                                                                  \
        HOST_CHECK(x);                                                                                                     \
        checks++;                                                                                                      \
    } while (0)
int main(void)
{
    static const u32 modes[][2] = {{640, 480},   {1280, 720},  {1366, 768}, {1920, 1080}, {1920, 1200}, {2560, 1080},
                                   {3440, 1440}, {5120, 1440}, {7680, 720}, {7680, 4320}, {1280, 800}};
    static const float variations[] = {.5f, .75f, 1, 1.25f, 2};
    for (unsigned r = 0; r < sizeof modes / sizeof modes[0]; r++)
        for (u32 wide = 0; wide < 2; wide++)
            for (unsigned v = 0; v < 5; v++)
                for (u32 angle = 1024; angle <= 31744; angle += 1024)
                    for (u32 pct = 75; pct <= 150; pct++)
                    {
                        u32 w = modes[r][0], h = modes[r][1], src[12], before[12], dst[12];
                        float base = wide ? 16.f / 9.f : 4.f / 3.f;
                        for (unsigned i = 0; i < 12; i++)
                            src[i] = 0x11223344u + i;
                        src[1] = angle;
                        src[2] = bits(base * variations[v]);
                        src[3] = bits(1);
                        src[4] = bits(30000);
                        memcpy(before, src, sizeof src);
                        memset(dst, 0xa5, sizeof dst);
                        float expected = flt(src[2]) * ((float)w / (float)h) / base;
                        int result = scene_projection_adjust(dst, src, w, h, wide, pct, 1);
                        CK(!memcmp(src, before, sizeof src));
                        u32 next = (angle * pct + 50) / 100;
                        if (next > 29127 && next > angle)
                            next = angle > 29127 ? angle : 29127;
                        if (expected > 16 || expected < .125f)
                        {
                            CK(!result);
                            continue;
                        }
                        CK(result == (next != angle || expected != flt(src[2])));
                        if (!result)
                            continue;
                        CK(dst[1] == next);
                        CK(flt(dst[2]) == expected);
                        for (unsigned i = 0; i < 12; i++)
                            if (i != 1 && i != 2)
                                CK(dst[i] == src[i]);
                        double c = 1 / tan(next * 3.141592653589793 / 65536.0);
                        float p[16] = {0}, sn, cs;
                        p[0] = (float)(c / expected);
                        p[5] = (float)c;
                        CK(scene_projection_cone(p, &sn, &cs));
                        double corner = 1 / sqrt(1 + 1.0 / ((double)p[0] * p[0]) + 1.0 / ((double)p[5] * p[5]));
                        CK(cs <= corner + 1e-6 && cs >= 0);
                        CK(fabs(sn * sn + cs * cs - 1) < 2e-6);
                        CK(fabs((w * (double)p[0]) / (h * (double)p[5]) - 1.0 / variations[v]) < 2e-6);
                    }
    u32 src[12] = {0}, dst[12];
    src[1] = 8192;
    src[2] = bits(16.f / 9.f);
    src[3] = bits(1);
    src[4] = bits(100);
    CK(!scene_projection_adjust(dst, src, 1920, 1080, 1, 100, 0));
    CK(scene_projection_adjust(dst, src, 1920, 1080, 1, 120, 0) && dst[1] == 9830 && dst[2] == src[2]);
    CK(!scene_projection_adjust(dst, src, 1920, 1080, 1, 74, 1));
    CK(!scene_projection_adjust(dst, src, 1920, 1080, 1, 151, 1));
    CK(!scene_projection_adjust(dst, src, 0, 1080, 1, 120, 1));
    src[2] = 0x7fc00000;
    CK(!scene_projection_adjust(dst, src, 1920, 1080, 1, 120, 1));
    float p[16] = {0}, sn = 7, cs = 8;
    CK(!scene_projection_cone(p, &sn, &cs) && sn == 7 && cs == 8);
    printf("PASS: %u camera parameter, aspect, FOV and cone checks\n", checks);
}
