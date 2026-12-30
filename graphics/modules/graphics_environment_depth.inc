/* Capture-only, conservative geometry replay for observed vertex-colour
 * world shaders. No changes to the main draw. */
#include "environment_depth_source.inc"
static void rp_record_world(void* d, u32 type, int base, u32 min, u32 verts, u32 start, u32 count, unsigned kind);
static int rp_stage_geometry(void* d, u32 type, int base, u32 min, u32 verts, u32 start, u32 count, u32 kind, u32 world,
                             void* shader);
static int rp_stage_geometry_ex(void* d,u32 type,int base,u32 min,u32 verts,u32 start,u32 count,u32 kind,u32 world,void* shader,int flags);
static int rp_stage_geometry_mode(void*d,u32 type,int base,u32 min,u32 verts,u32 start,u32 count,u32 kind,u32 world,void*shader,int flags,const void* compact);
static int rp_flush_geometry(void* d);
static void *de_dev, *de_shader[6];
static u32 de_fault, de_fixed, de_program, de_skips;
static void de_free(void)
{
    for (u32 i = 0; i < 6; i++)
        ms_release(&de_shader[i]);
    de_dev = 0;
}
static int de_compile(void* d)
{
    static const char* entries[] = {"ColourVS", "TextureVS", "ColourPS", "TexturePS", "TwoStageVS", "TwoStagePS"};
    GBCompile compile;
    void *blob = 0, *err = 0;
    GHR h;
    if (de_dev == d && de_shader[0] && de_shader[1] && de_shader[2] && de_shader[3] && de_shader[4] && de_shader[5])
        return 1;
    de_free();
    de_dev = d;
    compile = gb_get_compiler();
    if (!compile)
        goto fail;
    for (u32 i = 0; i < 6; i++)
    {
        h = compile(de_source, sizeof(de_source) - 1, "PSU environment depth", 0, 0, entries[i],
                    (i < 2 || i == 4) ? "vs_3_0" : "ps_3_0", 0, 0, &blob, &err);
        if (h < 0 || !blob)
        {
            gp_compiler_diagnostic(err, "environment depth compiler: ");
            goto fail;
        }
        ms_release(&err);
        h = GM(d, (i < 2 || i == 4) ? 91 : 106, Gshader)(d, GM(blob, 3, GBPointer)(blob), &de_shader[i]);
        ms_release(&blob);
        if (h < 0 || !de_shader[i])
            goto fail;
    }
    g_msg("environment depth shaders compiled and created");
    return 1;
fail:
    ms_release(&blob);
    ms_release(&err);
    de_free();
    de_fault = 1;
    g_msg("environment depth shader creation failed");
    return 0;
}
#include "world_fog_policy.inc"
static int de_projection(const float* p, float* out);
static int de_fog_read(void* d, float* out)
{
    u32 enabled, table, colour, start, end, density;
    float p[16], v[4];
    Gget get = GM(d, 58, Gget);
    if (get(d, 28, &enabled) < 0)
        return 0;
    if (!enabled)
        return wf_constants(out, 0, 0, 0, 0, 0, 0, 0, 0);
    if (get(d, 35, &table) < 0 || get(d, 34, &colour) < 0 || get(d, 36, &start) < 0 || get(d, 37, &end) < 0 ||
        get(d, 38, &density) < 0 || GM(d, 45, Gget)(d, 3, (u32*)p) < 0 || !de_projection(p, v))
        return 0;
    return wf_constants(out, enabled, table, colour, pl_float(start), pl_float(end), pl_float(density), p,
                        pl_wfog != 0);
}
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
/* Keep programmable Z-fog within the usual viewport depth mapping. */
static int de_native_fog_read(void* d, float* out)
{
    u32 vp[6];
    if (!de_fog_read(d, out))
        return 0;
    return out[3] == 0 || (GM(d, 48, Gout)(d, vp) >= 0 && vp[4] == 0 && vp[5] == 0x3f800000u);
}
#endif
/* Only canonical symmetric perspective, with clip.w == +/- eye.z. */
static int de_projection(const float* p, float* out)
{
    static const u32 zeros[] = {1, 2, 3, 4, 6, 7, 8, 9, 12, 13, 15};
    for (u32 i = 0; i < COUNT(zeros); i++)
        if (p[zeros[i]] != 0)
            return 0;
    if (!(p[0] > 0 && p[0] < 100 && p[5] > 0 && p[5] < 100 && (p[11] == 1 || p[11] == -1)))
        return 0;
    out[0] = 1 / p[0];
    out[1] = 1 / p[5];
    out[2] = p[11];
    out[3] = 0;
    return 1;
}
static int de_decl(void* d, u32 textured)
{
    static const u32 expected[] = {0, 2, 0x000c0000, 0x000a0004, 0x00100000, 0x00050001};
    void* o = 0;
    u32 n = 65, elems[130], used = textured ? 3 : 2;
    int good = 0;
    if (GM(d, 88, Gout)(d, &o) >= 0 && o && GM(o, 4, Gcode)(o, 0, &n) >= 0 && n == used + 1 &&
        GM(o, 4, Gcode)(o, elems, &n) >= 0 && n == used + 1)
    {
        good = elems[used * 2] == 0xff && elems[used * 2 + 1] == 0x11;
        for (u32 i = 0; i < used * 2; i++)
            if (elems[i] != expected[i])
                good = 0;
    }
    ms_release(&o);
    return good;
}
static int de_two_decl(void* d)
{
    static const u32 expected[] = {0,          2,          0x000c0000, 0x000a0004, 0x00100000,
                                   0x010a0004, 0x00140000, 0x00050001, 0xff,       0x11};
    void* o = 0;
    u32 n = 65, elems[130];
    int good = 0;
    if (GM(d, 88, Gout)(d, &o) >= 0 && o && GM(o, 4, Gcode)(o, 0, &n) >= 0 && n == 5 &&
        GM(o, 4, Gcode)(o, elems, &n) >= 0 && n == 5)
    {
        good = 1;
        for (u32 i = 0; i < 10; i++)
            if (elems[i] != expected[i])
                good = 0;
    }
    ms_release(&o);
    return good;
}
static int de_fixed_alpha(void* d)
{
    return pl_state(d, 137, 0) && pl_state(d, 151, 0) && pl_state(d, 167, 0) && pl_state(d, 141, 1) &&
           pl_stage(d, 0, 1, 4) && pl_stage(d, 0, 4, 4) && pl_stage(d, 0, 5, 2) && pl_stage(d, 0, 6, 1) &&
           pl_stage(d, 0, 11, 0) && pl_stage(d, 0, 24, 0) && pl_stage(d, 0, 28, 1) && pl_stage(d, 1, 1, 1);
}
static int de_unlit(void* d)
{
    return pl_state(d, 137, 0) && pl_state(d, 151, 0) && pl_state(d, 167, 0) && pl_state(d, 141, 1);
}
static int de_colour_alpha(void* d)
{
    return de_unlit(d) && pl_stage(d, 0, 1, 1);
}
static int de_two_alpha(void* d)
{
    return de_unlit(d) && pl_stage(d, 0, 1, 4) && pl_stage(d, 0, 2, 2) && pl_stage(d, 0, 3, 1) &&
           pl_stage(d, 0, 4, 4) && pl_stage(d, 0, 5, 2) && pl_stage(d, 0, 6, 1) && pl_stage(d, 0, 11, 0) &&
           pl_stage(d, 0, 24, 2) && pl_stage(d, 0, 28, 1) && pl_stage(d, 1, 1, 7) && pl_stage(d, 1, 2, 2) &&
           pl_stage(d, 1, 3, 1) && pl_stage(d, 1, 4, 7) && pl_stage(d, 1, 5, 2) && pl_stage(d, 1, 6, 1) &&
           pl_stage(d, 1, 11, 0) && pl_stage(d, 1, 24, 0) && pl_stage(d, 1, 28, 1) && pl_stage(d, 2, 1, 1);
}
/* Base colour replacement is deliberately narrower than geometry capture. */
static int de_fixed_diffuse_contract(void* d, u32 textured, u32 two)
{
    if (!pl_state(d, 29, 0) || !pl_state(d, 128, 0) || !pl_state(d, 129, 0))
        return 0;
    return two        ? de_two_alpha(d)
           : textured ? (de_fixed_alpha(d) && pl_stage(d, 0, 2, 2) && pl_stage(d, 0, 3, 1))
                      : de_colour_alpha(d);
}
static int de_fixed_colour_contract(void* d, u32 textured, u32 two)
{
    return pl_state(d, 28, 0) && de_fixed_diffuse_contract(d, textured, two);
}
static void de_texture_rows(const float* m, float* out)
{
    for (u32 i = 0; i < 4; i++)
    {
        out[i] = m[i * 4];
        out[4 + i] = m[i * 4 + 1];
    }
}
static u32 de_two_count, de_colour_count;
static void de_replay(void* d, u32 type, int base, u32 min, u32 verts, u32 start, u32 count, void* vs0, void* ps0,
                      void* vs1, void* ps1)
{
    void *vs = 0, *ps = 0, *rt = 0;
    u32 fvf = 0, textured = 0, program = 0, two = 0, fixed = 0, before;
    float proj[16], world[16], view[16], wv[16], wvp[16], vc[32], old[32], fog[12];
    int touched = 0, restored = 1;
    GHR h;
    if (!gp_geometry_active() || dn_closed || dn_fault || de_fault || g_recording || g_multithread)
        return;
    if (GM(d, 90, Gout)(d, &fvf) < 0 || (fvf != 0x142 && fvf != 0x42 && fvf != 0x1c2) || !pl_state(d, 7, 1) ||
        !pl_state(d, 14, 1))
        return;
    if (GM(d, 38, Gobj)(d, 0, &rt) < 0 || !rt)
        goto end;
    if ((ms_active ? ms_slot(rt) : ms_native_slot(rt)) != 0)
        goto end;
    if (GM(d, 93, Gout)(d, &vs) < 0 || GM(d, 108, Gout)(d, &ps) < 0)
        goto skip;
    two = fvf == 0x1c2;
    textured = fvf == 0x142 || two;
    if (!two && vs && ps && ((!textured && vs == vs0 && ps == ps0) || (textured && vs == vs1 && ps == ps1)))
        program = 1;
    else if (vs || ps || (two ? !de_two_alpha(d) : textured ? !de_fixed_alpha(d) : !de_colour_alpha(d)))
        goto skip;
    fixed = !program && de_fixed_diffuse_contract(d, textured, two) && de_fog_read(d, fog);
    if (!(two ? de_two_decl(d) : de_decl(d, textured)) || !pl_state(d, 9, 2) || !pl_state(d, 152, 0) ||
        (textured && !pl_texture(d, 0)) || (two && !pl_texture(d, 1)))
        goto skip;
    if (GM(d, 45, Gget)(d, 3, (u32*)proj) < 0 || !de_projection(proj, vc + 16))
        goto skip;
    for (u32 i = 20; i < 32; i++)
        vc[i] = 0;
    if (program)
    {
        if (GM(d, 95, GBConst)(d, 12, vc, 4) < 0 || (textured && GM(d, 95, GBConst)(d, 33, vc + 20, 1) < 0))
            goto skip;
    }
    else
    {
        if (GM(d, 45, Gget)(d, 256, (u32*)world) < 0 || GM(d, 45, Gget)(d, 2, (u32*)view) < 0)
            goto skip;
        pl_mul(wv, world, view);
        pl_mul(wvp, wv, proj);
        for (u32 i = 0; i < 4; i++)
            for (u32 j = 0; j < 4; j++)
                vc[i * 4 + j] = wvp[j * 4 + i];
    }
    if (two)
    {
        float tm[16];
        if (GM(d, 45, Gget)(d, 16, (u32*)tm) < 0)
            goto skip;
        de_texture_rows(tm, vc + 24);
    }
    if (!de_compile(d))
        goto skip;
    if (GM(d, 95, GBConst)(d, 0, old, 8) < 0)
        goto skip;
    touched = 1;
    h = GM(d, 94, GBConst)(d, 0, vc, 8);
    if (h >= 0)
        h = GM(d, 92, Gout)(d, de_shader[two ? 4 : textured]);
    if (h >= 0)
        h = GM(d, 107, Gout)(d, de_shader[two ? 5 : 2 + textured]);
    if (h >= 0)
    {
        u32 kind = rp_world_kind(textured, two, fixed);
        int staged = gp_live_active() ? rp_stage_geometry(d, type, base, min, verts, start, count, kind, 1,
                                                          de_shader[two ? 5 : 2 + textured])
                                      : 0;
        if (staged != 1)
        {
            if (rp_flush_geometry(d))
            {
                before = dn_draws;
                dn_replay(d, type, base, min, verts, start, count);
                if (dn_draws > before)
                {
                    if (!staged && gp_live_active() && !dn_closed)
                        rp_record_world(d, type, base, min, verts, start, count, kind);
                    if (program)
                        de_program++;
                    else
                    {
                        de_fixed++;
                        if (two)
                            de_two_count++;
                        else if (!textured)
                            de_colour_count++;
                    }
                }
                else
                    de_skips++;
            }
            else
                de_skips++;
        }
    }
    else
    {
        de_fault = 1;
        de_skips++;
        g_msg("environment depth bind failed");
    }
    if (touched)
    {
        if (GM(d, 107, Gout)(d, ps) < 0)
            restored = 0;
        if (GM(d, 92, Gout)(d, vs) < 0)
            restored = 0;
        if (GM(d, 94, GBConst)(d, 0, old, 8) < 0)
            restored = 0;
        if (!restored)
        {
            de_fault = 1;
            pl_fault = 1;
            dn_error("restore environment shaders");
        }
    }
    goto end;
skip:
    de_skips++;
end:
    ms_release(&rt);
    ms_release(&vs);
    ms_release(&ps);
}
static void de_report(void)
{
    char b[200], *p = g_num(put(b, "environment depth"), " fixed=", de_fixed);
    p = g_num(p, " programmable=", de_program);
    p = g_num(p, " two_stage=", de_two_count);
    p = g_num(p, " colour_only=", de_colour_count);
    p = g_num(p, " skips=", de_skips);
    g_emit(b, g_num(p, " fault=", de_fault));
    de_fixed = de_program = de_skips = de_fault = de_two_count = de_colour_count = 0;
}
