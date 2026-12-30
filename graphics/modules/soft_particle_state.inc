/* Only state modified by the soft-particle shaders. No full-device block,
 * no heap allocation, and no native cache mutation outside this draw. */
static const u32 sp_sampler[][2] = {{1, 3}, {2, 3}, {3, 3}, {5, 1}, {6, 1}, {7, 0}, {10, 1}, {11, 0}};
typedef struct
{
    void *texture, *vs, *ps;
    float vc[28], pc[8];
    u32 sampler[COUNT(sp_sampler)], mask, alpha, lit, slot, active;
} SPChange;
static void sp_change_drop(SPChange* c)
{
    ms_release(&c->texture);
    ms_release(&c->vs);
    ms_release(&c->ps);
    c->active = 0;
}
static int sp_change_end(void* d, SPChange* c)
{
    int ok = 1;
    if (!c->active)
        return 1;
    for (u32 i = 0; i < COUNT(sp_sampler); i++)
        if ((c->mask & (1u << i)) && GM(d, 69, Gset2)(d, c->slot, sp_sampler[i][0], c->sampler[i]) < 0)
            ok = 0;
    if (GM(d, 107, Gout)(d, c->ps) < 0)
        ok = 0;
    if (!c->lit && GM(d, 92, Gout)(d, c->vs) < 0)
        ok = 0;
    if (GM(d, 65, Gbind)(d, c->slot, c->texture) < 0)
        ok = 0;
    if (GM(d, 109, GBConst)(d, c->lit ? 60 : 0, c->pc, c->lit ? 2 : 1) < 0)
        ok = 0;
    if (c->lit)
    {
        if (GM(d, 57, Gset)(d, 15, c->alpha) < 0)
            ok = 0;
    }
    else if (GM(d, 94, GBConst)(d, 0, c->vc, 7) < 0)
        ok = 0;
    sp_change_drop(c);
    return ok;
}
/* All getters must succeed before a setter is called. On failed binding
 * leave the snapshot active for the caller to restore, then latch fault. */
static int sp_change_begin(void* d, SPChange* c, u32 lit, void* vs, void* ps, const float* vc, const float* pc,
                           void* geometry)
{
    c->lit = lit;
    c->slot = lit ? 5 : 4;
    c->mask = 0;
    if (GM(d, 64, Gobj)(d, c->slot, &c->texture) < 0 || GM(d, 108, Gout)(d, &c->ps) < 0 ||
        GM(d, 110, GBConst)(d, lit ? 60 : 0, c->pc, lit ? 2 : 1) < 0)
        goto fail;
    if (lit)
    {
        if (GM(d, 58, Gget)(d, 15, &c->alpha) < 0)
            goto fail;
    }
    else if (GM(d, 93, Gout)(d, &c->vs) < 0 || GM(d, 95, GBConst)(d, 0, c->vc, 7) < 0)
        goto fail;
    for (u32 i = 0; i < COUNT(sp_sampler); i++)
        if (GM(d, 68, Gget2)(d, c->slot, sp_sampler[i][0], &c->sampler[i]) < 0)
            goto fail;
    c->active = 1;
    if (lit)
    {
        if (GM(d, 57, Gset)(d, 15, 0) < 0)
            return 0;
    }
    else if (GM(d, 94, GBConst)(d, 0, vc, 7) < 0)
        return 0;
    if (GM(d, 109, GBConst)(d, lit ? 60 : 0, pc, lit ? 2 : 1) < 0 || GM(d, 65, Gbind)(d, c->slot, geometry) < 0 ||
        (!lit && GM(d, 92, Gout)(d, vs) < 0) || GM(d, 107, Gout)(d, ps) < 0)
        return 0;
    for (u32 i = 0; i < COUNT(sp_sampler); i++)
        if (c->sampler[i] != sp_sampler[i][1])
        {
            c->mask |= 1u << i;
            if (GM(d, 69, Gset2)(d, c->slot, sp_sampler[i][0], sp_sampler[i][1]) < 0)
                return 0;
        }
    return 1;
fail:
    sp_change_drop(c);
    return 0;
}
