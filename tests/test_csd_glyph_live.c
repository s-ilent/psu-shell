#define _GNU_SOURCE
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
#include <sys/mman.h>
typedef unsigned u32;
typedef unsigned char u8;
#include "../modules/highfps/csd_glyph.h"
#define B_U32(a) (*(u32*)(uintptr_t)(a))
#define PSU_B_ROOT 0x20000000u
#define PSU_B_TICK 0x20000004u
#define PSU_VA_557209 0x557209u
#define PSU_VA_4B874E 0x4b874eu
/* Exact snapshot layout and index function used by the replay owner. */
#include "../modules/highfps/font_replay.h"
static BFontSnapshot b_font;
static BCSAnchors bcsa_ordinary;
static u32 b_armed = 1, b_failed, b_owner = 1, b_active, b_frame = 1, b_tick = 4, b_root = 3, b_generation = 2,
           render_generation = 2, b_slot = 1, b_font_status = 1;
static u32 bcsg_linked, bcsg_reject, bcsg_quads, bcsg_no_delta, glyph_outer = PSU_VA_557209,
                                                                glyph_enqueue = PSU_VA_4B874E;
static u32 thread(void)
{
    return 1;
}
static u32 (*b_thread_id)(void) = thread;
static int b_pose_readable(u32 a, u32 n)
{
    return a >= 0x20000000u && a <= 0x20004000u && n <= 0x20004000u - a;
}
#include "../modules/highfps/csd_glyph_live.inc"
static u32 *obj = (u32*)(uintptr_t)0x20000100, *p = (u32*)(uintptr_t)0x20000200, *r = (u32*)(uintptr_t)0x20001000,
           *v = (u32*)(uintptr_t)0x20002000;
static void setup(void)
{
    BCSAnchor* a = bcsa_ordinary.item;
    memset(a, 0, sizeof *a);
    bcsa_ordinary.count = 1;
    bcsa_ordinary.overflow = 0;
    b_active = 0;
    b_armed = 1;
    b_failed = 0;
    b_font_status = 1;
    b_font.valid = 1;
    b_frame = 1;
    b_slot = 1;
    render_generation = b_generation = 2;
    B_U32(PSU_B_ROOT) = 3;
    B_U32(PSU_B_TICK) = 4;
    bcsg_frame();
    bcsg_replay_begin();
    a->valid = 1;
    a->frame = 1;
    a->site = 0x557145;
    a->mode = BCSA_DIRECT;
    a->inner = 20;
    a->cast = 30;
    a->position[0] = 320;
    a->position[1] = 240;
    memset(obj, 0, 0x5c);
    obj[18] = (u32)(uintptr_t)r;
    memset(p, 0, 48);
    p[0] = PSU_VA_557209;
    p[6] = bcsd_bits(80);
    p[8] = bcsd_bits(320);
    p[9] = p[11] = bcsd_bits(240);
    p[10] = bcsd_bits(280);
    bcsg_getter_accept(a, (u32)(uintptr_t)(p + 8));
    HOST_CHECK(bcsg_latest == 1);
    memset(r, 0, 60);
    r[0] = bcsd_bits(281);
    r[1] = bcsd_bits(240);
    bcs_glyph_capture(obj, (u32)(uintptr_t)r, p, r[0], r[1]);
    HOST_CHECK(bcsg_links[0].valid);
    b_font.base = (u32)(uintptr_t)r;
    b_font.count = 1;
    memcpy(b_font.records, r, 60);
    b_active = 1;
    B_U32(PSU_B_TICK) = 5;
    float delta[2] = {1, .5f};
    bcsg_candidate_delta(0, delta);
    for (u32 i = 0; i < 20; i++)
        v[i] = bcsd_bits((float)i);
}
int main(void)
{
    HOST_CHECK(mmap((void*)0x20000000, 0x4000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE,
                -1, 0) == (void*)0x20000000);
    unsigned pass = 0, fail = 0;
    u32 before[20];
    for (u32 stride = 3; stride <= 5; stride += 2)
        for (u32 t = 0; t <= 1; t++)
        {
            setup();
            u32 old = bcsg_quads;
            memcpy(before, v, 80);
            bcs_glyph_observe((u32)(uintptr_t)r, v, 4, stride, 1, t ? 31 : 0);
            HOST_CHECK(bcsg_quads == old + 1 && !memcmp(before, v, 80));
            pass++;
        }
    for (u32 f = 0; f < 12; f++)
    {
        setup();
        switch (f)
        {
        case 0:
            b_font_status = 0;
            break;
        case 1:
            b_active = 0;
            break;
        case 2:
            b_frame++;
            break;
        case 3:
            bcsa_ordinary.overflow = 1;
            break;
        case 4:
            r[1] ^= 1;
            break;
        case 5:
            bcsg_replay_begin();
            break;
        case 6:
            render_generation++;
            break;
        case 7:
            B_U32(PSU_B_TICK)++;
            break;
        case 8:
            B_U32(PSU_B_ROOT)++;
            break;
        case 9:
            bcsa_ordinary.item[0].cast++;
            break;
        case 10:
            b_slot++;
            break;
        case 11:
            bcsg_links[0].ptr++;
            break;
        }
        u32 old = bcsg_quads;
        memcpy(before, v, 80);
        bcs_glyph_observe((u32)(uintptr_t)r, v, 4, 5, 1, 31);
        HOST_CHECK(bcsg_quads == old && !memcmp(before, v, 80));
        fail++;
    }
    setup();
    b_active = 0;
    B_U32(PSU_B_TICK) = 4;
    bcs_glyph_capture(obj, (u32)(uintptr_t)r, 0, r[0], r[1]);
    HOST_CHECK(!bcsg_links[0].valid);
    fail++;
    setup();
    b_active = 0;
    B_U32(PSU_B_TICK) = 4;
    bcsg_getter_clear();
    bcs_glyph_capture(obj, (u32)(uintptr_t)r, p, r[0], r[1]);
    HOST_CHECK(!bcsg_links[0].valid);
    fail++;
    printf("%u live glyph candidate mock cases, %u rejects PASS\n", pass, fail);
    return 0;
}
