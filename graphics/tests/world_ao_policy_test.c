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
#include "world_ao_policy.inc"
int main(void)
{
    unsigned total, w, kind, world, cases = 0;
    for (total = 0; total <= RP_MAX + 1; total++)
        for (w = 0; w <= RP_WORLD_MAX + 1; w++)
            for (kind = 0; kind <= RP_KIND_COUNT; kind++)
                for (world = 0; world < 2; world++)
                {
                    int expect = total < RP_MAX && w <= total && w <= RP_WORLD_MAX && kind < RP_KIND_COUNT &&
                                 (world || kind < RP_WORLD_COLOUR || kind >= RP_NATIVE_N) &&
                                 (world ? w < RP_WORLD_MAX : total - w < RP_CHARACTER_MAX);
                    HOST_CHECK(rp_partition_admit(total, w, world, kind) == expect);
                    cases++;
                }
    HOST_CHECK(rp_world_kind(0, 0, 0) == RP_WORLD_COLOUR && rp_world_kind(1, 0, 0) == RP_WORLD_TEXTURE &&
           rp_world_kind(1, 1, 0) == RP_WORLD_TWO_STAGE);
    HOST_CHECK(rp_world_kind(0, 0, 1) == RP_WORLD_FIXED_COLOUR && rp_world_kind(1, 0, 1) == RP_WORLD_FIXED_TEXTURE &&
           rp_world_kind(1, 1, 1) == RP_WORLD_FIXED_TWO_STAGE);
    for (kind = 0; kind < RP_KIND_COUNT; kind++)
        HOST_CHECK(rp_world_needs_scene(kind) == (kind >= 2 && kind <= 4));
    HOST_CHECK(rp_partition_admit(512, 512, 0, RP_CHARACTER));
    HOST_CHECK(!rp_partition_admit(512, 512, 1, RP_WORLD_TEXTURE));
    HOST_CHECK(rp_partition_admit(512, 512, 0, RP_NATIVE_N));
    HOST_CHECK(rp_partition_admit(0, 0, 1, RP_NATIVE_T1N));
    HOST_CHECK(rp_native_normal(RP_NATIVE_N) && rp_native_normal(RP_NATIVE_T1N));
    {
        const unsigned kinds[] = {RP_BAKED_C1T0, RP_BAKED_C2T0,   RP_BAKED_C1T1,     RP_BAKED_C2T1,
                                  RP_BAKED_C1T2, RP_BAKED_DESERT, RP_BAKED_C2T2,     RP_NATIVE_N,
                                  RP_NATIVE_T1N, RP_BAKED_T1,     RP_BAKED_CALLBACK, RP_BAKED_C2T1ADD};
        for (unsigned i = 0; i < 12; i++)
            HOST_CHECK(rp_native_kind(i + 2, 0) == kinds[i]);
        HOST_CHECK(rp_native_kind(12, 1) == RP_BAKED_CALLBACK_DESERT);
        for (unsigned i = 0; i < 32; i++)
            if (i < 2 || i > 13)
                HOST_CHECK(rp_native_kind(i, 0) == RP_KIND_COUNT);
        const unsigned counts[] = {3, 3, 0, 1, 2, 0, 1, 2, 0, 1, 0, 0, 1, 1, 2, 2, 2, 1, 1, 2, 1};
        HOST_CHECK(sizeof counts / sizeof counts[0] == RP_KIND_COUNT);
        for (unsigned i = 0; i < RP_KIND_COUNT; i++)
            HOST_CHECK(rp_diffuse_textures(i) == counts[i]);
        for (unsigned i = RP_NATIVE_N; i < RP_KIND_COUNT; i++)
            HOST_CHECK(rp_native_material(i) && !rp_world_needs_scene(i) && rp_partition_admit(0, 0, 1, i) &&
                   rp_partition_admit(0, 0, 0, i));
    }
    printf("%u replay receiver admission cases PASS\n", cases);
    return 0;
}
