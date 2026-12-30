/* Verified native settings consumers. No INI writes, native function calls,
 * allocations or object traversal. The cached scene threshold is changed only
 * if it still equals its native tier's exact derived value. */
#ifndef GP_NATIVE_PTR
static volatile u32* gp_native_ptr(u32 va, int write)
{
    return b_pose_access(va, 4, write) ? (volatile u32*)va : 0;
}
#define GP_NATIVE_PTR(va, write) gp_native_ptr(va, write)
#endif
static u32 gp_native_root(void)
{
    volatile u32 *state = GP_NATIVE_PTR(0xd532f8u, 0), *transition = GP_NATIVE_PTR(0xd53320u, 0),
                 *root = GP_NATIVE_PTR(0xd61c60u, 0);
    return state && transition && root && *state == 5u && !*transition ? *root : 0;
}
static u32 gp_scene_distance_bits(u32 tier)
{
    static const u32 bits[] = {0x44834000u, 0x449f6000u, 0x44bb8000u}; /* 1050,1275,1500 */
    return tier < 3 ? bits[tier] : 0;
}
static u32 gp_native_distance(u32 action, unsigned* tier, u32 apply, u32 value)
{
    volatile u32 *slot, *threshold = 0;
    u32 old;
    if (!gp_native_root() || (action != GL_NATIVE_SCENE && action != GL_NATIVE_OBJECT))
        return 0;
    /* The live writer knows only the stock cached scene thresholds. */
    if (action == GL_NATIVE_SCENE && graphics_distance_scale != 100)
        return 0;
    slot = GP_NATIVE_PTR(action == GL_NATIVE_SCENE ? 0x9a3b04u : 0x9a3b08u, 1);
    if (!slot || (old = *slot) > 2)
        return 0;
    if (action == GL_NATIVE_SCENE)
    {
        threshold = GP_NATIVE_PTR(0x96d018u, 1);
        if (!threshold || *threshold != gp_scene_distance_bits(old))
            return 0;
    }
    if (tier)
        *tier = old;
    if (apply)
    {
        if (value > 2)
            return 0;
        if (threshold)
            *threshold = gp_scene_distance_bits(value);
        *slot = value;
    }
    return 1;
}
