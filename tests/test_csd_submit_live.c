/* Execute the actual selector using fixed low-address mock native storage.
   This is not an execution of the original Windows renderer. */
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
#include "../modules/highfps/csd_submit.h"
typedef unsigned u32;
static u32 mock_globals[5];
static u32* mock_address(u32 a)
{
    switch (a)
    {
    case 0xa715b4:
        return mock_globals;
    case 0xa715f0:
        return mock_globals + 1;
    case 0x85a8f0:
        return mock_globals + 2;
    case 0x85a8fc:
        return mock_globals + 3;
    case 0x9affd0:
        return mock_globals + 4;
    default:
        return (u32*)(uintptr_t)a;
    }
}
#define B_U32(a) (*mock_address(a))
#define PSU_B_ROOT 0x20003000u
#define PSU_B_TICK 0x20003004u
static BCSReceipts bcs_receipts;
static BCSHNode bcsh_input[BCSH_MAX];
static BCSHScene bcsh_stage;
static u32 b_armed = 1, b_failed, b_active, b_frame = 1, render_generation = 2, bcsv_applied, bcsv_reject;
static int b_pose_readable(u32 a, u32 n)
{
    return a >= 0x20000000u && a <= 0x20004000u && n <= 0x20004000u - a;
}
static void bcsh_read_derived(u32 a, BCSDerived* d)
{
    for (unsigned i = 0; i < 6; i++)
        d->m[i] = bcsd_value(B_U32(a + i * 4));
    d->tint = B_U32(a + 0x24);
}
#include "../modules/highfps/csd_submit_live.inc"
static void map(u32 a, unsigned bytes)
{
    HOST_CHECK(mmap((void*)(uintptr_t)a, bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE,
                -1, 0) == (void*)(uintptr_t)a);
}
static u32 cast = 0x20000000, draw = 0x20001000, table = 0x20002000;
static u32 saved[9], before[9];
static void setup(u32 id)
{
    u32 stride = id == 89 ? 12 : 20, step = stride / 4, count = id <= 89 ? 1 : 2, index = count - 1,
        source = draw + index * stride * 4;
    bcsv_frame();
    HOST_CHECK(bcsv_enter());
    bcsv_enabled = 1;
    memset(&bcsh_stage, 0, sizeof bcsh_stage);
    memset(bcsh_input, 0, sizeof bcsh_input);
    memset(saved, 0, sizeof saved);
    bcs_receipts.root = 3;
    bcs_receipts.tick = 4;
    B_U32(PSU_B_ROOT) = 3;
    B_U32(PSU_B_TICK) = 4 + (b_active != 0);
    B_U32(0xa715b4) = 0xa715f0;
    B_U32(0xa715f0) = 0x85a8dc;
    B_U32(0x85a8f0) = B_U32(0x85a8fc) = 0x785650;
    B_U32(0x9affd0) = id == 89 || id == 91 ? 1 : 2;
    bcsh_stage.count = 1;
    bcsh_stage.frame = b_frame;
    bcsh_stage.generation = render_generation;
    BCSHNode* n = bcsh_input;
    BCSGeometry* g = &bcsh_stage.node[0].geom;
    n->cast = bcsh_stage.node[0].cast = cast;
    n->geom.count = g->count = count;
    n->geom.stride = g->stride = stride;
    n->geom.draw = (const u32*)(uintptr_t)draw;
    n->geom.native.tint = g->derived.tint = B_U32(cast + 0x24) = 0xffffffffu;
    B_U32(cast + 0x84) = count;
    B_U32(cast + 0x8c) = draw;
    B_U32(cast + 0x90) = stride == 20 ? table : 0;
    B_U32(table + index * 4) = id == 91 ? 0xffffffff : 0;
    for (u32 i = 0; i < 4; i++)
        n->words[8 + i] = 0x01020304 + i;
    for (u32 i = 0; i < count * 4; i++)
        for (u32 j = 0; j < step; j++)
        {
            u32 k = i * step + j;
            B_U32(draw + k * 4) = g->words[k] = j == 2 ? n->words[8 + i % 4] : k;
            if (j == 2)
                g->words[k] ^= 0x10000;
        }
    saved[7] = 0xa715f0;
    saved[5] = 0x85a8dc;
    saved[3] = 0x20003100;
    if (id <= 89)
        saved[1] = cast;
    else
    {
        saved[0] = cast;
        saved[1] = index * 80;
        saved[2] = index;
    }
    if (id == 91)
    {
        u32 original = source;
        source = saved[3] + 4 + 0x18;
        for (u32 i = 0; i < 4; i++)
            for (u32 j = 0; j < 3; j++)
                B_U32(source + (i * 3 + j) * 4) = B_U32(original + (i * 5 + j) * 4);
    }
    saved[6] = source;
}
int main(void)
{
    unsigned pass = 0, reject = 0;
    map(0x20000000, 0x4000);
    for (b_active = 0; b_active < 2; b_active++)
        for (u32 id = 88; id <= 91; id++)
        {
            setup(id);
            memcpy(before, saved, sizeof saved);
            unsigned old = bcsv_applied;
            bcsv_vertex(id, saved);
            HOST_CHECK(bcsv_applied == old + 1 && saved[6] == (u32)(uintptr_t)bcsv_scratch);
            for (u32 i = 0; i < 9; i++)
                if (i != 6)
                    HOST_CHECK(saved[i] == before[i]);
            bcsv_leave();
            HOST_CHECK(!bcsv_enabled && !bcsh_stage.count && !bcsv_depth);
            pass++;
            for (u32 fault = 0; fault < 8; fault++)
            {
                setup(id);
                if (fault == 0)
                    saved[7]++;
                if (fault == 1)
                    saved[5]++;
                if (fault == 2)
                    B_U32(0x9affd0) = 99;
                if (fault == 3)
                    saved[6] += 4;
                if (fault == 4)
                    B_U32(cast + 0x84)++;
                if (fault == 5)
                    B_U32(0x85a8fc) = 0;
                if (fault == 6)
                    B_U32(PSU_B_TICK)++;
                if (fault == 7)
                    HOST_CHECK(!bcsv_enter());
                memcpy(before, saved, sizeof saved);
                old = bcsv_applied;
                bcsv_vertex(id, saved);
                HOST_CHECK(!memcmp(saved, before, sizeof saved) && bcsv_applied == old);
                bcsv_leave();
                reject++;
            }
        }
    printf("%u CSD live route mock substitutions, %u rejected route/scope cases PASS\n", pass, reject);
    return 0;
}
