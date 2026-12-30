#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t u32;
#define COUNT(a) (sizeof(a) / sizeof((a)[0]))
#include "../core/ui_scale.h"
#include "geometry.inc"
#include "sites.inc"
#include "site.inc"
static u32 checks, rng = 0x761b00u;
static u32 next(void)
{
    rng = rng * 1664525u + 1013904223u;
    return rng;
}
static u32 bits(float f)
{
    union
    {
        float f;
        u32 u;
    } v;
    v.f = f;
    return v.u;
}
static void ck(int b)
{
    HOST_CHECK(b);
    checks++;
}
static u32 old_index(const u32* sites, u32 n, u32 k)
{
    u32 i;
    for (i = 0; i < n; i++)
        if (sites[i] == k)
            break;
    return i;
}
static void test_sites(const u32* sites, u32 n)
{
    ck(ui_sites_sorted(sites, n));
    for (u32 k = 0x400000; k < 0x800000; k++)
        ck(ui_site_index(sites, n, k) == old_index(sites, n, k));
    for (u32 i = 0; i < n; i++)
        ck(ui_site_index(sites, n, sites[i]) == i);
    ck(ui_site_index(sites, n, 0) == n);
    ck(ui_site_index(sites, n, UINT32_MAX) == n);
}
static void old_copy(u32* dst, const u32* src, u32 count, u32 stride, u32 transform, float dx, float dy, float w,
                     float h)
{
    union
    {
        u32 u;
        float f;
    } x, y;
    for (u32 i = 0; i < count; i++)
    {
        for (u32 j = 0; j < stride; j++)
            dst[i * stride + j] = src[i * stride + j];
        x.u = src[i * stride];
        y.u = src[i * stride + 1];
        dst[i * stride] = bits(ui_submission_axis(transform, x.f, dx, w, 1280.0f));
        dst[i * stride + 1] = bits(ui_submission_axis(transform, y.f, dy, h, 720.0f));
    }
}
#define WORDS (16384 * 5 + 2)
static u32 src[WORDS], snapshot[WORDS], old[WORDS], actual[WORDS];
int main(void)
{
    test_sites(raw_sites, COUNT(raw_sites));
    test_sites(root_sites, COUNT(root_sites));
    u32 unsorted[] = {1, 3, 2}, duplicate[] = {1, 1}, single[] = {1};
    ck(!ui_sites_sorted(unsorted, 3));
    ck(!ui_sites_sorted(duplicate, 2));
    ck(ui_sites_sorted(single, 1));
    ck(ui_site_index(single, 1, 1) == 0);
    ck(ui_site_index(single, 1, 0) == 1);
    ck(ui_site_index(NULL, 0, 1) == 0);
    const u32 rasters[][2] = {{1280, 720},  {1366, 768},  {1600, 900},  {1920, 1080},
                              {2560, 1440}, {3840, 2160}, {7680, 4320}, {1280, 960}};
    const u32 counts[] = {0, 1, 4, 8, 9, 17, 31, 64};
    const float rebase[] = {0, 48, -64, 192, 640};
    const u32 coords[] = {0, 0x80000000, 1, 0x80000001, 0x3f800000, 0xbf800000, 0x7f7fffff, 0xff7fffff};
    u32 cases = 0;
    for (u32 r = 0; r < COUNT(rasters); r++)
        for (u32 pct = 50; pct <= 100; pct++)
            for (u32 mode = 1; mode <= 31; mode++)
                for (u32 stride = 3; stride <= 5; stride += 2)
                {
                    ui_scale_percent = pct;
                    u32 count = counts[(mode + pct + r) % COUNT(counts)], n = count * stride + 2;
                    float dx = rebase[(mode + r) % COUNT(rebase)], dy = rebase[(mode + pct) % COUNT(rebase)];
                    for (u32 i = 0; i < n; i++)
                        src[i] = next();
                    for (u32 i = 0; i < count; i++)
                    {
                        src[1 + i * stride] = i < COUNT(coords) ? coords[i] : bits((float)(int32_t)next() / 65536.f);
                        src[2 + i * stride] =
                            i < COUNT(coords) ? coords[COUNT(coords) - 1 - i] : bits((float)(int32_t)next() / 65536.f);
                    }
                    memcpy(snapshot, src, n * 4);
                    memset(old, 0xa5, n * 4);
                    memset(actual, 0xa5, n * 4);
                    old_copy(old + 1, src + 1, count, stride, mode, dx, dy, rasters[r][0], rasters[r][1]);
                    ui_copy_submission(actual + 1, src + 1, count, stride, mode, dx, dy, rasters[r][0], rasters[r][1]);
                    ck(!memcmp(old, actual, n * 4));
                    ck(!memcmp(src, snapshot, n * 4));
                    ck(actual[0] == 0xa5a5a5a5 && actual[n - 1] == 0xa5a5a5a5);
                    cases++;
                }
    /* Maximum supported batch; preserve arbitrary non-coordinate payloads. */
    ui_scale_percent = 75;
    for (u32 stride = 3; stride <= 5; stride += 2)
    {
        u32 n = 16384 * stride + 2;
        for (u32 i = 0; i < n; i++)
            src[i] = next();
        for (u32 i = 0; i < 16384; i++)
        {
            src[1 + i * stride] = bits((float)i / 4);
            src[2 + i * stride] = bits((float)i / 8);
        }
        memcpy(snapshot, src, n * 4);
        memset(old, 0xa5, n * 4);
        memset(actual, 0xa5, n * 4);
        old_copy(old + 1, src + 1, 16384, stride, 13, 0, 0, 3840, 2160);
        ui_copy_submission(actual + 1, src + 1, 16384, stride, 13, 0, 0, 3840, 2160);
        ck(!memcmp(old, actual, n * 4));
        ck(!memcmp(src, snapshot, n * 4));
        ck(actual[0] == 0xa5a5a5a5 && actual[n - 1] == 0xa5a5a5a5);
        cases++;
    }
    printf("PASS: %u checks, %u bitwise vertex-copy cases; %zu raw and %zu root sites\n", checks, cases,
           COUNT(raw_sites), COUNT(root_sites));
    return 0;
}
