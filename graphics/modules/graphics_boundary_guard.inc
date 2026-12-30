/* Protect the native opaque-to-translucent boundary. Never impose a sort
 * order or turn depth testing/writing on unconditionally. Check once per AO
 * boundary, not on each draw, and only write state when it differs. */
static const u32 gp_boundary_keys[] = {7, 14, 23, 15, 24, 25, 27, 19, 20, 171, 206, 52};
typedef struct
{
    void *rt, *ds;
    u32 viewport[6], state[COUNT(gp_boundary_keys)];
} GPBoundary;
static u32 gp_boundary_repairs;
static void gp_boundary_drop(GPBoundary* c)
{
    ms_release(&c->rt);
    ms_release(&c->ds);
}
static int gp_boundary_save(void* d, GPBoundary* c)
{
    c->rt = c->ds = 0;
    if (GM(d, 38, Gobj)(d, 0, &c->rt) < 0 || !c->rt || GM(d, 40, Gout)(d, &c->ds) < 0 || !c->ds ||
        GM(d, 48, Gout)(d, c->viewport) < 0)
        goto fail;
    for (u32 i = 0; i < COUNT(gp_boundary_keys); i++)
        if (GM(d, 58, Gget)(d, gp_boundary_keys[i], &c->state[i]) < 0)
            goto fail;
    return 1;
fail:
    gp_boundary_drop(c);
    return 0;
}
static int gp_boundary_restore(void* d, GPBoundary* c)
{
    void *rt = 0, *ds = 0;
    u32 v[6], value;
    int ok = 1, repair = 0, vp_changed = 0;
    if (GM(d, 38, Gobj)(d, 0, &rt) < 0 || rt != c->rt || GM(d, 40, Gout)(d, &ds) < 0 || ds != c->ds)
    {
        repair = vp_changed = 1;
        if (ms_restore_pair(d, c->rt, c->ds) < 0)
            ok = 0;
    }
    ms_release(&rt);
    ms_release(&ds);
    if (GM(d, 48, Gout)(d, v) < 0)
        vp_changed = 1;
    else
        for (u32 i = 0; i < 6; i++)
            if (v[i] != c->viewport[i])
                vp_changed = 1;
    if (vp_changed)
    {
        repair = 1;
        if (GM(d, 47, Gout)(d, c->viewport) < 0)
            ok = 0;
    }
    for (u32 i = 0; i < COUNT(gp_boundary_keys); i++)
        if (GM(d, 58, Gget)(d, gp_boundary_keys[i], &value) < 0 || value != c->state[i])
        {
            repair = 1;
            if (GM(d, 57, Gset)(d, gp_boundary_keys[i], c->state[i]) < 0)
                ok = 0;
        }
    if (repair && !gp_boundary_repairs++)
        g_msg("opaque boundary attachment or depth/blend state required repair");
    gp_boundary_drop(c);
    return ok;
}
