/* AO diagnostic: execute at the first bucket-14 indexed draw, after opaque
 * geometry, inside the native BeginScene. Export only at Present. If the
 * boundary is absent, retain the old separately balanced scene fallback. */
#include "ao_source.inc"
static void ao_error(const char* why, GHR h)
{
    char b[240], *p = put(put(b, "AO capture failure: "), why);
    g_emit(b, g_hex(p, " hr=", (u32)h));
}
static int ao_compile(void* d, void** sh)
{
    static const char* entries[] = {"AOVS", "HorizonPS", "FilterPS", "PreparePS", "FilterPackedPS"};
    GBCompile compile = gb_get_compiler();
    void *blob = 0, *err = 0;
    GHR h = -1;
    if (!compile)
    {
        ao_error("compiler unavailable", h);
        return 0;
    }
    for (u32 i = 0; i < 5; i++)
    {
        h = compile(ao_source, sizeof(ao_source) - 1, "PSU AO capture", 0, 0, entries[i], i ? "ps_3_0" : "vs_3_0", 0, 0,
                    &blob, &err);
        if (h < 0 || !blob)
        {
            gp_compiler_diagnostic(err, "AO compiler: ");
            ms_release(&err);
            ms_release(&blob);
            ao_error(entries[i], h);
            return 0;
        }
        ms_release(&err);
        h = GM(d, i ? 106 : 91, Gshader)(d, GM(blob, 3, GBPointer)(blob), &sh[i]);
        ms_release(&blob);
        if (h < 0 || !sh[i])
        {
            ao_error(entries[i], h);
            return 0;
        }
    }
    return 1;
}
static int ao_states(void* d, void* vs)
{
    static const u32 rs[][2] = {{7, 0},   {8, 3},    {14, 0},  {15, 0},  {22, 1},  {27, 0},  {28, 0},
                                {52, 0},  {136, 1},  {137, 0}, {151, 0}, {152, 0}, {161, 0}, {162, 0xffffffffu},
                                {167, 0}, {168, 15}, {171, 1}, {174, 0}, {185, 0}, {194, 0}, {206, 0}};
    static const u32 ss[][2] = {{1, 3}, {2, 3}, {3, 3}, {5, 1}, {6, 1}, {7, 0}, {10, 1}, {11, 0}};
    for (u32 i = 0; i < COUNT(rs); i++)
        if (GM(d, 57, Gset)(d, rs[i][0], rs[i][1]) < 0)
            return 0;
    for (u32 i = 0; i < 16; i++)
        if (GM(d, 65, Gbind)(d, i, 0) < 0)
            return 0;
    for (u32 j = 0; j < 2; j++)
        for (u32 i = 0; i < COUNT(ss); i++)
            if (GM(d, 69, Gset2)(d, j, ss[i][0], ss[i][1]) < 0)
                return 0;
    return GM(d, 39, Gout)(d, 0) >= 0 && GM(d, 89, GBFVF)(d, 0x102) >= 0 && GM(d, 92, Gout)(d, vs) >= 0;
}
static GHR ao_pass(void* d, void* target, void* geometry, void* raw, void* ps, u32 w, u32 h, const float* c)
{
    GBVertex q[4];
    float x = 1.0f / w, y = 1.0f / h;
    u32 vp[6] = {0, 0, w, h, 0, 0x3f800000u};
    if (GM(d, 65, Gbind)(d, 0, 0) < 0 || GM(d, 65, Gbind)(d, 1, 0) < 0 || GM(d, 37, Gbind)(d, 0, target) < 0 ||
        GM(d, 47, Gout)(d, vp) < 0 || GM(d, 65, Gbind)(d, 0, geometry) < 0 || GM(d, 65, Gbind)(d, 1, raw) < 0 ||
        GM(d, 107, Gout)(d, ps) < 0 || GM(d, 109, GBConst)(d, 0, c, 4) < 0)
        return -1;
    for (u32 i = 0; i < 4; i++)
    {
        q[i].x = (i & 1 ? 1.0f : -1.0f) - x;
        q[i].y = (i & 2 ? -1.0f : 1.0f) + y;
        q[i].z = 0;
        q[i].u = (i & 1) ? 1.0f : 0;
        q[i].v = (i & 2) ? 1.0f : 0;
    }
    return GM(d, 83, Gdrawup)(d, 5, 2, q, sizeof(GBVertex));
}
static void *ao_pending[2], *ao_pending_texture;
static u32 ao_pending_frame = 0xffffffffu;
static void ao_release_pending(void)
{
    for (u32 i = 0; i < 2; i++)
        ms_release(&ao_pending[i]);
    ms_release(&ao_pending_texture);
    ao_pending_frame = 0xffffffffu;
}
/* Cache production shaders and targets by device and dimensions. Captures
   still allocate transient resources for their exact four-phase reference. */
static void *ao_live_dev, *ao_live_sh[5], *ao_live_tex[5], *ao_live_surf[5];
static u32 ao_live_w, ao_live_h, ao_live_fault;
static void ao_live_free(void)
{
    for (u32 i = 0; i < 5; i++)
    {
        ms_release(&ao_live_surf[i]);
        ms_release(&ao_live_tex[i]);
    }
    for (u32 i = 0; i < 5; i++)
        ms_release(&ao_live_sh[i]);
    ao_live_dev = 0;
    ao_live_w = ao_live_h = ao_live_fault = 0;
}
static int ao_live_acquire(void* d, u32 w, u32 h, void** sh, void** tex, void** surf)
{
    if (ao_live_dev != d || ao_live_w != w || ao_live_h != h)
    {
        ao_live_free();
        ao_live_dev = d;
        ao_live_w = w;
        ao_live_h = h;
    }
    if (ao_live_fault)
        return 0;
    if (!ao_live_sh[0])
    {
        if (!ao_compile(d, ao_live_sh))
            goto fail;
        for (u32 i = 0; i < 5; i++)
        {
            if (GM(d, 23, Gtex_create)(d, w, h, 1, 1, (i < 2 || i >= 3) ? 113 : 21, 0, &ao_live_tex[i], 0) < 0 ||
                !ao_live_tex[i] || GM(ao_live_tex[i], 18, Gobj)(ao_live_tex[i], 0, &ao_live_surf[i]) < 0 ||
                !ao_live_surf[i])
                goto fail;
        }
    }
    for (u32 i = 0; i < 5; i++)
    {
        sh[i] = ao_live_sh[i];
        GM(sh[i], 1, GU0)(sh[i]);
    }
    for (u32 i = 0; i < 5; i++)
    {
        tex[i] = ao_live_tex[i];
        surf[i] = ao_live_surf[i];
        GM(tex[i], 1, GU0)(tex[i]);
        GM(surf[i], 1, GU0)(surf[i]);
    }
    return 1;
fail:
    ao_live_free();
    ao_live_dev = d;
    ao_live_w = w;
    ao_live_h = h;
    ao_live_fault = 1;
    g_msg("live GTAO resource setup failed");
    return 0;
}
static int ao_execute(void* d, int in_scene)
{
    void *sh[5] = {0}, *tex[5] = {0}, *surf[5] = {0}, *rt = 0, *ds = 0, *state = 0, *vb = 0, *other = 0;
    float projection[4], c[16] = {0};
    u32 w, h, vp[6], offset = 0, stride = 0, phases = g_capture_modes.active ? 4 : g_ao_phases;
    int live = gp_live_active();
    int begun = 0, changed = 0, ok = 0, restored = 1;
    GHR hr = -1;
    char line[300], *p;
    if (!(g_capture_modes.active && pl_debug == 2) && !live)
        return 0;
    if (g_multithread || g_recording || dn_fault || !dn_draws || dn_frame != g_frames || !dn_tex || dn_dev != d ||
        dn_projection_valid != 1 || !de_projection(dn_projection, projection))
    {
        if (!live)
            g_msg("AO capture skipped: missing or mixed projection/geometry");
        return 0;
    }
    w = (dn_w + 1) / 2;
    h = (dn_h + 1) / 2;
    if (!w || !h)
        return 0;
    if (!live)
    {
        p = put(line, "AO projection");
        for (u32 i = 0; i < 16; i++)
        {
            union
            {
                float f;
                u32 u;
            } v;
            v.f = dn_projection[i];
            p = g_hex(p, " ", v.u);
        }
        g_emit(line, p);
    }
    if (phases != 1 && phases != 2 && phases != 4)
        return 0;
    c[0] = (float)w;
    c[1] = (float)h;
    c[2] = 1.0f / w;
    c[3] = 1.0f / h;
    c[4] = dn_projection[0];
    c[5] = dn_projection[5];
    c[6] = projection[2];
    c[7] = 8;
    c[8] = .75f;
    c[9] = .8f;
    c[10] = (float)dn_w;
    c[11] = (float)dn_h;
    if (live)
    {
        if (!ao_live_acquire(d, w, h, sh, tex, surf))
            goto end;
    }
    else
    {
        if (!ao_compile(d, sh))
            goto end;
        for (u32 i = 0; i < 5; i++)
        {
            hr = GM(d, 23, Gtex_create)(d, w, h, 1, 1, (i < 2 || i == 4) ? 113 : 21, 0, &tex[i], 0);
            if (hr < 0 || !tex[i])
                goto end;
            hr = GM(tex[i], 18, Gobj)(tex[i], 0, &surf[i]);
            if (hr < 0 || !surf[i])
                goto end;
        }
    }
    if (GM(d, 38, Gobj)(d, 0, &rt) < 0 || !rt || GM(d, 40, Gout)(d, &ds) < 0 || GM(d, 48, Gout)(d, vp) < 0 ||
        GM(d, 101, GBGetStream)(d, 0, &vb, &offset, &stride) < 0)
        goto end;
    for (u32 i = 1; i < 4; i++)
    {
        if (GM(d, 38, Gobj)(d, i, &other) >= 0 && other)
            goto end;
        ms_release(&other);
    }
    hr = GM(d, 59, GBStateBlock)(d, 1, &state);
    if (hr < 0 || !state)
        goto end;
    if (!in_scene)
    {
        hr = GM(d, 41, G0)(d);
        if (hr < 0)
            goto end;
        begun = 1;
    }
    changed = 1;
    if (!ao_states(d, sh[0]))
        goto end;
    /* Pack the exact representative FP16 texels once, not averaged depth.
       Horizon and filter now read a dense half-resolution working set. */
    hr = ao_pass(d, surf[4], dn_tex, 0, sh[3], w, h, c);
    if (hr < 0)
        goto end;
    /* Four independent jittered estimates of the SAME geometry snapshot.
       Intermediate running means stay FP16; final diagnostic is RGBA8. */
    for (u32 i = 0; i < phases; i++)
    {
        c[12] = (float)i;
        c[13] = (float)i / phases;
        c[14] = (float)((i * 3) % phases) / phases;
        c[15] = 1.0f / (i + 1);
        hr = ao_pass(d, surf[i + 1 == phases ? 2 : i % 2], tex[4], i ? tex[(i - 1) % 2] : 0, sh[1], w, h, c);
        if (hr < 0)
            goto end;
    }
    hr = ao_pass(d, surf[3], tex[4], tex[2], sh[live ? 4 : 2], w, h, c);
    if (hr < 0)
        goto end;
    ok = 1;
end:
    if (changed)
    {
        if (GM(d, 65, Gbind)(d, 0, 0) < 0)
            restored = 0;
        if (GM(d, 65, Gbind)(d, 1, 0) < 0)
            restored = 0;
        if (ms_restore_pair(d, rt, ds) < 0)
            restored = 0;
        if (ms_restore_block(state) < 0)
            restored = 0;
        if (GM(d, 100, GBSetStream)(d, 0, vb, offset, stride) < 0)
            restored = 0;
        if (GM(d, 47, Gout)(d, vp) < 0)
            restored = 0;
    }
    if (begun && GM(d, 42, G0)(d) < 0)
        restored = 0;
    if (ok && restored)
    {
        ao_release_pending();
        ao_pending[0] = surf[2];
        surf[2] = 0;
        ao_pending[1] = surf[3];
        surf[3] = 0;
        ao_pending_texture = tex[3];
        tex[3] = 0;
        ao_pending_frame = g_frames;
        if (!live)
        {
            p = g_num(put(line, "GTAO executed"), " in_native_scene=", in_scene);
            p = g_num(p, " frame=", g_frames);
            p = g_num(p, " w=", w);
            p = g_num(p, " h=", h);
            g_emit(line, g_num(p, " depth_draws=", dn_draws));
        }
    }
    else
    {
        if (!restored)
            dn_fault = 1;
        if (live)
            ao_live_fault = 1;
        ao_error(restored ? "prepare or execute" : "restore state", hr);
    }
    ms_release(&other);
    ms_release(&vb);
    ms_release(&state);
    ms_release(&ds);
    ms_release(&rt);
    for (u32 i = 0; i < 5; i++)
    {
        ms_release(&surf[i]);
        ms_release(&tex[i]);
    }
    for (u32 i = 0; i < 5; i++)
        ms_release(&sh[i]);
    return ok && restored;
}
static void ao_capture(void* d)
{
    char line[300], *p;
    GHR hr;
    if (ao_pending_frame != g_frames)
    {
        ao_release_pending();
        if (!ao_execute(d, 0))
            return;
    }
    HANDLE lib = GetModuleHandleA("d3dx9_33.dll");
    GSaveSurface save = lib ? (GSaveSurface)GetProcAddress(lib, "D3DXSaveSurfaceToFileA") : 0;
    for (u32 i = 0; i < 2; i++)
    {
        hr = save ? save(g_ao_paths[i], 3, ao_pending[i], 0, 0) : -1;
        if (hr >= 0)
            g_ao_ok |= 1u << i;
        else
            DeleteFileA(g_ao_paths[i]);
    }
    p = g_num(put(line, "GTAO capture complete"), " w=", (dn_w + 1) / 2);
    p = g_num(p, " h=", (dn_h + 1) / 2);
    p = g_num(p, " slices=", 4);
    p = g_num(p, " steps=", 6);
    p = g_num(p, " radius=", 8);
    p = g_num(p, " phases=", 4);
    g_emit(line, g_num(p, " exported_mask=", g_ao_ok));
    ao_release_pending();
}
