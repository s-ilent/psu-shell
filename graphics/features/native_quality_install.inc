/* Restart-only native quality controls. Owned by prepare_graphics; no new
   detours, no shared constant edits, and no changes to the native drawing resource allocation. */
#include "../profiles/aoti_native_quality.inc"
#include "lod_capacity_install.inc"
static const u32 nq_values[4][4] = {{0x3f800000u, 0x3f59999au, 0x3f333333u, 0x44bb8000u},
                                    {0x3fa00000u, 0x3f880000u, 0x3f600000u, 0x44ea6000u},
                                    {0x3fc00000u, 0x3fa33334u, 0x3f866666u, 0x450ca000u},
                                    {0x40000000u, 0x3fd9999au, 0x3fb33333u, 0x453b8000u}};
static int prepare_native_detail(u32 distance, u32 dof)
{
    u32 i, index = distance == 100 ? 0 : distance == 125 ? 1 : distance == 150 ? 2 : distance == 200 ? 3 : 4;
    if (index >= 4 || (dof != 100 && dof != 125 && dof != 150))
        return 0;
    if (distance != 100)
    {
        for (i = 0; i < COUNT(nq_distance_guards); i++)
            if (!match(nq_distance_guards[i].site, nq_distance_guards[i].sig, nq_distance_guards[i].length))
                return 0;
        if (!check_u32(0x909994u, nq_values[0][0]) || !check_u32(0x909aa4u, nq_values[0][1]) ||
            !check_u32(0x9099b0u, nq_values[0][2]) || !check_u32(0x909a8cu, nq_values[0][3]))
            return 0;
        for (i = 0; i < COUNT(nq_distance_sites); i++)
        {
            u8 bytes[4];
            u32 v = nq_distance_sites[i].index;
            u32 replacement =
                nq_distance_sites[i].immediate ? nq_values[index][v] : (u32)(unsigned long long)&nq_values[index][v];
            encode_u32(bytes, replacement);
            if (!match(nq_distance_sites[i].site, nq_distance_sites[i].sig, nq_distance_sites[i].length) ||
                !stage_patch(nq_distance_sites[i].site + nq_distance_sites[i].operand, bytes, 4))
                return 0;
        }
    }
    if (dof != 100)
    {
        /* Only the High branch; Medium/Low and all unrelated 1.0 uses stay stock. */
        static const u8 routine[] = {0x8b, 0x40, 0x0c, 0x83, 0xe8, 0x00, 0x74, 0x11, 0x48,
                                     0x74, 0x07, 0xd9, 0x05, 0x94, 0x99, 0x90, 0x00, 0xc3};
        static const u8 store[] = {0xd9, 0x1d, 0xe4, 0xa8, 0x96, 0x00};
        static const u8 consumer[] = {0xdb, 0x47, 0x08, 0xd8, 0x0d, 0xe4, 0xa8, 0x96, 0x00};
        u8 bytes[4];
        encode_u32(bytes, (u32)(unsigned long long)&nq_values[dof == 125 ? 1 : 2][0]);
        if (!match(0x49af50u, routine, COUNT(routine)) || !check_call(0x49b30eu, 0x49af50u) ||
            !match(0x49b39cu, store, COUNT(store)) || !match(0x49d9a7u, consumer, COUNT(consumer)) ||
            !stage_patch(0x49af5du, bytes, 4))
            return 0;
    }
    return 1;
}
static int prepare_native_lod(u32 high, u32 low, u32 capacity)
{
    if ((capacity != 100 && capacity != 120) || (high != 0 && high != 72 && high != 80 && high != 88) ||
        (low != 0 && low != 36 && low != 48 && low != 64))
        return 0;
    if (high)
    {
        /* Keep the original 96-entry resource and 100-record list capacities.
           A preset explicitly replaces LODBUF with 96-high, never over-reserving. */
        static const u8 high_read[] = {0x8b, 0xb0, 0xcc, 0x06, 0, 0};
        static const u8 buffer_read[] = {0x8b, 0x90, 0xd4, 0x06, 0, 0, 0x03, 0xd6, 0x8b, 0xc2};
        static const u8 clamp[] = {0x83, 0xf9, 0x40, 0x7e, 0x05, 0xb9, 0x40, 0, 0, 0};
        static const u8 total[] = {0x8d, 0x14, 0x01, 0x83, 0xfa, 0x64, 0x76, 0x07, 0xb8, 0x64, 0, 0, 0, 0x2b, 0xc1};
        static const u8 insert[] = {0x83, 0xf9, 0x64, 0x89, 0x54, 0x24, 0x08, 0x8d, 0x90, 0xfc, 0x07, 0,    0,    0x56,
                                    0x89, 0x54, 0x24, 0x14, 0x73, 0x0f, 0x8d, 0x14, 0x89, 0x41, 0x8d, 0x54, 0x90, 0x04};
        static const u8 alloc_cap[] = {0x83, 0xf8, 0x60, 0x7e, 0x05, 0xb8, 0x60, 0, 0, 0};
        static const u8 extra_cap[] = {0x8b, 0x4e, 0x24, 0x03, 0xc8, 0x83, 0xf9, 0x60, 0x0f, 0x8f, 0x92, 0, 0, 0};
        u8 a[6] = {0xbe, 0, 0, 0, 0, 0x90}, b[6] = {0xba, 0, 0, 0, 0, 0x90}, c[10];
        u32 i;
        for (i = 0; i < COUNT(clamp); ++i)
            c[i] = clamp[i];
        encode_u32(a + 1, high);
        encode_u32(b + 1, 96 - high);
        c[2] = (u8)high;
        encode_u32(c + 6, high);
        if (!check_call(0x4770a2u, 0x758530u) || !match(0x4770a7u, high_read, COUNT(high_read)) ||
            !check_call(0x4770b8u, 0x758530u) || !match(0x4770bdu, buffer_read, COUNT(buffer_read)) ||
            !check_call(0x4770c7u, 0x542500u) || !check_call(0x4770ceu, 0x5424d0u) ||
            !check_call(0x4770d7u, 0x4f32c0u) || !match(0x4f32ccu, clamp, COUNT(clamp)) ||
            !match(0x4f32deu, total, COUNT(total)) || !match(0x4f306bu, insert, COUNT(insert)) ||
            !match(0x5424eau, alloc_cap, COUNT(alloc_cap)) || !match(0x46d888u, alloc_cap, COUNT(alloc_cap)) ||
            !match(0x5421c3u, extra_cap, COUNT(extra_cap)) || !stage_patch(0x4770a7u, a, 6) ||
            !stage_patch(0x4770bdu, b, 6) || !stage_patch(0x4f32ccu, c, 10))
            return 0;
    }
    if (low)
    {
        /* Override only EDI (LOD1). Keep LOD0, LODBUF, the reserve/allocator,
           and the original combined limit of 100 in 4f32c0. */
        static const u8 read[] = {0x8b, 0xb8, 0xd0, 0x06, 0, 0};
        static const u8 high_read[] = {0x8b, 0xb0, 0xcc, 0x06, 0, 0};
        static const u8 buffer_read[] = {0x8b, 0x90, 0xd4, 0x06, 0, 0, 0x03, 0xd6};
        static const u8 args[] = {0x8b, 0xc7, 0x8b, 0xce};
        static const u8 limit[] = {0x8d, 0x14, 0x01, 0x83, 0xfa, 0x64, 0x76, 0x07, 0xb8, 0x64, 0, 0, 0, 0x2b, 0xc1};
        u8 bytes[6] = {0xbf, 0, 0, 0, 0, 0x90};
        encode_u32(bytes + 1, low);
        if (!match(0x4770a7u, high_read, COUNT(high_read)) || !check_call(0x4770adu, 0x758530u) ||
            !match(0x4770b2u, read, COUNT(read)) || !match(0x4770bdu, buffer_read, COUNT(buffer_read)) ||
            !match(0x4770d3u, args, COUNT(args)) || !check_call(0x4770d7u, 0x4f32c0u) ||
            !match(0x4f32deu, limit, COUNT(limit)) || !stage_patch(0x4770b2u, bytes, 6))
            return 0;
    }
    return prepare_lod_capacity(capacity);
}
