/* Only known world-space unlit particle contracts; native blending preserved.
 * Depth comes from the current opaque frame, never the previous Present. */
#include "soft_particles_source.inc"
static void *sp_sh[5], *sp_lit;
static u32 sp_fault, sp_draws, sp_skips;
/* Separate native-depth owner: no geometry target or depth-normal replay. */
static void *sp_depth_tex,*sp_native_depth;
static u32 sp_mark_frame=~0u,sp_mark_generation;
static u32 sp_direct, sp_depth_frame=~0u, sp_depth_generation, sp_depth_w, sp_depth_h;
static u32 sp_depth_runs, sp_depth_skips;
static float sp_depth_projection[16];
static void* sp_depth_source(u32* w,u32* h,const float** projection,float* a,float* b)
{
    *a=*b=0;
    if(sp_direct) {
        if(!sp_depth_tex||sp_depth_frame!=g_frames||sp_depth_generation!=render_generation)return 0;
        *w=sp_depth_w;*h=sp_depth_h;*projection=sp_depth_projection;
        *a=sp_depth_projection[14];*b=sp_depth_projection[10]*sp_depth_projection[11];
        return sp_depth_tex;
    }
    if(!dn_closed||dn_fault||!dn_tex||dn_frame!=g_frames||dn_projection_valid!=1)return 0;
    *w=dn_w;*h=dn_h;*projection=dn_projection;return dn_tex;
}
static void sp_free(void)
{
    for (u32 i = 0; i < 5; i++)
        ms_release(&sp_sh[i]);
    ms_release(&sp_lit);
    ms_release(&sp_depth_tex);
    ms_release(&sp_native_depth);sp_mark_frame=~0u;
    sp_direct=sp_depth_w=sp_depth_h=0;sp_depth_frame=~0u;
    sp_fault = 0;
}
static int sp_compile(void* d)
{
    static const char* entry[] = {"ColourVS", "TextureVS", "SpecVS", "SpecTextureVS", "SoftPS"};
    GBCompile compile;
    void *blob = 0, *err = 0;
    GHR h;
    if (sp_sh[4])
        return 1;
    compile = gb_get_compiler();
    if (!compile)
        goto fail;
    for (u32 i = 0; i < 5; i++)
    {
        h = compile(sp_source, sizeof(sp_source) - 1, "PSU soft particles", 0, 0, entry[i],
                    i == 4 ? "ps_3_0" : "vs_3_0", 0, 0, &blob, &err);
        if (h < 0 || !blob)
        {
            gp_compiler_diagnostic(err, "soft particle compiler: ");
            goto fail;
        }
        ms_release(&err);
        h = GM(d, i == 4 ? 106 : 91, Gshader)(d, GM(blob, 3, GBPointer)(blob), &sp_sh[i]);
        ms_release(&blob);
        if (h < 0 || !sp_sh[i])
            goto fail;
    }
    return 1;
fail:
    ms_release(&blob);
    ms_release(&err);
    sp_free();
    sp_fault = 1;
    g_msg("soft particle shader setup failed");
    return 0;
}
static int sp_blend(u32 src, u32 dst, u32 op, u32* rgb)
{
    *rgb = 0;
    if (op != 1)
        return 0;
    if (src == 5 && (dst == 2 || dst == 6))
        return 1;
    if (src == 2 && (dst == 2 || dst == 6))
    {
        *rgb = 1;
        return 1;
    }
    return 0;
}
static int sp_spec_decl(void* d, int textured)
{
    static const u32 expected[] = {0, 2, 0x000c0000, 0x000a0004, 0x00100000, 0x010a0004, 0x00140000, 0x00050001};
    void* o = 0;
    u32 n = 65, e[130], used = textured ? 4 : 3;
    int ok = 0;
    if (GM(d, 88, Gout)(d, &o) >= 0 && o && GM(o, 4, Gcode)(o, 0, &n) >= 0 && n == used + 1 &&
        GM(o, 4, Gcode)(o, e, &n) >= 0 && n == used + 1)
    {
        ok = e[used * 2] == 0xff && e[used * 2 + 1] == 0x11;
        for (u32 i = 0; i < used * 2; i++)
            if (e[i] != expected[i])
                ok = 0;
    }
    ms_release(&o);
    return ok;
}
#include "soft_particle_state.inc"
static int sp_end(void* d, SPChange* state)
{
    int ok = sp_change_end(d, state);
    if (!ok)
    {
        sp_fault = 1;
        pl_fault = 1;
        g_msg("soft particle state restoration failed");
    }
    return ok;
}
static __attribute__((noinline)) int sp_begin(void* d, u32 category, SPChange* state)
{
    void *rt = 0, *vs = 0, *ps = 0;
    u32 fvf = 0, src, dst, op, rgb, spec = 0, tf = 0, vp[6];
    float world[16], view[16], proj[16], wv[16], wvp[16], vc[28] = {0}, pc[4];
    int two, textured, ok = 0;
    u32 depth_w,depth_h;const float* depth_proj;float depth_a,depth_b;void* depth_tex;
    if (!g_soft_particles || g_capture_modes.active || sp_fault || category != 21)
        return 0;
    depth_tex=sp_depth_source(&depth_w,&depth_h,&depth_proj,&depth_a,&depth_b);
    if(!depth_tex)return 0;
    if (GM(d, 90, Gout)(d, &fvf) < 0 || (fvf != 0x42 && fvf != 0xc2 && fvf != 0x142 && fvf != 0x1c2))
        goto end;
    two = (fvf & 0x80) != 0;
    textured = (fvf & 0x100) != 0;
    if (!(two ? sp_spec_decl(d, textured) : de_decl(d, textured)) || !de_unlit(d) || !pl_state(d, 7, 1) ||
        !pl_state(d, 14, 0) || !pl_state(d, 15, 0) || !pl_state(d, 27, 1) || !pl_state(d, 28, 0) ||
        !pl_state(d, 52, 0) || !pl_state(d, 9, 2) || !pl_state(d, 152, 0) || !pl_state(d, 206, 0) ||
        !pl_state(d, 168, 15))
        goto end;
    if (GM(d, 58, Gget)(d, 19, &src) < 0 || GM(d, 58, Gget)(d, 20, &dst) < 0 || GM(d, 58, Gget)(d, 171, &op) < 0 ||
        !sp_blend(src, dst, op, &rgb) || GM(d, 58, Gget)(d, 29, &spec) < 0 || (spec && !two))
        goto end;
    if (GM(d, 93, Gout)(d, &vs) < 0 || GM(d, 108, Gout)(d, &ps) < 0 || vs || ps)
        goto end;
    if (GM(d, 38, Gobj)(d, 0, &rt) < 0 || !rt || (ms_active ? ms_slot(rt) : ms_native_slot(rt)) != 0 ||
        GM(d, 48, Gout)(d, vp) < 0 || vp[0] || vp[1] || vp[2] != depth_w || vp[3] != depth_h || vp[4] || vp[5] != 0x3f800000u)
        goto end;
    if (textured)
    {
        if (!pl_texture(d, 0) || !pl_stage(d, 0, 1, 4) || !pl_stage(d, 0, 2, 2) || !pl_stage(d, 0, 3, 1) ||
            !pl_stage(d, 0, 4, 4) || !pl_stage(d, 0, 5, 2) || !pl_stage(d, 0, 6, 1) || !pl_stage(d, 0, 11, 0) ||
            !pl_stage(d, 0, 28, 1) || !pl_stage(d, 1, 1, 1) || GM(d, 66, Gget2)(d, 0, 24, &tf) < 0 ||
            (tf != 0 && tf != 2))
            goto end;
    }
    else if (!de_colour_alpha(d))
        goto end;
    if (GM(d, 45, Gget)(d, 3, (u32*)proj) < 0 || GM(d, 45, Gget)(d, 256, (u32*)world) < 0 ||
        GM(d, 45, Gget)(d, 2, (u32*)view) < 0)
        goto end;
    for (u32 i = 0; i < 16; i++)
        if (proj[i] != depth_proj[i])
            goto end;
    pl_mul(wv, world, view);
    pl_mul(wvp, wv, proj);
    for (u32 i = 0; i < 4; i++)
        for (u32 j = 0; j < 4; j++)
            vc[i * 4 + j] = wvp[j * 4 + i];
    vc[16] = vc[21] = 1;
    if (tf == 2)
    {
        float tm[16];
        if (GM(d, 45, Gget)(d, 16, (u32*)tm) < 0)
            goto end;
        de_texture_rows(tm, vc + 16);
    }
    vc[24] = (float)textured;
    vc[25] = (float)!!spec;
    pc[0] = (textured?-1.0f:1.0f) / depth_w;
    pc[1] = (rgb?-1.0f:1.0f) / depth_h;
    pc[2] = depth_a;
    pc[3] = depth_b;
    if (!sp_compile(d))
        goto end;
    ok = sp_change_begin(d, state, 0, sp_sh[2 * two + textured], sp_sh[4], vc, pc, depth_tex);
end:
    if (!ok)
    {
        if (state->active)
        {
            sp_end(d, state);
            sp_fault = 1;
        }
        sp_skips++;
    }
    else if (!sp_draws++)
        g_msg("soft particles active");
    ms_release(&rt);
    ms_release(&vs);
    ms_release(&ps);
    return ok;
}

/* Lit effect meshes use the existing material evaluation. Preserve its
   original alpha-rejection condition, then fade the blend contribution. */
static int sp_compile_lit(void* d)
{
    GBCompile compile;
    void *blob = 0, *err = 0;
    GHR h = -1;
    if (sp_lit)
        return 1;
    compile = gb_get_compiler();
    if (compile)
    {
        h = compile(pl_ps_source, sizeof(pl_ps_source) - 1, "PSU lit soft particles", 0, 0, "LitSoftPS", "ps_3_0", 0, 0,
                    &blob, &err);
        if (h >= 0 && blob)
            h = GM(d, 106, Gshader)(d, GM(blob, 3, GBPointer)(blob), &sp_lit);
    }
    if (h < 0 || !sp_lit)
    {
        gp_compiler_diagnostic(err, "lit soft particle compiler: ");
        sp_fault = 1;
        ms_release(&sp_lit);
    }
    ms_release(&blob);
    ms_release(&err);
    return sp_lit != 0;
}
static __attribute__((noinline)) int sp_begin_lit(void* d, u32 category, SPChange* state)
{
    void* rt = 0;
    u32 src, dst, op, rgb, at = 0, vp[6];
    float proj[16], grid[4] = {0}, policy[4] = {0};
    u32 depth_w,depth_h;const float* depth_proj;float depth_a,depth_b;void* depth_tex;
    int ok = 0;
    if (!g_soft_particles || g_capture_modes.active || sp_fault || category != 21)
        return 0;
    depth_tex=sp_depth_source(&depth_w,&depth_h,&depth_proj,&depth_a,&depth_b);
    if(!depth_tex)return 0;
    if (!pl_state(d, 7, 1) || !pl_state(d, 14, 0) || !pl_state(d, 27, 1) || !pl_state(d, 52, 0) ||
        !pl_state(d, 206, 0) || !pl_state(d, 168, 15) || GM(d, 58, Gget)(d, 15, &at) < 0)
        goto end;
    if (at && (!pl_state(d, 24, 0) || !pl_state(d, 25, 5)))
        goto end;
    if (GM(d, 58, Gget)(d, 19, &src) < 0 || GM(d, 58, Gget)(d, 20, &dst) < 0 || GM(d, 58, Gget)(d, 171, &op) < 0 ||
        !sp_blend(src, dst, op, &rgb))
        goto end;
    if (GM(d, 38, Gobj)(d, 0, &rt) < 0 || !rt || (ms_active ? ms_slot(rt) : ms_native_slot(rt)) != 0 ||
        GM(d, 48, Gout)(d, vp) < 0 || vp[0] || vp[1] || vp[2] != depth_w || vp[3] != depth_h || vp[4] ||
        vp[5] != 0x3f800000u || GM(d, 45, Gget)(d, 3, (u32*)proj) < 0)
        goto end;
    for (u32 i = 0; i < 16; i++)
        if (proj[i] != depth_proj[i])
            goto end;
    policy[0] = (float)!!at;
    policy[1] = (float)rgb;
    grid[0]=(float)depth_w;grid[1]=(float)depth_h;
    policy[2]=depth_a;policy[3]=depth_b;
    if (!sp_compile_lit(d))
        goto end;
    {
        float constants[8];
        for (u32 i = 0; i < 4; i++)
        {
            constants[i] = grid[i];
            constants[4 + i] = policy[i];
        }
        ok = sp_change_begin(d, state, 1, 0, sp_lit, 0, constants, depth_tex);
    }
end:
    if (!ok)
    {
        if (state->active)
        {
            sp_end(d, state);
            sp_fault = 1;
        }
        sp_skips++;
    }
    else if (!sp_draws++)
        g_msg("lit soft particles active");
    ms_release(&rt);
    return ok;
}
