#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <stdio.h>
#include <string.h>
#include <math.h>
typedef unsigned int u32;
#define PSU_RADAR_CAMERA_WRAPPER_VTABLE 0x8acb94
#define PSU_RADAR_CAMERA_CORE_VTABLE 0x8acb9c
#include "../core/ui_scale.h"
#include "policy.inc"
static unsigned checks, calls;
static u32 *expected_core, expected_dirty;
static float expected[4];
static void ck(int x)
{
    HOST_CHECK(x);
    checks++;
}
static void rebuild(u32* c)
{
    ck(c == expected_core);
    ck(c[0x130 / 4] == expected_dirty);
    ck(!memcmp(c + 0x120 / 4, expected, sizeof expected));
    if (expected_dirty & 1)
        c[0x10 / 4] = 0x12345678;
    memcpy(c + 0x90 / 4, c + 0x120 / 4, sizeof expected);
    c[0x130 / 4] = 0;
    calls++;
}
static void init(u32* c, u32 large, u32 pct, u32 dirty)
{
    memset(c, 0, 0x140);
    c[0] = PSU_RADAR_CAMERA_CORE_VTABLE;
    radar_projection_value(large, pct, (float*)(c + 0x120 / 4));
    c[0x130 / 4] = dirty;
    c[0x90 / 4] = 0xdeadbeef;
    c[0x10 / 4] = 0xcafef00d;
}
int main(void)
{
    u32 owner[] = {PSU_RADAR_CAMERA_WRAPPER_VTABLE, 0, 0, 7}, other[] = {PSU_RADAR_CAMERA_WRAPPER_VTABLE, 0, 0, 7},
        c[0x140 / 4], before[0x140 / 4];
    const u32 res[][2] = {{1281, 721},  {1366, 768},  {1601, 901},  {3841, 2161}, {1600, 900},
                          {1920, 1080}, {2560, 1440}, {3840, 2160}, {7680, 4320}};
    expected_core = c;
    unsigned transitions = 0;
    for (u32 r = 0; r < sizeof res / sizeof res[0]; r++)
        for (u32 large = 0; large < 2; large++)
            for (u32 old = 50; old <= 100; old++)
                for (u32 next = 50; next <= 100; next++)
                    for (u32 dirty = 0; dirty < 4; dirty++)
                    {
                        u32 w = res[r][0], h = res[r][1], flags = large ? 5 : 1, prev = calls;
                        init(c, large, old, dirty);
                        memcpy(before, c, sizeof c);
                        ui_scale_percent = next;
                        radar_projection_value(large, next, expected);
                        expected_dirty = dirty | 2;
                        int publish = old != next || (dirty & 2) != 0;
                        ck(radar_commit_projection(w, h, 28, 1, flags, large, owner, owner, c, rebuild) == publish);
                        transitions++;
                        if (!publish)
                        {
                            ck(calls == prev);
                            ck(!memcmp(c, before, sizeof c));
                            continue;
                        }
                        ck(calls == prev + 1 && c[0x130 / 4] == 0);
                        ck(!memcmp(c + 0x90 / 4, expected, sizeof expected));
                        ck(c[0x10 / 4] == ((dirty & 1) ? 0x12345678u : 0xcafef00du));
                        if (next == 100)
                        {
                            const float native_small[] = {.75f, -.6722222f, .5f, .6666667f},
                                        native_large[] = {-.425f, -.45555556f, .5f, .6666667f};
                            ck(!memcmp(c + 0x120 / 4, large ? native_large : native_small, sizeof expected));
                        }
                        memcpy(before, c, sizeof c);
                        ck(!radar_commit_projection(w, h, 28, 1, flags, large, owner, owner, c, rebuild));
                        ck(calls == prev + 1 && !memcmp(c, before, sizeof c));
                    }
    /* Mode change with scale unchanged at 100%, and ordinary view-only updates. */
    for (u32 mode = 23; mode <= 28; mode++)
        for (u32 large = 0; large < 2; large++)
        {
            ui_scale_percent = 100;
            init(c, large, 100, 3);
            radar_projection_value(large ^ 1, 100, (float*)(c + 0x90 / 4));
            radar_projection_value(large, 100, expected);
            expected_dirty = 3;
            u32 prev = calls;
            ck(radar_commit_projection(3840, 2160, mode, 1, large ? 5 : 1, large, owner, owner, c, rebuild));
            ck(calls == prev + 1);
            ck(!memcmp(c + 0x90 / 4, expected, sizeof expected));
            c[0x130 / 4] = 1;
            memcpy(before, c, sizeof c);
            ck(!radar_commit_projection(3840, 2160, mode, 1, large ? 5 : 1, large, owner, owner, c, rebuild));
            ck(!memcmp(c, before, sizeof c));
        }
    /* Dirty bit 2 is not permission to touch an unknown camera or preset. */
    for (u32 bad = 0; bad < 21; bad++)
    {
        u32 w = 3840, h = 2160, mode = 28, flags = 1, large = 0, safe = 1, *p = c, *o = owner, *reg = owner;
        void (*fn)(u32*) = rebuild;
        ui_scale_percent = 100;
        owner[0] = PSU_RADAR_CAMERA_WRAPPER_VTABLE;
        owner[3] = 7;
        init(c, 0, 100, 2);
        switch (bad)
        {
        case 0:
            o = 0;
            break;
        case 1:
            reg = other;
            break;
        case 2:
            reg = 0;
            break;
        case 3:
            owner[0]++;
            break;
        case 4:
            owner[3] = 6;
            break;
        case 5:
            p = 0;
            break;
        case 6:
            c[0]++;
            break;
        case 7:
            fn = 0;
            break;
        case 8:
            c[0x130 / 4] = 6;
            break;
        case 9:
            c[0x130 / 4] = 0x80000002;
            break;
        case 10:
            c[0x120 / 4] = 0x7fc00000;
            break;
        case 11:
            w = 7681;
            h = 1440;
            break;
        case 12:
            mode = 22;
            break;
        case 13:
            safe = 0;
            break;
        case 14:
            flags = 5;
            break;
        case 15:
            large = 2;
            break;
        case 16:
            w = 1280;
            h = 720;
            break;
        case 17:
            flags = 0;
            break;
        case 18:
            ui_scale_percent = 49;
            break;
        case 19:
            ui_scale_percent = 101;
            break;
        case 20:
            radar_projection_value(1, 100, (float*)(c + 0x120 / 4));
            break;
        }
        memcpy(before, c, sizeof c);
        u32 prev = calls;
        ck(!radar_commit_projection(w, h, mode, safe, flags, large, o, reg, p, fn));
        ck(calls == prev && !memcmp(c, before, sizeof c));
    }
    printf("PASS: %u ordered transitions; %u assertions; %u publications\n", transitions, checks, calls);
}
