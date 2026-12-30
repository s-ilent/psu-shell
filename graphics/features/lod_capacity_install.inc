/* Extend the native heap allocation, retaining its allocator and lifetime.
 * No separate ownership, detours, or live layout changes. */
static int prepare_lod_capacity(u32 capacity)
{
    static const struct
    {
        u32 site, length, offset, width, value;
        u8 sig[16];
    } sites[] = {
#define LC_SITE(a, n, o, w, v, ...) {a, n, o, w, v, {__VA_ARGS__}},
#include "../profiles/aoti_lod_capacity.inc"
#undef LC_SITE
    };
    u32 i;
    if (capacity == 100)
        return 1;
    if (capacity != 120)
        return 0;
    /* Guard the native allocation/reset/swap/consumer topology too. */
    if (!check_call(0x4f2b0bu, 0x762820u) || !check_call(0x4f2b2cu, 0x4f2b70u) || !check_call(0x4f2c05u, 0x4f2a40u) ||
        !check_call(0x4f2c10u, 0x4f2a40u) || !check_call(0x4f2e85u, 0x4f2a40u) || !check_call(0x4f2e98u, 0x541e00u) ||
        !check_call(0x4770d7u, 0x4f32c0u))
        return 0;
    for (i = 0; i < COUNT(sites); ++i)
        if (!match(sites[i].site, sites[i].sig, sites[i].length))
            return 0;
    for (i = 0; i < COUNT(sites); ++i)
    {
        u8 b[4];
        encode_u32(b, sites[i].value);
        if (!stage_patch(sites[i].site + sites[i].offset, b, sites[i].width))
            return 0;
    }
    return 1;
}
