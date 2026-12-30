/* Capture-only geometry replay. Not a same-frame prepass yet: it contains
 * supported lit and environment meshes. The main scene
 * attachments, native MSAA bookkeeping and original shaders are untouched. */
static void *dn_tex, *dn_surf, *dn_depth, *dn_dev;
static u32 dn_w, dn_h, dn_frame = 0xffffffffu, dn_draws, dn_skips, dn_fault, dn_closed, dn_late;
/* Projection must agree for every successful replay, and cover the full target.
 * A mixed-camera buffer is still useful for diagnostics but not for AO. */
static float dn_projection[16];
static u32 dn_projection_valid;
static void dn_projection_record_value(const u32*vp,const float*p)
{
    if (dn_projection_valid == 2)
        return;
    if (vp[0] || vp[1] || vp[2] != dn_w || vp[3] != dn_h || vp[4] || vp[5] != 0x3f800000u || !p)
    {
        dn_projection_valid = 2;
        return;
    }
    if (!dn_projection_valid)
    {
        for (u32 i = 0; i < 16; i++)
            dn_projection[i] = p[i];
        dn_projection_valid = 1;
    }
    else
        for (u32 i = 0; i < 16; i++)
            if (dn_projection[i] != p[i])
            {
                dn_projection_valid = 2;
                return;
            }
}
static void dn_projection_record(void*d,const u32*vp)
{
    float p[16];
    if(dn_projection_valid==2)return;
    dn_projection_record_value(vp,GM(d,45,Gget)(d,3,(u32*)p)>=0?p:0);
}
static void dn_free(void)
{
    ms_release(&dn_surf);
    ms_release(&dn_tex);
    ms_release(&dn_depth);
    dn_dev = 0;
    dn_w = dn_h = 0;
    dn_frame = 0xffffffffu;
    dn_projection_valid = 0;
    dn_closed = 0;
    dn_late = 0;
}
static int dn_alloc(void* d, u32 w, u32 h)
{
    GHR hr;
    if (dn_dev == d && dn_tex && dn_surf && dn_depth && dn_w == w && dn_h == h)
        return 1;
    dn_free();
    dn_dev = d;
    dn_w = w;
    dn_h = h;
    hr = GM(d, 23, Gtex_create)(d, w, h, 1, 1, 113, 0, &dn_tex, 0);
    if (hr < 0 || !dn_tex)
        goto fail;
    hr = GM(dn_tex, 18, Gobj)(dn_tex, 0, &dn_surf);
    if (hr < 0 || !dn_surf)
        goto fail;
    hr = GM(d, 29, Gsurface_create)(d, w, h, 75, 0, 0, 0, &dn_depth, 0);
    if (hr < 0 || !dn_depth)
        goto fail;
    return 1;
fail:
    dn_free();
    return 0;
}
static void dn_error(const char* why)
{
    char b[180];
    g_emit(b, put(put(b, "depth-normal capture failure: "), why));
    dn_fault = 1;
}
static void dn_replay(void* d, u32 type, int base, u32 min, u32 verts, u32 start, u32 count)
{
    static const u32 states[][2] = {{27, 0}, {52, 0}, {168, 15}, {194, 0}, {161, 0}, {206, 0}, {28, 0}};
    void *rt = 0, *ds = 0, *other = 0;
    GDesc desc;
    u32 vp[6], old[COUNT(states)], i, zw = 0, zfunc = 0, changed = 0;
    float prev[4], raw[4];
    int touched = 0, ok = 0, restored = 1;
    Gget get = GM(d, 58, Gget);
    GHR hr;
    if (!gp_geometry_active() || dn_fault || dn_closed)
        return;
    if (get(d, 14, &zw) < 0 || !zw || get(d, 23, &zfunc) < 0 || (zfunc != 2 && zfunc != 4 && zfunc != 8))
    {
        dn_skips++;
        return;
    }
    if (GM(d, 38, Gobj)(d, 0, &rt) < 0 || !ms_desc(rt, &desc) || (desc.format != 21 && desc.format != 36) || !desc.w ||
        !desc.h || GM(d, 40, Gout)(d, &ds) < 0 || !ds || GM(d, 48, Gout)(d, vp) < 0)
        goto skip;
    for (i = 1; i < 4; i++)
    {
        if (GM(d, 38, Gobj)(d, i, &other) >= 0 && other)
        {
            ms_release(&other);
            goto skip;
        }
        ms_release(&other);
    }
    for (i = 0; i < COUNT(states); i++)
        if (get(d, states[i][0], &old[i]) < 0)
            goto skip;
    if (GM(d, 110, GBConst)(d, 8, prev, 1) < 0)
        goto skip;
    if (!dn_alloc(d, desc.w, desc.h))
    {
        dn_error("FP16 target allocation");
        goto skip;
    }
    for (i = 0; i < 4; i++)
        raw[i] = prev[i];
    raw[3] = 3;
    touched = 1;
    hr = ms_pair(d, dn_surf, dn_depth);
    if (hr < 0)
        goto done;
    if (dn_frame != g_frames)
    {
        u32 full[6] = {0, 0, desc.w, desc.h, 0, 0x3f800000u};
        if (GM(d, 47, Gout)(d, full) < 0 || GM(d, 43, Gclear)(d, 0, 0, 3, 0, 1.0f, 0) < 0)
            goto done;
        dn_frame = g_frames;
        dn_draws = 0;
        dn_projection_valid = 0;
    }
    if (GM(d, 47, Gout)(d, vp) < 0)
        goto done;
    for (i = 0; i < COUNT(states); i++)
        if (old[i] != states[i][1])
        {
            changed |= 1u << i;
            if (GM(d, 57, Gset)(d, states[i][0], states[i][1]) < 0)
                goto done;
        }
    if (GM(d, 109, GBConst)(d, 8, raw, 1) < 0)
        goto done;
    if (GM(d, 82, Gdrawidx)(d, type, base, min, verts, start, count) < 0)
        goto done;
    ok = 1;
done:
    if (touched)
    {
        if (ms_restore_pair(d, rt, ds) < 0)
            restored = 0;
        if (GM(d, 47, Gout)(d, vp) < 0)
            restored = 0;
        for (i = 0; i < COUNT(states); i++)
            if ((changed & (1u << i)) && GM(d, 57, Gset)(d, states[i][0], old[i]) < 0)
                restored = 0;
        if (GM(d, 109, GBConst)(d, 8, prev, 1) < 0)
            restored = 0;
        if (!restored)
        {
            dn_error("restore original attachments/state");
            pl_fault = 1;
        }
        else if (!ok)
            dn_error("execute replay");
    }
    if (ok && restored)
    {
        dn_draws++;
        dn_projection_record(d, vp);
    }
skip:
    if (!ok || !restored)
        dn_skips++;
    ms_release(&rt);
    ms_release(&ds);
}
static void dn_save(void)
{
    char b[220], *p = g_num(put(b, "depth-normal capture"), " draws=", dn_draws);
    p = g_num(p, " skips=", dn_skips);
    p = g_num(p, " closed_before_effects=", dn_closed);
    p = g_num(p, " late_depth_writes=", dn_late);
    g_emit(b, g_num(p, " fault=", dn_fault));
    if (!dn_fault && dn_frame == g_frames && dn_draws && dn_surf)
    {
        HANDLE lib = GetModuleHandleA("d3dx9_33.dll");
        GSaveSurface save = lib ? (GSaveSurface)GetProcAddress(lib, "D3DXSaveSurfaceToFileA") : 0;
        GHR h = save ? save(g_depth_picture_path, 4, dn_surf, 0, 0) : -1;
        g_depth_picture_ok = h >= 0;
        if (!g_depth_picture_ok)
            DeleteFileA(g_depth_picture_path);
        g_emit(b, g_hex(put(b, "depth-normal DDS save"), " hr=", (u32)h));
    }
    dn_free();
    dn_draws = dn_skips = dn_fault = 0;
}
