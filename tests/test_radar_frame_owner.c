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
#include <stdint.h>
#include <string.h>
typedef uint32_t u32;
#define WIN
#define PSU_RADAR_MANAGER_VTABLE 0x8bb5ec
#define PSU_RADAR_MANAGER_FRAME 0x88
#define PSU_RADAR_MANAGER_FLAGS 0x94
#include "helpers.inc"
static unsigned checks, calls, fail_first, fail_second;
static u32 seen[2][6];
static const u32* ptr[2];
static void* expected_device;
static void ck(int v)
{
    HOST_CHECK(v);
    ++checks;
}
static long mock(void* device, const u32* v)
{
    HOST_CHECK(device == expected_device && calls < 2);
    ptr[calls] = v;
    memcpy(seen[calls], v, sizeof seen[calls]);
    return (long)(int32_t)(calls++ ? fail_second : fail_first);
}
int main(void)
{
    u32 m[0x98 / 4] = {0}, orig[6] = {17, 19, 20, 22, 0x3e800000, 0x3f400000}, v[6], i = 1;
    expected_device = &i;
    for (u32 flags = 0; flags < 256; flags++)
        for (u32 candidate = 0; candidate < 4; candidate++)
            for (u32 published = 0; published < 4; published++)
                for (u32 owned = 0; owned < 4; owned++)
                    for (u32 vt = 0; vt < 2; vt++)
                    {
                        m[0] = vt ? PSU_RADAR_MANAGER_VTABLE : 0;
                        m[0x88 / 4] = owned;
                        m[0x94 / 4] = flags;
                        u32 mode = flags & 5;
                        ck(radar_frame_mode(m, candidate, published) ==
                           (vt && candidate && candidate == published && candidate == owned && (mode == 1 || mode == 5)
                                ? mode
                                : 0));
                    }
    ck(!radar_frame_mode(0, 1, 1));
    const u32 dim[][2] = {{1280, 720}, {1366, 768}, {1920, 1080}, {3840, 2160}, {7680, 4320}};
    const u32 failures[] = {0, 0x8876086c, 0x88760868, 0x80004005};
    for (unsigned j = 0; j < sizeof dim / sizeof dim[0]; j++)
    {
        u32 w = dim[j][0], h = dim[j][1];
        for (u32 dx = 0; dx < 4; dx++)
            for (u32 dy = 0; dy < 4; dy++)
                for (u32 ww = 0; ww < 6; ww++)
                    for (u32 hh = 0; hh < 6; hh++)
                    {
                        const u32 rect[] = {w - 2 + dx, h - 2 + dy, ww, hh, 0, 0};
                        int valid = (uint64_t)rect[0] + ww <= w && (uint64_t)rect[1] + hh <= h && ww && hh;
                        ck(radar_viewport_bounds(w, h, rect) == valid);
                        for (unsigned f = 0; f < 4; f++)
                            for (unsigned g = 0; g < 4; g++)
                            {
                                calls = 0;
                                fail_first = failures[f];
                                fail_second = failures[g];
                                memcpy(v, rect, sizeof v);
                                long got = radar_submit_viewport(expected_device, orig, v, w, h, mock);
                                int retry = valid && f == 1;
                                ck(calls == (unsigned)(1 + retry));
                                ck((u32)got == (retry ? fail_second : fail_first));
                                ck(ptr[0] == (valid ? v : orig));
                                ck(seen[0][4] == orig[4] && seen[0][5] == orig[5]);
                                if (valid)
                                    ck(!memcmp(seen[0], rect, 4 * sizeof(u32)));
                                else
                                    ck(!memcmp(v, rect, sizeof v));
                                if (retry)
                                    ck(ptr[1] == orig && !memcmp(seen[1], orig, sizeof orig));
                            }
                    }
        u32 huge[] = {0, 0, 0xffffffff, 0xffffffff};
        ck(!radar_viewport_bounds(w, h, huge));
        huge[0] = 0xffffffff;
        huge[1] = 0xffffffff;
        huge[2] = 2;
        huge[3] = 2;
        ck(!radar_viewport_bounds(w, h, huge));
    }
    ck(!radar_viewport_bounds(0, 0, orig));
    ck(!radar_viewport_bounds(1280, 720, 0));
    printf("PASS: %u owner, integer viewport and native fallback assertions\n", checks);
}
