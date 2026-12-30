/* Tail geometry is generated in the same pre-scale coordinate domain as
   the bubble body. Inverse-map the physical speaker position before the
   native subtraction. Preserve the native animation and length cap. */
#if WORLD_DIALOGUE
static int tail_class(u32 vt)
{
    return vt == PSU_VA_8B91E4 || vt == PSU_VA_8B9384 || vt == PSU_VA_8B94A4 || vt == PSU_VA_8B96EC;
}
static int dialogue_tail_target(const u32* obj, u32 w, u32 h, float* x, float* y)
{
    union
    {
        u32 u;
        float f;
    } px, py, cx, cy, ax, ay;
    float bx, by;
    OwnerTransform t;
    if (!obj || !tail_class(obj[0]) || (obj[PSU_BUBBLE_FLAGS_OFFSET / 4] & 0xa))
        return 0;
    px.u = obj[PSU_BUBBLE_PROJECTED_X_OFFSET / 4];
    py.u = obj[PSU_BUBBLE_PROJECTED_Y_OFFSET / 4];
    cx.u = obj[PSU_BUBBLE_LAYOUT_X_OFFSET / 4];
    cy.u = obj[PSU_BUBBLE_LAYOUT_Y_OFFSET / 4];
    ax.u = obj[PSU_BUBBLE_SMOOTH_X_OFFSET / 4];
    ay.u = obj[PSU_BUBBLE_SMOOTH_Y_OFFSET / 4];
    if (choose_dialogue_anchor(w, h, obj[PSU_BUBBLE_KIND_OFFSET / 4], obj[PSU_BUBBLE_FLAGS_OFFSET / 4], px.f, py.f,
                               cx.f, cy.f, ax.f, ay.f, &bx, &by) != 2)
        return 0;
    if (!physical_anchor_transform(&t, 11, w, h, bx, by))
        return 0;
    return owner_unmap_point(&t, w, h, px.f, py.f, x, y);
}
/* Native ABI: subtract(dst, projected, base), not (dst, base, projected).
   All three verified call sites pass owner+E0 as argument TWO. Keep the
   vector subtraction itself native; only substitute the speaker pointer. */
typedef float*(__cdecl* TailSubtract)(float*, const float*, const float*);
static float* tail_subtract(TailSubtract native, float* dst, const float* projected, const float* base, u32 w, u32 h)
{
    float p[2];
    const u32* obj;
    if (projected)
    {
        obj = (const u32*)((const u8*)projected - PSU_BUBBLE_PROJECTED_X_OFFSET);
        if (dialogue_tail_target(obj, w, h, &p[0], &p[1]))
            projected = p;
    }
    return native(dst, projected, base);
}
#ifndef HOST_TEST
static float* __cdecl hook_tail_vector(float* dst, const float* projected, const float* base)
{
    return tail_subtract((TailSubtract)PSU_TAIL_VECTOR_METHOD, dst, projected, base, *(volatile u32*)PSU_SCREEN_WIDTH,
                         *(volatile u32*)PSU_SCREEN_HEIGHT);
}
#endif
#endif
