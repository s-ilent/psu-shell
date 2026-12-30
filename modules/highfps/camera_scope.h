/* A temporary camera owns only the three view-dependent object fields.
   Projection, viewport, light sources and native simulation remain native.
   Restore an owned span only if every word still matches what we installed. */
typedef struct
{
    u32 active, index, entry, camera, root, generation, device;
    float old[38], pose[38], projection[16];
} BCameraScope;
static int bcs_equal(const volatile float* a, const float* b, u32 n)
{
    u32 i;
    for (i = 0; i < n; i++)
    {
        union
        {
            float f;
            u32 u;
        } x, y;
        x.f = a[i];
        y.f = b[i];
        if (x.u != y.u)
            return 0;
    }
    return 1;
}
static void bcs_copy(float* a, const volatile float* b, u32 n)
{
    u32 i;
    for (i = 0; i < n; i++)
        a[i] = b[i];
}
static void bcs_store(volatile float* a, const float* b, u32 n)
{
    u32 i;
    for (i = 0; i < n; i++)
        a[i] = b[i];
}
static int bcs_prepare(BCameraScope* s, const float* prev, const volatile float* view, const volatile float* inv,
                       const volatile float* dir, const volatile float* proj, const volatile float* global,
                       const volatile float* global_proj, double phase)
{
    if (s->active)
        return 0;
    bcs_copy(s->old, view, 16);
    bcs_copy(s->old + 16, inv, 16);
    bcs_copy(s->old + 32, dir, 6);
    bcs_copy(s->projection, proj, 16);
    if (!bcs_equal(global, s->old, 16) || !bcs_equal(global_proj, s->projection, 16) ||
        !bca_consistent(s->old, s->old + 16, s->old + 32))
        return 0;
    return bca_predict_at(prev, s->old, s->pose, s->pose + 16, s->pose + 32, phase) && !bcs_equal(s->pose, s->old, 16);
}
static void bcs_install(BCameraScope* s, volatile float* view, volatile float* inv, volatile float* dir)
{
    bcs_store(view, s->pose, 16);
    bcs_store(inv, s->pose + 16, 16);
    bcs_store(dir, s->pose + 32, 6);
    s->active = 1;
}
static int bcs_owned(const BCameraScope* s, const volatile float* view, const volatile float* inv,
                     const volatile float* dir)
{
    return s->active && bcs_equal(view, s->pose, 16) && bcs_equal(inv, s->pose + 16, 16) &&
           bcs_equal(dir, s->pose + 32, 6);
}
/* On an unexpected mutation, preserve foreign changes and remove only spans
   still owned by the lease. Caller must latch failure on incomplete restore. */
static int bcs_restore(BCameraScope* s, volatile float* view, volatile float* inv, volatile float* dir)
{
    int ok = 1;
    if (!s->active)
        return 0;
    if (bcs_equal(view, s->pose, 16))
        bcs_store(view, s->old, 16);
    else
        ok = 0;
    if (bcs_equal(inv, s->pose + 16, 16))
        bcs_store(inv, s->old + 16, 16);
    else
        ok = 0;
    if (bcs_equal(dir, s->pose + 32, 6))
        bcs_store(dir, s->old + 32, 6);
    else
        ok = 0;
    s->active = 0;
    return ok;
}
