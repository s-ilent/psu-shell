#include <stdint.h>
#include <stdio.h>
#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <string.h>
#include <math.h>
typedef uint32_t u32;
typedef struct
{
    float x, y, z, rhw;
    u32 colour;
    float u, v;
} FSVertex;
#include "font_sdf_outline.inc"
static int near(float a, float b)
{
    return fabsf(a - b) < .005f;
}
static void quad(FSVertex* q, u32 cell, float u0, float v0, float u1, float v1, float sx, float sy)
{
    for (u32 i = 0; i < 4; i++)
    {
        float u = i & 1 ? u1 : u0, v = i & 2 ? v1 : v0;
        q[i] = (FSVertex){
            100 + (i & 1 ? (u1 + 1 - u0) * sx : 0), 80 + (i & 2 ? (v1 + 1 - v0) * sy : 0), .7f, 1, 0xc0806040u,
            ((cell % 12) * 20 + u) / 256,           ((cell / 12) * 20 + v) / 256};
    }
}
int main(void)
{
    const float scales[] = {.125f, .25f, .75f, 1, 2.25f, 4, 12};
    FSVertex q[4], out[4], orig[4];
    u32 n = 0;
    for (u32 cell = 0; cell < 144; cell++)
        for (u32 w = 4; w <= 16; w++)
            for (u32 s = 0; s < sizeof(scales) / sizeof(scales[0]); s++)
                for (u32 small = 0; small < 2; small++)
                {
                    float sx = scales[s], sy = sx * .875f;
                    for (u32 crop = 0; crop < 5; crop++)
                    {
                        float a = crop == 1 ? 1 : 0, b = crop == 2 ? 2 : 0, c, d, gsx = sx, gsy = sy;
                        if (!crop)
                        {
                            /* Native size>=18 ends at (w-1,15); native size<18
                               (the normal 16 px UI text) adds one texel on both
                               axes and one pixel to both geometric extents. */
                            c = w - 1 + small;
                            d = 15 + small;
                            if (small)
                            {
                                gsx = (w * sx + 1) / (w + 1);
                                gsy = (16 * sy + 1) / 17;
                            }
                        }
                        else
                        {
                            c = w - 1 + small - (crop == 3 ? 2 : 0);
                            d = 15 + small - (crop == 4 ? 3 : 0);
                        }
                        quad(q, cell, a, b, c, d, gsx, gsy);
                        memcpy(orig, q, sizeof q);
                        HOST_CHECK(fs_outline_quad(q, out, cell, w));
                        HOST_CHECK(!memcmp(orig, q, sizeof q));
                        n += 2;
                        for (u32 i = 0; i < 4; i++)
                        {
                            float u = crop ? (i & 1 ? c + 1 : a) : (i & 1 ? 22 : -6),
                                  v = crop ? (i & 2 ? d + 1 : b) : (i & 2 ? 22 : -6);
                            HOST_CHECK(near(out[i].x, 100 + (u - a) * gsx) && near(out[i].y, 80 + (v - b) * gsy));
                            HOST_CHECK(near(out[i].u * 2048, (cell % 12) * 112 + (u + 6) * 4) &&
                                   near(out[i].v * 2048, (cell / 12) * 112 + (v + 6) * 4));
                            HOST_CHECK(out[i].z == q[i].z && out[i].rhw == q[i].rhw && out[i].colour == q[i].colour);
                            if (crop)
                                HOST_CHECK(out[i].x == q[i].x && out[i].y == q[i].y);
                            n += 3 + (crop != 0);
                        }
                    }
                }
    for (u32 i = 0; i < 12; i++)
    {
        quad(q, 0, 0, 0, 15, 15, 1, 1);
        u32 cell = 0, w = 16;
        switch (i)
        {
        case 0:
            q[0].u = NAN;
            break;
        case 1:
            q[0].x = INFINITY;
            break;
        case 2:
            q[0].rhw = .5f;
            break;
        case 3:
            q[0].colour++;
            break;
        case 4:
            q[0].z += .1f;
            break;
        case 5:
            q[0].x += 1;
            break;
        case 6:
            q[0].u += .01f;
            break;
        case 7:
            q[0] = q[1];
            break;
        case 8:
            cell = 144;
            break;
        case 9:
            w = 17;
            break;
        case 10:
            w = 0;
            break;
        case 11:
            q[1].u = q[3].u = 17.f / 256;
            break;
        }
        memset(out, 0xab, sizeof out);
        memcpy(orig, out, sizeof out);
        HOST_CHECK(!fs_outline_quad(q, out, cell, w) && !memcmp(orig, out, sizeof out));
        n++;
    }
    printf("%u padded vector glyph, clipping, UV and guard checks PASS\n", n);
}
