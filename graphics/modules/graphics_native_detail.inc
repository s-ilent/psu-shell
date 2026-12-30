/* Native x86 CALL [register+disp32] hooks. Original arguments including this
 * are already on the stack; stdcall wrappers return the original HRESULT.
 * No COM object is modified. Only explicit, reference-guarded sites. */
void* _ReturnAddress(void);
#pragma intrinsic(_ReturnAddress)
#define GD_SITE_ADDRESS ((u32)_ReturnAddress() - 5u)
#include "graphics_shader_names.inc"
#include "graphics_render_bucket.inc"
static u32 gd_name_owner;
static void* gd_name_objects[2][19];
#include "graphics_native_shader.inc"
#include "graphics_native_scene_geometry.inc"
static void ns_report(void)
{
    char b[768], *p = g_num(put(b, "native shader replacement"), " draws=", ns_draws);
    p = g_num(p, " compiles=", ns_compiles);
    p = g_num(p, " discovered=", ns_discovered);
    p = g_hex(p, " replaced_slots=", ns_replaced_slots);
    p = g_hex(p, " pair_faults=", ns_slot_faults);
    p = g_num(p, " unmatched=", ns_unmatched);
    p = g_num(p, " fallback=", ns_fallback);
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    p = g_num(p, " shared_draws=", ns_shared_draws);
    p = g_num(p, " native_pixel_lit=", ns_pixel_draws);
    p = g_num(p, " reference_draws=", ns_draws - ns_shared_draws);
    p = g_hex(p, " shared_pair_faults=", ns_shared_slot_faults);
    p = g_num(p, " shared_rejects=", ns_shared_rejects);
    p = g_num(p, " archive_only_draws=", ns_archive_draws);
    p = g_num(p, " fog_draws=", ns_fog_draws);
    p = g_num(p, " fog_rejects=", ns_fog_rejects);
    p = g_hex(p, " fog_pair_faults=", ns_fog_slot_faults);
    p = g_hex(p, " fog_ao_faults=", ns_ao_fog_faults);
#endif
    p = g_num(p, " fault=", ns_fault);
    p = g_num(p, " normal_geometry=", ns_ao_geometry_draws - ns_ao_baked_geometry_draws);
    p = g_num(p, " baked_geometry=", ns_ao_baked_geometry_draws);
    p = g_num(p, " baked_ao_draws=", rp_live_baked_draws);
    p = g_hex(p, " native_ao_kinds=", rp_live_native_mask);
    g_emit(b, g_num(p, " scene_ao_fault=", ns_ao_faults));
}
static void gd_name_record(void** out, int pixel)
{
    u32 owner = *(u32*)0xd610b0u, i, j;
    int idx = gd_name_index(owner, (u32)out, pixel);
    if (idx < 0)
        return;
    if (owner != gd_name_owner)
    {
        for (i = 0; i < 2; i++)
            for (j = 0; j < 19; j++)
                gd_name_objects[i][j] = 0;
        gd_name_owner = owner;
    }
    ns_forget_slot(idx);
    gd_name_objects[pixel][idx] = *out;
    if (g_limit)
    {
        char b[200], *p = g_hex(put(b, "shader_name"), " ptr=", (u32)*out);
        p = g_num(p, " index=", idx);
        p = g_num(p, " pixel=", pixel);
        g_emit(b, put(put(p, " name="), gd_names[idx]));
    }
}
static const char* gd_name(void* o, int pixel)
{
    u32 i;
    if (!o || !gd_name_owner || *(u32*)0xd610b0u != gd_name_owner)
        return "unknown";
    for (i = 0; i < 19; i++)
        if (gd_name_objects[pixel][i] == o)
            return gd_names[i];
    return "unknown";
}
static u32 gd_shader_frame = 0xffffffffu, gd_shader_n;
static void* gd_seen[512];
static void gd_shader(const char* kind, void* obj)
{
    u32 i;
    if (!obj)
        return;
    if (gd_shader_frame != g_frames)
    {
        gd_shader_frame = g_frames;
        gd_shader_n = 0;
    }
    for (i = 0; i < gd_shader_n; i++)
        if (gd_seen[i] == obj)
            return;
    if (gd_shader_n < COUNT(gd_seen))
    {
        gd_seen[gd_shader_n++] = obj;
        g_shader_log(kind, obj);
    }
}
static char* gd_surface(char* p, void* s, const char* w, const char* h, const char* fmt, const char* ms)
{
    GDesc d;
    if (s && GM(s, 12, Gout)(s, &d) >= 0)
    {
        p = g_num(p, w, d.w);
        p = g_num(p, h, d.h);
        p = g_num(p, fmt, d.format);
        p = g_num(p, ms, d.ms);
    }
    return p;
}
static void gd_release(void* o)
{
    if (o)
        GM(o, 2, GU0)(o);
}
/* Query the actual legacy material contract, not just the FVF (which may
 * be a stale or partial representation when a declaration is bound). */
static void gd_fixed(void* d, u32 site, void* vs, void* ps)
{
    static const u32 rs[] = {137, 139, 141, 142, 143, 145, 146, 147, 148, 151, 167, 15, 24, 25, 27, 19, 20, 171, 28};
    static const u32 ts[] = {1, 2, 3, 4, 5, 6, 11, 24, 26, 27, 28, 32};
    u32 i, j, val, n = 65;
    u32 elems[130];
    void* decl = 0;
    char b[2048], *p;
    Gget get = GM(d, 58, Gget);
    Gget2 getts = GM(d, 66, Gget2);
    if (!g_fixed_trace || (vs && ps))
        return;
    p = g_hex(put(b, "fixed_function"), " site=", site);
    p = g_num(p, " fixed_vs=", !vs);
    p = g_num(p, " fixed_ps=", !ps);
    for (i = 0; i < COUNT(rs); i++)
    {
        val = 0;
        if (get(d, rs[i], &val) >= 0)
        {
            p = g_num(p, " r", rs[i]);
            p = g_hex(p, "=", val);
        }
    }
    for (j = 0; j < 4; j++)
        for (i = 0; i < COUNT(ts); i++)
        {
            val = 0;
            if (getts(d, j, ts[i], &val) >= 0)
            {
                p = g_num(p, " t", j);
                p = g_num(p, "_", ts[i]);
                p = g_hex(p, "=", val);
            }
        }
    g_emit(b, p);
    if (GM(d, 88, Gout)(d, &decl) >= 0 && decl)
    {
        if (GM(decl, 4, Gcode)(decl, 0, &n) >= 0 && n > 0 && n <= 65 && GM(decl, 4, Gcode)(decl, elems, &n) >= 0 &&
            n <= 65)
        {
            p = g_hex(put(b, "vertex_decl"), " ptr=", (u32)decl);
            p = g_num(p, " count=", n);
            for (i = 0; i < n; i++)
            {
                p = g_hex(p, " e=", elems[2 * i]);
                p = g_hex(p, ":", elems[2 * i + 1]);
            }
            g_emit(b, p);
        }
        gd_release(decl);
    }
}
static GHR gd_draw_result(GHR h, u32 site)
{
    if (h < 0)
    {
        g_draw_failures++;
        if (g_trace())
        {
            char b[100], *p = g_hex(put(b, "draw_failure"), " site=", site);
            g_emit(b, g_hex(p, " hr=", (u32)h));
        }
    }
    return h;
}
#include "graphics_lighting_trace.inc"
static void gd_snapshot(void* d, u32 site, u32 type, u32 count, u32 stride, const char* draw_kind)
{
    void *vs = 0, *ps = 0, *rt = 0, *ds = 0, *tex[4];
    u32 alpha = 0, blend = 0, z = 0, src = 0, dst = 0, zw = 0, op = 0, min = 0, mip = 0, af = 0, fvf = 0, aa = 0,
        mask = 0, i;
    char b[1250], *p;
    Gget get = GM(d, 58, Gget);
    Gget2 sampler = GM(d, 68, Gget2);
    if (!gp_active(d) || !render_scene_open)
        return;
    g_draws++;
    if (!g_trace())
        return;
    GM(d, 93, Gout)(d, &vs);
    GM(d, 108, Gout)(d, &ps);
    GM(d, 38, Gobj)(d, 0, &rt);
    GM(d, 40, Gout)(d, &ds);
    for (i = 0; i < 4; i++)
    {
        tex[i] = 0;
        GM(d, 64, Gobj)(d, i, &tex[i]);
    }
    get(d, 15, &alpha);
    get(d, 27, &blend);
    get(d, 7, &z);
    get(d, 14, &zw);
    get(d, 19, &src);
    get(d, 20, &dst);
    get(d, 171, &op);
    sampler(d, 0, 6, &min);
    sampler(d, 0, 7, &mip);
    sampler(d, 0, 10, &af);
    GM(d, 90, Gout)(d, &fvf);
    get(d, 161, &aa);
    get(d, 162, &mask);
    if (dn_closed && dn_frame == g_frames && z && zw && (fvf & 0x400eu) != 4)
    {
        GDesc rdesc;
        if (rt && ms_desc(rt, &rdesc) && (rdesc.format == 21 || rdesc.format == 36) && rdesc.w == dn_w &&
            rdesc.h == dn_h)
            dn_late++;
    }
    gd_shader("observed_vs", vs);
    gd_shader("observed_ps", ps);
    p = g_hex(put(b, "draw_state"), " site=", site);
    p = g_hex(p, " vs=", (u32)vs);
    p = g_hex(p, " ps=", (u32)ps);
    p = put(put(p, " vs_name="), gd_name(vs, 0));
    p = put(put(p, " ps_name="), gd_name(ps, 1));
    p = g_hex(p, " rt=", (u32)rt);
    p = g_hex(p, " depth=", (u32)ds);
    p = gd_surface(p, rt, " rt_w=", " rt_h=", " rt_fmt=", " rt_ms=");
    p = gd_surface(p, ds, " depth_w=", " depth_h=", " depth_fmt=", " depth_ms=");
    p = g_hex(p, " tex0=", (u32)tex[0]);
    p = g_hex(p, " tex1=", (u32)tex[1]);
    p = g_hex(p, " tex2=", (u32)tex[2]);
    p = g_hex(p, " tex3=", (u32)tex[3]);
    for (i = 0; i < 4; i++)
    {
        GDesc td;
        void* surf = 0;
        static const char* names[] = {" tex0_surface=", " tex1_surface=", " tex2_surface=", " tex3_surface="};
        if (tex[i] && GM(tex[i], 10, GU0)(tex[i]) == 3 &&
            ((GHR(WIN*)(void*, u32, GDesc*))GVT(tex[i])[17])(tex[i], 0, &td) >= 0 && (td.usage & 1) &&
            GM(tex[i], 18, Gobj)(tex[i], 0, &surf) >= 0 && surf)
        {
            p = g_hex(p, names[i], (u32)surf);
            gd_release(surf);
        }
    }
    p = g_num(p, " alpha_test=", alpha);
    p = g_num(p, " blend=", blend);
    p = g_num(p, " z=", z);
    p = g_num(p, " zwrite=", zw);
    p = g_num(p, " src=", src);
    p = g_num(p, " dst=", dst);
    p = g_num(p, " blend_op=", op);
    p = g_num(p, " min=", min);
    p = g_num(p, " mip=", mip);
    p = g_num(p, " af=", af);
    p = g_hex(p, " fvf=", fvf);
    p = g_num(p, " msaa_enabled=", aa);
    p = g_hex(p, " msaa_mask=", mask);
    p = gr_append(p);
    g_emit(b, p);
    p = g_hex(put(b, draw_kind), " site=", site);
    p = g_num(p, " type=", type);
    p = g_num(p, " primitives=", count);
    g_emit(b, g_num(p, " stride=", stride));
    gd_fixed(d, site, vs, ps);
    gl_capture(d, site, fvf, vs, ps, z);
    gd_release(vs);
    gd_release(ps);
    gd_release(rt);
    gd_release(ds);
    for (i = 0; i < 4; i++)
        gd_release(tex[i]);
}
#include "graphics_boundary_guard.inc"
#include "graphics_opaque_geometry_shader.inc"
#include "graphics_geometry_batch.inc"
#include "graphics_forward_shadow.inc"
#include "graphics_forward_executor.inc"
static void gp_opaque_boundary(void* d, u32 category)
{
    GPBoundary saved;
    if (!gp_active(d) || !render_scene_open || ms_scene_lost || category != *(volatile u32*)0x96d1c0u)
        return;
    if (!rp_flush_geometry(d))
    {
        gt_end(GT_OPAQUE);
        fw_drain(d,0);
        return;
    }
    gt_end(GT_OPAQUE);
    /* Snapshot just before the native soft-particle bucket, independently of AO. */
    if(category==21&&sp_direct)sp_depth_capture(d);
    if (!gp_geometry_active() || dn_closed || dn_frame != g_frames || !dn_draws || dn_fault ||
        dn_projection_valid != 1 || !gp_scene_a(d))
    {fw_drain(d,0); return;}
    dn_closed = 1;
    if (!g_capture_modes.active && (!gp_live_active() || !rp_count))
    {
        fw_drain(d,0);
        rp_release_packets();
        return;
    }
    if (!gp_boundary_save(d, &saved))
    {
        fw_drain(d,0);
        rp_release_packets();
        return;
    }
    if (g_capture_modes.active)
    {
        if (ao_execute(d, 1))
        {
            g_msg("GTAO opaque boundary ready");
            rp_execute(d);
        }
    }
    else
    {
        int ao_ok;
        gt_begin(GT_AO);
        ao_ok = ao_execute(d, 1);
        gt_end(GT_AO);
        gt_begin(GT_REPLAY);
        if (ao_ok) rp_execute_live(d);
        fw_drain(d,ao_ok&&!rp_live_fault&&!dn_fault&&!ms_scene_lost);
        rp_release_packets();
        gt_end(GT_REPLAY);
    }
    if (!gp_boundary_restore(d, &saved))
    {
        dn_fault = pl_fault = rp_live_fault = 1;
        g_msg("opaque boundary recovery failed; auxiliary passes disabled");
    }
}
/* Only replace the verified draw-only virtual call; pending update or disable
 * bits belong to the native wrapper and must still execute normally. */
static int gp_dof_callback(void* d, u32 category, u32 method, u32 owner)
{
    if (!df_mode || category != 39)
        return 0;
    df_note(DF_NOTE_BUCKET, "DoF: bucket 39 callback observed");
    if (category != *(volatile u32*)0x96d1c0u) {
        df_note(DF_NOTE_BUCKET_ID, "DoF: dispatcher bucket and native bucket disagree"); return 0;
    }
    if (method != 0x554190u || !owner)
        return 0;
    if (rp_geom_pending) { df_note(DF_NOTE_PENDING, "DoF: retained geometry pending"); return 0; }
    if (*(u32*)owner != 0x8ad758u)
        return 0;
    df_note(DF_NOTE_CALLBACK, "DoF: verified native depth-of-field owner observed");
    if (*(u8*)(owner+9)&5u) { df_note(DF_NOTE_OWNER_FLAGS, "DoF: native owner update/disable flag set"); return 0; }
    return df_run(d);
}
/* Independent post boundary: native DoF may be absent or update-only.
 * Ordered bucket 40 is screen fog; 57-59 are UI. Admit the first later
 * callback, not a Present-time effect, and keep all df_run identity gates. */
static void gp_dof_post_boundary(void* d, u32 category)
{
    if (!df_mode || category < 40 || category > 59 || !gp_active(d) || !render_scene_open)
        return;
    if (!dof_boundary_post(&df_boundary, category, *(volatile u32*)0x96d1c0u,
                           df_mode, df_committed, df_fault)) {
        if (df_boundary.native_drawn)
            df_note(DF_NOTE_NATIVE_DRAW, "DoF: native bucket drew; late fallback suppressed");
        return;
    }
    df_note(DF_NOTE_POST, "DoF: independent post boundary reached");
    if (rp_geom_pending && !rp_flush_geometry(d)) {
        df_note(DF_NOTE_PENDING, "DoF: retained geometry flush failed at post boundary");
        return;
    }
    /* Do not replace this later native callback, even when DoF succeeds. */
    df_run(d);
}
/* First pre-UI callback only. DoF and native atmospheric geometry have
 * already had their ordered opportunities. Never retry after UI starts. */
static void gp_post_boundary(void* d, u32 category)
{
    unsigned ready, before, grade_before;
    if (!post_enter(&gp_post, category, *(volatile u32*)0x96d1c0u))
        return;
    if (!gp_active(d) || !render_scene_open || ms_scene_lost || pw_poisoned ||
        g_capture_modes.active || mt_debug_active() || g_recording)
        return;
    if (rp_geom_pending && !rp_flush_geometry(d)) {
        gp_post.reason=POST_PENDING; return;
    }
    if (!gp_scene_a(d)) {
        gp_post.reason=POST_WRONG_TARGET; return;
    }
    gp_post.reason=POST_DISPATCHED;
    ready = post_actions(gb_enabled && !gb_fault && gb_frame != g_frames,
                         gc_enabled && !gc_fault && gc_frame != g_frames, pw_poisoned);
    if (ready & POST_BLOOM) {
        before=gb_runs;grade_before=gc_runs;gp_post.attempted|=POST_BLOOM;
        gt_begin(GT_BLOOM);
        gb_run(d);
        gt_end(GT_BLOOM);
        if(gb_runs!=before) gp_post.completed|=POST_BLOOM;
        if(gb_linear_attempted)gp_post.attempted|=POST_GRADE;
        if(gc_runs!=grade_before)gp_post.completed|=POST_GRADE;
    }
#if PSU_BLOOM_OPTICAL
    if(!(gb_preview_request&(1u<<DB_GLOW)))gb_glow_release(!pw_poisoned);
#endif
    if ((ready & POST_GRADE) && !(gb_enabled&&gb_view>=2) && gc_frame!=g_frames && !pw_poisoned && !ms_scene_lost) {
        before=gc_runs; gp_post.attempted|=POST_GRADE;
        gt_begin(GT_GRADE);
        gc_run(d);
        gt_end(GT_GRADE);
        if(gc_runs!=before) gp_post.completed|=POST_GRADE;
    }
}
static GHR WIN gd_target(void* d, u32 slot, void* s)
{
    u32 site = GD_SITE_ADDRESS;
    GHR h;
#if PSU_BLOOM_OPTICAL
    int glow_depart=0;
#endif
    fs_flush();
    if (!gp_active(d) || !render_scene_open)
        return GM(d, 37, Gbind)(d, slot, s);
    fw_barrier(d);
#if PSU_BLOOM_OPTICAL
    if(!slot && (site==0x49e2d1u || site==0x49e4deu || site==0x49e4f4u) &&
       !mt_debug_active() && !g_capture_modes.active &&
       s && s!=MS_NATIVE_SURFACE(2) && (!ms_active || s!=ms_color[2])) {
        gb_glow_departures++;
        if(site==0x49e2d1u)gb_glow_bypass_departures++;
        glow_depart=gb_glow_depart(d);
    }
    if(!slot && site==0x49e218u) {
        gb_glow_entries++;gb_glow_release(1);gb_glow_status="entry not admitted";
    }
#endif
    h = ms_switch(d, site, slot, s);
    fw_shadow_target(d,site,slot,s,h);
#if PSU_BLOOM_OPTICAL
    if(!slot && site==0x49e218u && h>=0 && s==MS_NATIVE_SURFACE(2) && !mt_debug_active() && !g_capture_modes.active)
        gb_glow_begin(d);
    if(glow_depart && h>=0 && !ms_scene_lost) {
        gt_begin(GT_GLOW);gb_capture_glow(d);gt_end(GT_GLOW);
        if(gb_glow_valid&&site==0x49e2d1u)gb_glow_bypass_frame=g_frames;
    } else if(glow_depart) gb_glow_status="target switch failed";
#endif
    if (h >= 0 && site == 0x49b497u && slot == 0 && !ms_scene_lost) {
        df_mark_scene(d);
        sp_depth_mark_scene(d);
    }
    if (ms_scene_lost)
        gt_abort_frame();
    if (feature_enabled(FEATURE_SCENE_PRECISION) && !slot)
    {
        if (site == 0x49b497u && scene_bind_logged != render_generation)
        {
            scene_bind_logged = render_generation;
            scene_report_target(d, ms_active ? ms_color[0] : s, h, "bind");
        }
        if (site == 0x49b540u && scene_exit_logged != render_generation)
        {
            scene_exit_logged = render_generation;
            scene_report_target(d, s, h, "exit");
        }
    }
    if (g_trace())
    {
        char b[250], *p = g_hex(put(b, "target"), " site=", site);
        p = g_num(p, " slot=", slot);
        p = g_hex(p, " ptr=", (u32)s);
        if (h >= 0)
        {
            void* actual = 0;
            if (GM(d, 38, Gobj)(d, slot, &actual) >= 0 && actual)
            {
                p = g_hex(p, " actual=", (u32)actual);
                p = gd_surface(p, actual, " w=", " h=", " fmt=", " ms=");
                gd_release(actual);
            }
        }
        g_emit(b, g_hex(p, " hr=", (u32)h));
    }
    return h;
}
static GHR WIN gd_up(void* d, u32 type, u32 count, const void* v, u32 stride)
{
    u32 site = GD_SITE_ADDRESS;
    FSChange c;
    NSChange nc;
    GHR h;
    fw_barrier(d);
    gd_snapshot(d, site, type, count, stride, "draw_up");
    int font = gp_active(d) && render_scene_open && !ms_scene_lost ? fs_begin(d, site, type, count, v, stride, &c) : 0;
    if (font < 0)
        return gd_draw_result((GHR)0x80004005u, site); /* cannot safely submit with unknown state */
    if (font > 0)
    {
        h = GM(d, 83, Gdrawup)(d, type, count, c.draw, stride);
        int restored = fs_end(d, &c);
        if (h >= 0 && restored)
        {
            if (!fs_draws++)
                g_msg("prebaked SDF font active");
        }
        else if (!restored)
        {
            fs_flush();
            h = (GHR)0x80004005u;
        }
        else if (h < 0)
        {
            fs_fault = 1;
            g_msg("SDF draw rejected; native fallback");
            fs_flush();
            h = GM(d, 83, Gdrawup)(d, type, count, v, stride);
        }
    }
    else
    {
        fs_flush();
        int native = gp_active(d) && render_scene_open && !ms_scene_lost ? ns_begin(d, &nc) : 0;
        h = native < 0 ? (GHR)0x80004005u : GM(d, 83, Gdrawup)(d, type, count, v, stride);
        if (native > 0) {
            int result = ns_finish(d, &nc, h);
            if (result > 0) h = GM(d, 83, Gdrawup)(d, type, count, v, stride);
            else if (result < 0) h = (GHR)0x80004005u;
        }
    }
    return gd_draw_result(h, site);
}
static GHR WIN gd_draw(void* d, u32 type, u32 start, u32 count)
{
    u32 site = GD_SITE_ADDRESS;
    NSChange nc;
    fs_flush();
    GHR h;
    fw_barrier(d);
    gd_snapshot(d, site, type, count, 0, "draw");
    int native = gp_active(d) && render_scene_open && !ms_scene_lost ? ns_begin(d, &nc) : 0;
    h = native < 0 ? (GHR)0x80004005u : GM(d, 81, Gdraw)(d, type, start, count);
    if (native > 0) {
        int result = ns_finish(d, &nc, h);
        if (result > 0) h = GM(d, 81, Gdraw)(d, type, start, count);
        else if (result < 0) h = (GHR)0x80004005u;
    }
    return gd_draw_result(h, site);
}
/* Geometry shader must be restored to the real material before recording its
 * retained AO state. Do not bind anything for a closed/faulted pass. */
static int gd_lit_geometry(void* d, u32 type, int base, u32 min, u32 verts, u32 start, u32 count, void* original)
{
    if (dn_closed || dn_fault)
        return 0;
    void* shader = pl_geometry_shader(d);
    u32 before = dn_draws;
    int bound = 0;
    if (shader)
    {
        bound = GM(d, 107, Gout)(d, shader) >= 0;
        if (!bound)
        {
            pl_geometry_fault = 1;
            if (GM(d, 107, Gout)(d, original) < 0)
            {
                pl_fault = dn_fault = 1;
                return 0;
            }
        }
    }
    dn_replay(d, type, base, min, verts, start, count);
    if (bound && GM(d, 107, Gout)(d, original) < 0)
    {
        pl_fault = dn_fault = 1;
        g_msg("lit geometry shader restore failed");
        return 0;
    }
    return dn_draws > before;
}
static GHR WIN gd_idx(void* d, u32 type, int base, u32 min, u32 verts, u32 start, u32 count)
{
    u32 site = GD_SITE_ADDRESS, n = 0;
    fs_flush();
    MeshFilterChange a[8];
    GAChange ac;
    PLChange pc;
    MDChange mc;
    WBChange wc;
    NSChange nc;
    int native = 0, native_geometry = 0, base_world = 0, base_restored = 1, covered = 0, lit = 0, material_view = 0,
        material_restored = 1, deferred = 0;
    GHR h;
    if (!gp_active(d) || !render_scene_open || ms_scene_lost)
        return GM(d, 82, Gdrawidx)(d, type, base, min, verts, start, count);
    /* Only opt-in native mesh sites, never UP/fullscreen passes. Restore actual
     * sampler state before returning to the game's cached state manager. */
    nc.slot = NS_SLOTS;
    nc.pixel_lit = 0;
    u32 bucket = gp_bucket();
    int opaque = bucket == 5 || bucket == 12 || bucket == 13;
    SPChange soft_state = {0};
    if (opaque && gt_active)
        gt_begin(GT_OPAQUE);
    if (!opaque) fw_barrier(d);
    if (mf_live_enabled && (feature_enabled(FEATURE_MESH_FILTER) || feature_enabled(FEATURE_LIVE_GRAPHICS_TEST)) &&
        (type == 4 || type == 5) && gp_scene_a(d))
    {
        mf_prepare(d);
        n = mf_begin(d, a);
    }
    if (type == 4 || type == 5)
        covered = ga_begin(d, &ac);
    gd_snapshot(d, site, type, count, 0, "draw_indexed");
    if (g_capture_modes.active && g_trace())
    {
        u32 fvf = 0, lighting = 0;
        void *vb = 0, *ib = 0;
        u32 offset = 0, stride = 0;
        if (GM(d, 90, Gout)(d, &fvf) >= 0 && (fvf & 0x10) && GM(d, 58, Gget)(d, 137, &lighting) >= 0 && lighting)
        {
            char b[320], *p = g_num(put(b, "material_mesh"), " draw=", g_draws);
            float mat[17];
            GM(d, 101, GBGetStream)(d, 0, &vb, &offset, &stride);
            GM(d, 105, Gout)(d, &ib);
            p = g_hex(p, " vb=", (u32)vb);
            p = g_hex(p, " ib=", (u32)ib);
            p = g_num(p, " offset=", offset);
            p = g_num(p, " stride=", stride);
            p = g_hex(p, " base=", (u32)base);
            p = g_num(p, " min=", min);
            p = g_num(p, " verts=", verts);
            p = g_num(p, " start=", start);
            p = g_num(p, " primitives=", count);
            g_emit(b, p);
            if (GM(d, 50, Gout)(d, mat) >= 0 && g_trace())
            {
                union
                {
                    float f;
                    u32 u;
                } x;
                p = g_num(put(b, "material_values"), " draw=", g_draws);
                for (u32 j = 0; j < 17; j++)
                {
                    x.f = mat[j];
                    p = g_hex(p, " ", x.u);
                }
                g_emit(b, p);
            }
            gd_release(vb);
            gd_release(ib);
        }
    }
    if (type == 4 || type == 5)
    {
        if (mt_debug_active() || !sp_begin(d, bucket, &soft_state))
        {
            lit = pl_begin(d, &pc);
            if (lit)
            {
                if (mt_debug_active())
                {
                    if (opaque)
                        material_view = md_begin(d, &mc);
                }
                else if (opaque && md_begin_lit(d, &mc))
                {
                    material_view = 2;
                }
                else
                    sp_begin_lit(d, bucket, &soft_state);
            }
        }
    }
    if ((type == 4 || type == 5) && pl_candidate_fvf && g_trace())
    {
        char b[280], *p = g_hex(put(b, "perpixel_candidate"), " fvf=", pl_candidate_fvf);
        p = g_num(p, " draw=", g_draws);
        p = g_num(p, " replacement=", lit);
        p = g_num(p, " combiner=", pl_combiner);
        p = g_num(p, " third_op=", pl_third_op);
        p = g_num(p, " reject=", pl_reason);
        p = g_hex(p, " key=", pl_bad_key);
        p = g_hex(p, " actual=", pl_bad_value);
        g_emit(b, g_hex(p, " expected=", pl_bad_want));
    }
    if (!lit && !soft_state.active && (opaque || bucket == 14) && (type == 4 || type == 5))
        base_world = wb_begin(d, &wc);
    if (!lit && !soft_state.active && !base_world)
        native = ns_begin(d, &nc);
    if (native >= 0 && opaque && !covered && !soft_state.active)
    {
        if (base_world) deferred=fw_try_stage(d,type,base,min,verts,start,count,site,&wc);
        else if (lit && material_view!=1) deferred=fw_try_stage_lit(d,type,base,min,verts,start,count,site,bucket,material_view==2);
        else if (native>0) deferred=fw_try_stage_native(d,type,base,min,verts,start,count,site,bucket,&nc);
    }
    if (deferred) h=0;
    else
    {
        if (rp_forward_pending) fw_barrier(d);
        h = native < 0 ? (GHR)0x80004005u : GM(d, 82, Gdrawidx)(d, type, base, min, verts, start, count);
    }
    if (native > 0 && deferred)
    {
        if (!ns_end(d,&nc)) {fw_barrier(d); fw_fault=1; h=(GHR)0x80004005u;}
    }
    else if (native > 0)
    {
        int result = ns_finish(d, &nc, h);
        if (result > 0)
        {
            nc.pixel_lit = 0;
            h = GM(d, 82, Gdrawidx)(d, type, base, min, verts, start, count);
        }
        else if (result < 0)
            h = (GHR)0x80004005u;
    }
    if (!deferred && nc.slot < NS_SLOTS && h >= 0 && opaque && (type == 4 || type == 5) && gp_geometry_active())
    {
        if (covered)
        {
            ga_end(d, &ac);
            covered = 0;
        }
        native_geometry = ns_geometry(d, nc.slot, bucket, type, base, min, verts, start, count, nc.pixel_lit);
    }
    if (base_world)
    {
        base_restored = wb_end(d, &wc);
        if (h >= 0 && base_restored)
        {
            if (!deferred) wb_draws++;
        }
        else if (deferred) {fw_barrier(d); fw_fault=1; h=(GHR)0x80004005u;}
        else if (h < 0 && base_restored)
        {
            wb_faults |= 1u << wc.mode;
            wb_fallback++;
            h = GM(d, 82, Gdrawidx)(d, type, base, min, verts, start, count);
        }
    }
    if (material_view == 1)
    {
        material_restored = md_end(d, &mc);
        if (h >= 0 && material_restored)
            md_draws++;
    }
    if (soft_state.active)
    {
        int restored = sp_end(d, &soft_state);
        if (h < 0 && restored)
        {
            sp_fault = 1;
            h = GM(d, 82, Gdrawidx)(d, type, base, min, verts, start, count);
        }
    }
    if (lit)
    {
        if (!deferred && h >= 0 && gp_geometry_active() && opaque && gp_scene_a(d))
        {
            if (covered)
            {
                ga_end(d, &ac);
                covered = 0;
            }
            int staged = gp_live_active() ? rp_stage_geometry(d, type, base, min, verts, start, count,
                                                              material_view == 2 ? RP_CHARACTER : RP_LIT, bucket == 5,
                                                              pl_geometry_shader(d))
                                          : 0;
            if (staged != 1 && rp_flush_geometry(d) &&
                gd_lit_geometry(d, type, base, min, verts, start, count,
                                material_view == 2 ? md_lit_shader : pl_shader[4]) &&
                !dn_closed && !staged)
            {
                if (bucket == 5 && gp_live_active())
                    rp_record_world(d, type, base, min, verts, start, count,
                                    material_view == 2 ? RP_CHARACTER : RP_LIT);
                else if ((bucket == 12 || bucket == 13) && (gp_live_active() || g_capture_modes.active))
                    rp_record(d, type, base, min, verts, start, count, gp_live_active(), material_view == 2);
            }
        }
        if (material_view == 2)
        {
            material_restored = md_end(d, &mc);
            if (!deferred && h >= 0 && material_restored)
                md_lit_draws++;
        }
        int restored = pl_restore(d, &pc) && material_restored;
        if (deferred && !restored) {fw_barrier(d); fw_fault=1; h=(GHR)0x80004005u;}
        if (h >= 0 && !deferred)
        {
            pl_draws++;
            if (pl_third_op)
                pl_third_draws++;
            if (lit == 2)
                pl_weighted++;
            else
                pl_rigid++;
        }
        else if (h < 0 && !deferred)
        {
            pl_error("replacement draw", h);
            if (restored)
            {
                pl_fallback++;
                h = GM(d, 82, Gdrawidx)(d, type, base, min, verts, start, count);
            }
        }
    }
    if (!deferred && !lit && !native_geometry && base_restored && h >= 0 && gp_geometry_active() && opaque &&
        (type == 4 || type == 5))
    {
        if (covered)
        {
            ga_end(d, &ac);
            covered = 0;
        }
        int named = gd_name_owner && *(u32*)0xd610b0u == gd_name_owner;
        de_replay(d, type, base, min, verts, start, count, named ? gd_name_objects[0][2] : 0,
                  named ? gd_name_objects[1][2] : 0, named ? gd_name_objects[0][4] : 0,
                  named ? gd_name_objects[1][4] : 0);
    }
    if (covered)
        ga_end(d, &ac);
    if (n)
    {
        u32 changed = n;
        while (n)
            mf_restore(d, &a[--n]);
        if (h >= 0 && !mf_fault)
        {
            g_af_samplers += changed;
            g_af_draws++;
            mf_samplers += changed;
            if (++mf_draws == 1)
                mf_log("applied");
        }
    }
    return gd_draw_result(h, site);
}
static GHR WIN gd_state(void* d, u32 state, u32 value)
{
    u32 site = GD_SITE_ADDRESS;
    fs_flush();
    GHR h = GM(d, 57, Gset)(d, state, value);
    if (g_trace())
    {
        char b[120], *p = g_hex(put(b, "state"), " site=", site);
        p = g_num(p, " id=", state);
        p = g_hex(p, " value=", value);
        g_emit(b, g_hex(p, " hr=", (u32)h));
    }
    return h;
}
static GHR WIN gd_sampler(void* d, u32 slot, u32 state, u32 value)
{
    u32 site = GD_SITE_ADDRESS;
    fs_flush();
    GHR h = GM(d, 69, Gset2)(d, slot, state, value);
    if (g_trace())
    {
        char b[150], *p = g_hex(put(b, "sampler"), " site=", site);
        p = g_num(p, " slot=", slot);
        p = g_num(p, " id=", state);
        p = g_hex(p, " value=", value);
        g_emit(b, g_hex(p, " hr=", (u32)h));
    }
    return h;
}
static GHR WIN gd_texture(void* d, u32 slot, void* t)
{
    u32 site = GD_SITE_ADDRESS;
    fs_flush();
    GHR h = GM(d, 65, Gbind)(d, slot, t);
    if (g_trace())
    {
        char b[150], *p = g_hex(put(b, "texture"), " site=", site);
        p = g_num(p, " slot=", slot);
        p = g_hex(p, " ptr=", (u32)t);
        g_emit(b, g_hex(p, " hr=", (u32)h));
    }
    return h;
}
static GHR WIN gd_vs(void* d, void* o)
{
    u32 site = GD_SITE_ADDRESS;
    fs_flush();
    GHR h = GM(d, 92, Gout)(d, o);
    if (g_trace())
    {
        char b[140], *p = g_hex(put(b, "bind_vs"), " site=", site);
        p = g_hex(p, " ptr=", (u32)o);
        g_emit(b, g_hex(p, " hr=", (u32)h));
    }
    return h;
}
static GHR WIN gd_ps(void* d, void* o)
{
    u32 site = GD_SITE_ADDRESS;
    fs_flush();
    GHR h = GM(d, 107, Gout)(d, o);
    if (g_trace())
    {
        char b[140], *p = g_hex(put(b, "bind_ps"), " site=", site);
        p = g_hex(p, " ptr=", (u32)o);
        g_emit(b, g_hex(p, " hr=", (u32)h));
    }
    return h;
}
static GHR WIN gd_depth(void* d, void* s)
{
    u32 site = GD_SITE_ADDRESS;
    GHR h;
    fs_flush();
    fw_barrier(d);
    h = GM(d, 39, Gout)(d, s);
    fw_shadow_depth(site,h);
    if (g_trace())
    {
        char b[250], *p = g_hex(put(b, "depth"), " site=", site);
        p = g_hex(p, " ptr=", (u32)s);
        if (h >= 0)
            p = gd_surface(p, s, " w=", " h=", " fmt=", " ms=");
        g_emit(b, g_hex(p, " hr=", (u32)h));
    }
    return h;
}
static GHR WIN gd_create_vs(void* d, const u32* c, void** o)
{
    GHR h = GM(d, 91, Gshader)(d, c, o);
    if (d == render_device && h >= 0 && o && *o)
    {
        gd_name_record(o, 0);
        g_shader_log("create_vs", *o);
    }
    return h;
}
static GHR WIN gd_create_ps(void* d, const u32* c, void** o)
{
    GHR h = GM(d, 106, Gshader)(d, c, o);
    if (d == render_device && h >= 0 && o && *o)
    {
        gd_name_record(o, 1);
        g_shader_log("create_ps", *o);
    }
    return h;
}
static GHR WIN gd_clear(void* d, u32 n, const void* r, u32 flags, u32 color, float depth, u32 stencil)
{
    fs_flush();
    fw_barrier(d);
    return gp_active(d) ? ms_clear(d, n, r, flags, color, depth, stencil)
                        : GM(d, 43, Gclear)(d, n, r, flags, color, depth, stencil);
}

static void gd_scene_end(void)
{
    void* d = render_device;
    fs_flush();
    if (gp_active(d) && render_scene_open)
    {
        fw_barrier(d);
        ms_finish(d);
    }
    ((void (*)(void))0x49b4d0u)();
}
