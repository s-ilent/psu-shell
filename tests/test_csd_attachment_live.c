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
#include "../modules/highfps/csd_attachment.h"
typedef unsigned u32;
static u32 mock_globals[5];
static u32* mock_address(u32 a)
{
    switch (a)
    {
    case 0xa715fc:
        return mock_globals;
    case 0xa71600:
        return mock_globals + 1;
    case 0xa71630:
        return mock_globals + 2;
    case 0xa7160c:
        return mock_globals + 3;
    case 0xa71610:
        return mock_globals + 4;
    default:
        return (u32*)(uintptr_t)a;
    }
}
#define B_U32(a) (*mock_address(a))
#define PSU_B_ROOT 0x20003000u
#define PSU_B_TICK 0x20003004u
static u32 b_armed = 1, b_failed, b_active, b_frame = 1, render_generation = 2, b_generation = 2, b_root = 3,
           b_tick = 4;
static u32 bcsa_pass, bcsa_reject, bcsa_replay_match, bcsa_replay_miss, bcsa_delta_pass, bcsa_unmapped;
static BCSHNode bcsh_input[BCSH_MAX];
static BCSHScene bcsh_stage;
static int b_pose_readable(u32 a, u32 n)
{
    return a >= 0x20000000u && a <= 0x20005000u && n <= 0x20005000u - a;
}
#include "../modules/highfps/csd_attachment_live.inc"
static const u32 cast = 0x20000000, inner = 0x20001000, owner = 0x20002000, sp = 0x20004000, out = 0x20004100;
static u32 saved[9];
static void setup(u32 site)
{
    bcsa_frame();
    b_active = 0;
    B_U32(PSU_B_ROOT) = b_root;
    B_U32(PSU_B_TICK) = b_tick;
    B_U32(0xa715fc) = bcsd_bits(640);
    B_U32(0xa71600) = bcsd_bits(480);
    B_U32(0xa71630) = bcsd_bits(2);
    B_U32(0xa7160c) = B_U32(0xa71610) = 0;
    B_U32(inner + 8) = cast;
    B_U32(inner + 0x14) = bcsd_bits(1);
    B_U32(owner) = 0x8b0000;
    B_U32(owner + 0x90) = 0x20001020;
    memset((void*)(uintptr_t)cast, 0, 0x140);
    B_U32(cast) = B_U32(cast + 16) = bcsd_bits(1);
    B_U32(cast + 8) = bcsd_bits(20);
    B_U32(cast + 20) = bcsd_bits(40);
    B_U32(out) = bcsd_bits(20);
    B_U32(out + 4) = bcsd_bits(20);
    u32 offset = bcsa_cache_offset(site);
    if (offset)
    {
        B_U32(owner + offset) = B_U32(out);
        B_U32(owner + offset + 4) = B_U32(out + 4);
    }
    memset(saved, 0, sizeof saved);
    saved[0] = owner;
    saved[1] = out;
    saved[6] = inner;
    saved[7] = out;
    saved[3] = sp - 4;
    B_U32(sp) = 0x78569e;
    B_U32(sp + 4) = out;
    B_U32(sp + 12) = site;
    B_U32(sp + 16) = out;
    memset(bcsh_input, 0, sizeof bcsh_input);
    memset(&bcsh_stage, 0, sizeof bcsh_stage);
    bcsh_stage.count = 1;
    bcsh_input[0].cast = bcsh_stage.node[0].cast = cast;
    for (u32 i = 0; i < 6; i++)
        bcsh_input[0].geom.native.m[i] = bcsd_value(B_U32(cast + 4 * i));
    bcsh_stage.node[0].geom.derived = bcsh_input[0].geom.native;
    bcsh_stage.node[0].geom.derived.m[2] += 5;
}
int main(void)
{
    HOST_CHECK(mmap((void*)(uintptr_t)cast, 0x5000, PROT_READ | PROT_WRITE,
                MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0) == (void*)(uintptr_t)cast);
    unsigned pass = 0, reject = 0;
    const u32 sites[] = {0x5b3dc0, 0x5c72d1, 0x557145, 0x59cbb7, 0x58a319, 0x56c717};
    for (u32 k = 0; k < 6; k++)
    {
        setup(sites[k]);
        u32 old = bcsa_pass;
        bcsa_getter(92, saved);
        HOST_CHECK(bcsa_open);
        bcsa_getter(93, saved);
        HOST_CHECK(bcsa_pass == old + 1 && bcsa_ordinary.count == 1);
        old = bcsa_delta_pass;
        bcsa_candidate();
        HOST_CHECK(bcsa_delta_pass == old + (k < 3));
        b_active = 1;
        B_U32(PSU_B_TICK) = b_tick + 1;
        old = bcsa_replay_match;
        bcsa_getter(92, saved);
        bcsa_getter(93, saved);
        HOST_CHECK(bcsa_replay_match == old + 1 && bcsa_ordinary.count == 1);
        pass += 2;
        for (u32 f = 0; f < 8; f++)
        {
            setup(sites[k]);
            old = bcsa_pass;
            bcsa_getter(92, saved);
            HOST_CHECK(bcsa_open);
            switch (f)
            {
            case 0:
                B_U32(out) ^= 1;
                break;
            case 1:
                saved[7]++;
                break;
            case 2:
                B_U32(inner + 8)++;
                break;
            case 3:
                B_U32(cast + 8) ^= 1;
                break;
            case 4:
                render_generation++;
                break;
            case 5:
                B_U32(PSU_B_TICK)++;
                break;
            case 6:
                B_U32(PSU_B_ROOT)++;
                break;
            case 7:
                b_failed = 1;
                break;
            }
            bcsa_getter(93, saved);
            HOST_CHECK(bcsa_pass == old && !bcsa_ordinary.count && !bcsa_open);
            render_generation = 2;
            b_failed = 0;
            reject++;
        }
    }
    setup(sites[0]);
    bcsa_getter(92, saved);
    bcsa_getter(93, saved);
    B_U32(owner + 0xcc) ^= 1;
    u32 old = bcsa_delta_pass;
    bcsa_candidate();
    HOST_CHECK(bcsa_delta_pass == old);
    reject++;
    printf("%u live anchor receipt/replay cases, %u rejected lifecycle cases PASS\n", pass, reject);
    return 0;
}
