/* Direct SM3 replacement for the exact fixed-function world colour modes.
 * Share material equations with AO; fog is evaluated explicitly. Native
 * alpha test, blend, depth, stencil and sampler state remain untouched. */
static void *wb_vs[3], *wb_ps[3];
static u32 wb_faults, wb_draws, wb_fallback;
typedef struct
{
    float old[32], old_fog[12];
    u32 fog, mode, active;
} WBChange;
static void wb_free(void)
{
    for (u32 i = 0; i < 3; i++)
    {
        ms_release(&wb_vs[i]);
        ms_release(&wb_ps[i]);
    }
    wb_faults = 0;
}
static int wb_compile(void* d, u32 mode)
{
    static const char *vs[] = {"ColourVS", "TextureVS", "TwoStageVS"},
                      *ps[] = {"WorldColourBase", "WorldTextureBase", "WorldTwoStageBase"};
    GBCompile compile;
    GHR h;
    void *blob = 0, *err = 0, **out;
    if (mode > 2 || wb_faults & (1u << mode))
        return 0;
    if (wb_vs[mode] && wb_ps[mode])
        return 1;
    compile = gb_get_compiler();
    if (!compile)
        goto fail;
    for (u32 i = 0; i < 2; i++)
    {
        out = i ? &wb_ps[mode] : &wb_vs[mode];
        h = compile(i ? pl_ps_source : de_source, i ? sizeof(pl_ps_source) - 1 : sizeof(de_source) - 1,
                    "PSU world base", 0, 0, i ? ps[mode] : vs[mode], i ? "ps_3_0" : "vs_3_0", 0, 0, &blob, &err);
        if (h < 0 || !blob)
            goto fail;
        h = GM(d, i ? 106 : 91, Gshader)(d, GM(blob, 3, GBPointer)(blob), out);
        ms_release(&blob);
        ms_release(&err);
        if (h < 0 || !*out)
            goto fail;
    }
    return 1;
fail:
    gp_compiler_diagnostic(err, "world base compiler: ");
    ms_release(&blob);
    ms_release(&err);
    ms_release(&wb_vs[mode]);
    ms_release(&wb_ps[mode]);
    wb_faults |= 1u << mode;
    return 0;
}
static int wb_end(void* d, WBChange* c)
{
    int ok = 1;
    if (!c->active)
        return 1;
    if (GM(d, 107, Gout)(d, 0) < 0)
        ok = 0;
    if (GM(d, 92, Gout)(d, 0) < 0)
        ok = 0;
    if (GM(d, 94, GBConst)(d, 0, c->old, 8) < 0)
        ok = 0;
    if (GM(d, 109, GBConst)(d, 75, c->old_fog, 3) < 0)
        ok = 0;
    if (GM(d, 57, Gset)(d, 28, c->fog) < 0)
        ok = 0;
    c->active = 0;
    if (!ok)
    {
        pl_fault = 1;
        wb_faults |= 1u << c->mode;
        g_msg("world base state restoration failed");
    }
    return ok;
}
static int wb_begin(void* d, WBChange* c)
{
    void *vs = 0, *ps = 0, *rt = 0;
    u32 fvf = 0, mode, two, textured;
    float proj[16], world[16], view[16], wv[16], wvp[16], vc[32], fog[12];
    GHR h;
    c->active = 0;
    if (!pl_enabled || pl_fault || g_recording || g_multithread || g_capture_modes.active || mt_debug_active())
        return 0;
    if (GM(d, 90, Gout)(d, &fvf) < 0 || (fvf != 0x42 && fvf != 0x142 && fvf != 0x1c2))
        return 0;
    two = fvf == 0x1c2;
    textured = two || fvf == 0x142;
    mode = two ? 2 : textured ? 1 : 0;
    if (wb_faults & (1u << mode))
        return 0;
    if (GM(d, 93, Gout)(d, &vs) < 0 || GM(d, 108, Gout)(d, &ps) < 0 || vs || ps)
        goto skip;
    if (GM(d, 38, Gobj)(d, 0, &rt) < 0 || !rt || (ms_active ? ms_slot(rt) : ms_native_slot(rt)) != 0)
        goto skip;
    if (!de_fixed_diffuse_contract(d, textured, two) || !de_fog_read(d, fog) ||
        !(two ? de_two_decl(d) : de_decl(d, textured)) || !pl_state(d, 9, 2) || !pl_state(d, 152, 0) ||
        (textured && !pl_texture(d, 0)) || (two && !pl_texture(d, 1)))
        goto skip;
    if (GM(d, 45, Gget)(d, 3, (u32*)proj) < 0 || !de_projection(proj, vc + 16) ||
        GM(d, 45, Gget)(d, 256, (u32*)world) < 0 || GM(d, 45, Gget)(d, 2, (u32*)view) < 0)
        goto skip;
    pl_mul(wv, world, view);
    pl_mul(wvp, wv, proj);
    for (u32 i = 0; i < 4; i++)
        for (u32 j = 0; j < 4; j++)
            vc[i * 4 + j] = wvp[j * 4 + i];
    for (u32 i = 20; i < 32; i++)
        vc[i] = 0;
    if (two)
    {
        float tm[16];
        if (GM(d, 45, Gget)(d, 16, (u32*)tm) < 0)
            goto skip;
        de_texture_rows(tm, vc + 24);
    }
    if (!wb_compile(d, mode) || GM(d, 95, GBConst)(d, 0, c->old, 8) < 0 ||
        GM(d, 110, GBConst)(d, 75, c->old_fog, 3) < 0 || GM(d, 58, Gget)(d, 28, &c->fog) < 0)
        goto skip;
    c->mode = mode;
    c->active = 1;
    h = GM(d, 94, GBConst)(d, 0, vc, 8);
    if (h >= 0)
        h = GM(d, 109, GBConst)(d, 75, fog, 3);
    if (h >= 0)
        h = GM(d, 57, Gset)(d, 28, 0);
    if (h >= 0)
        h = GM(d, 92, Gout)(d, wb_vs[mode]);
    if (h >= 0)
        h = GM(d, 107, Gout)(d, wb_ps[mode]);
    if (h < 0)
    {
        wb_end(d, c);
        wb_faults |= 1u << mode;
        g_msg("world base bind failed");
    }
skip:
    ms_release(&vs);
    ms_release(&ps);
    ms_release(&rt);
    return c->active != 0;
}
