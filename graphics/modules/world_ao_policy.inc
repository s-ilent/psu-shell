#ifndef PSU_WORLD_AO_POLICY_INC
#define PSU_WORLD_AO_POLICY_INC
/* Replay receiver classes; world and character budgets are independent. */
enum
{
    RP_LIT = 0,
    RP_CHARACTER = 1,
    RP_WORLD_COLOUR = 2,
    RP_WORLD_TEXTURE = 3,
    RP_WORLD_TWO_STAGE = 4,
    RP_WORLD_FIXED_COLOUR = 5,
    RP_WORLD_FIXED_TEXTURE = 6,
    RP_WORLD_FIXED_TWO_STAGE = 7,
    RP_NATIVE_N = 8,
    RP_NATIVE_T1N = 9,
    RP_BAKED_C1T0,
    RP_BAKED_C2T0,
    RP_BAKED_C1T1,
    RP_BAKED_C2T1,
    RP_BAKED_C1T2,
    RP_BAKED_DESERT,
    RP_BAKED_C2T2,
    RP_BAKED_T1,
    RP_BAKED_CALLBACK,
    RP_BAKED_CALLBACK_DESERT,
    RP_BAKED_C2T1ADD,
    RP_KIND_COUNT
};
#define RP_CHARACTER_MAX 256u
#define RP_WORLD_MAX 512u
#define RP_MAX (RP_CHARACTER_MAX + RP_WORLD_MAX)
static int rp_native_normal(unsigned kind)
{
    return kind == RP_NATIVE_N || kind == RP_NATIVE_T1N;
}
static int rp_native_baked(unsigned kind)
{
    return kind >= RP_BAKED_C1T0 && kind < RP_KIND_COUNT;
}
static int rp_native_material(unsigned kind)
{
    return rp_native_normal(kind) || rp_native_baked(kind);
}
/* Native shader-manager slot order, not archive name sorting. */
static unsigned rp_native_kind(unsigned slot, int desert)
{
    switch (slot)
    {
    case 2:
        return RP_BAKED_C1T0;
    case 3:
        return RP_BAKED_C2T0;
    case 4:
        return RP_BAKED_C1T1;
    case 5:
        return RP_BAKED_C2T1;
    case 6:
        return RP_BAKED_C1T2;
    case 7:
        return RP_BAKED_DESERT;
    case 8:
        return RP_BAKED_C2T2;
    case 9:
        return RP_NATIVE_N;
    case 10:
        return RP_NATIVE_T1N;
    case 11:
        return RP_BAKED_T1;
    case 12:
        return desert ? RP_BAKED_CALLBACK_DESERT : RP_BAKED_CALLBACK;
    case 13:
        return RP_BAKED_C2T1ADD;
    default:
        return RP_KIND_COUNT;
    }
}
/* Only diffuse textures must be immutable through the opaque boundary.
 * The native shadow sampler is a separate, already-rendered RT. */
static unsigned rp_diffuse_textures(unsigned kind)
{
    switch (kind)
    {
    case RP_WORLD_COLOUR:
    case RP_WORLD_FIXED_COLOUR:
    case RP_NATIVE_N:
    case RP_BAKED_C1T0:
    case RP_BAKED_C2T0:
        return 0;
    case RP_WORLD_TEXTURE:
    case RP_WORLD_FIXED_TEXTURE:
    case RP_NATIVE_T1N:
    case RP_BAKED_C1T1:
    case RP_BAKED_C2T1:
    case RP_BAKED_T1:
    case RP_BAKED_CALLBACK:
    case RP_BAKED_C2T1ADD:
        return 1;
    case RP_WORLD_TWO_STAGE:
    case RP_WORLD_FIXED_TWO_STAGE:
    case RP_BAKED_C1T2:
    case RP_BAKED_DESERT:
    case RP_BAKED_C2T2:
    case RP_BAKED_CALLBACK_DESERT:
        return 2;
    default:
        return 3;
    }
}
static int rp_world_colour(unsigned kind)
{
    return kind >= RP_WORLD_COLOUR && kind <= RP_WORLD_FIXED_TWO_STAGE;
}
static int rp_partition_admit(unsigned total, unsigned world_count, unsigned is_world, unsigned kind)
{
    if (total >= RP_MAX || world_count > total || world_count > RP_WORLD_MAX || kind >= RP_KIND_COUNT ||
        (!is_world && rp_world_colour(kind)))
        return 0;
    return is_world ? world_count < RP_WORLD_MAX : total - world_count < RP_CHARACTER_MAX;
}
static int rp_world_needs_scene(unsigned kind)
{
    return kind >= RP_WORLD_COLOUR && kind <= RP_WORLD_TWO_STAGE;
}
static unsigned rp_world_kind(unsigned textured, unsigned two, unsigned fixed)
{
    return (two ? RP_WORLD_TWO_STAGE : textured ? RP_WORLD_TEXTURE : RP_WORLD_COLOUR) + (fixed ? 3u : 0u);
}
#endif
