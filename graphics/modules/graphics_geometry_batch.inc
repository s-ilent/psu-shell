/* Retained prepass path for lit, native programmable and environment
 * geometry. Vertex-only or provenance-guarded textured coverage and
 * non-instanced stream-0 geometry may be retained; native colour and stateful callbacks are never delayed.
 * A zero return means immediate geometry remains eligible; -1 means that
 * packet admission was tried and rejected (do not try the same packet twice). */
#include "geometry_batch_policy.inc"
static u32 rp_geom_queued, rp_geom_batches, rp_geom_draws, rp_geom_peak, rp_geom_failures, rp_geom_stream_reject,
    rp_geom_alpha_reject, rp_geom_vertex_alpha, rp_geom_texture_free,
    rp_geom_texture_alpha, rp_geom_alpha_untagged;
static int fw_texture_slots(void* d,u32 mask);
static u32 rp_geom_family_queued[3], rp_geom_family_draws[3];
static u32 rp_geom_family(u32 kind)
{
    return kind <= RP_CHARACTER ? 0 : rp_world_colour(kind) ? 1 : 2;
}
static int rp_batch_stream0(void* d)
{
    void* decl = 0;
    u32 n = 65, e[130], frequency = 0;
    int ok = 0;
    if (GM(d, 103, Gget)(d, 0, &frequency) < 0 || frequency != 1)
        return 0;
    if (GM(d, 88, Gout)(d, &decl) >= 0 && decl && GM(decl, 4, Gcode)(decl, 0, &n) >= 0 && n >= 2 && n <= 65 &&
        GM(decl, 4, Gcode)(decl, e, &n) >= 0)
        ok = rp_batch_decl(e, n, frequency);
    ms_release(&decl);
    return ok;
}
static int rp_stage_geometry_mode(void* d, u32 type, int base, u32 min, u32 verts, u32 start, u32 count, u32 kind, u32 world,
                             void* shader, int flags,const void* compact)
{
    void *rt = 0, *other = 0;
    GDesc desc;
    u32 vp[6], alpha = 1, before, alpha_mask = 0;
    int ok = 0;
    if (!shader || !gp_live_active() || g_capture_active || g_recording || dn_fault || dn_closed || rp_live_fault ||
        rp_buffer_fault)
        return 0;
    if (GM(d, 58, Gget)(d, 15, &alpha) < 0)
        return 0;
    if (alpha && compact) return 0; /* compact state currently owns opaque-only coverage */
    if (alpha && !rp_batch_alpha_safe(kind, alpha))
    {
        alpha_mask = rp_batch_alpha_texture_mask(kind);
        if (!(flags & 1) && (!alpha_mask || !fw_texture_slots(d, alpha_mask)))
        {
            rp_geom_alpha_reject++;
            if (alpha_mask) rp_geom_alpha_untagged++;
            return 0;
        }
    }
    if (!rp_batch_stream0(d))
    {
        rp_geom_stream_reject++;
        return 0;
    }
    if (GM(d, 38, Gobj)(d, 0, &rt) < 0 || !ms_desc(rt, &desc) || (desc.format != 21 && desc.format != 36) || !desc.w ||
        !desc.h || GM(d, 48, Gout)(d, vp) < 0 || vp[0] || vp[1] || vp[2] != desc.w || vp[3] != desc.h || vp[4] ||
        vp[5] != 0x3f800000u)
        goto end;
    for (u32 i = 1; i < 4; i++)
    {
        if (GM(d, 38, Gobj)(d, i, &other) >= 0 && other)
            goto end;
        ms_release(&other);
    }
    if (dn_frame == g_frames && (dn_w != desc.w || dn_h != desc.h))
        goto end;
    if (rp_frame != g_frames)
    {
        rp_free();
        rp_frame = g_frames;
    }
    before = rp_count;
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    if(compact)rp_record_ex_mode(d,type,base,min,verts,start,count,1,kind,world,compact);
    else
#endif
        rp_record_ex(d, type, base, min, verts, start, count, 1, kind, world);
    if (rp_count == before)
    {
        ok = -1;
        goto end;
    }
    /* Only live geometry RGB/depth is consumed. Keep the original shader
       for vertex-alpha cutouts and if the texture-free variant is unavailable. */
    if (!alpha && !(flags & 2))
    {
        void* fast = rp_batch_opaque_shader(d, rp_geom_family(kind));
        if (fast)
        {
            shader = fast;
            rp_geom_texture_free++;
        }
    }
    else if (alpha)
    {
        if (alpha_mask) rp_geom_texture_alpha++;
        else rp_geom_vertex_alpha++;
    }
    rp_draw[before].texture_guarded = alpha_mask != 0;
    GM(shader, 1, GU0)(shader);
    rp_draw[before].geometry_ps = shader;
    rp_geom_pending++;
    rp_geom_queued++;
    rp_geom_family_queued[rp_geom_family(kind)]++;
    ok = 1;
end:
    ms_release(&other);
    ms_release(&rt);
    return ok;
}
static int rp_stage_geometry_ex(void*d,u32 type,int base,u32 min,u32 verts,u32 start,u32 count,u32 kind,u32 world,void*shader,int flags)
{
    return rp_stage_geometry_mode(d,type,base,min,verts,start,count,kind,world,shader,flags,0);
}
static int rp_stage_geometry(void* d,u32 type,int base,u32 min,u32 verts,u32 start,u32 count,u32 kind,u32 world,void* shader)
{
    return rp_stage_geometry_ex(d,type,base,min,verts,start,count,kind,world,shader,0);
}
/* Flush at an ordering barrier. One attachment pair and one boundary state
 * snapshot for the whole run, rather than one pair for every retained draw.
 * D3DSBT_ALL captures at creation; targets and streams are restored explicitly.
 * All native material draws have already happened, so failure only loses AO. */
static int rp_flush_geometry(void* d)
{
    static const u32 states[][2] = {{27, 0}, {52, 0}, {168, 15}, {194, 0}, {161, 0}, {206, 0}, {28, 0}};
    void *rt = 0, *ds = 0, *vb = 0, *ib = 0, *state = 0, *other = 0;
    GDesc desc;
    u32 vp[6], full[6], off = 0, stride = 0, draws = 0, family_draws[3] = {0};
    int touched = 0, ok = 0, restored = 1;
    if (!rp_geom_pending)
        return 1;
    if (rp_frame != g_frames || dn_fault || dn_closed || !gp_live_active())
        goto end;
    if (GM(d, 38, Gobj)(d, 0, &rt) < 0 || rt != rp_target || !ms_desc(rt, &desc) || GM(d, 40, Gout)(d, &ds) < 0 ||
        !ds || ds != rp_native_depth || GM(d, 48, Gout)(d, vp) < 0)
        goto end;
    if (!desc.w || !desc.h || (dn_frame == g_frames && (dn_w != desc.w || dn_h != desc.h)))
        goto end;
    for (u32 i = 1; i < 4; i++)
    {
        if (GM(d, 38, Gobj)(d, i, &other) >= 0 && other)
            goto end;
        ms_release(&other);
    }
    if (GM(d, 101, GBGetStream)(d, 0, &vb, &off, &stride) < 0 || GM(d, 105, Gout)(d, &ib) < 0 ||
        GM(d, 59, GBStateBlock)(d, 1, &state) < 0 || !state || !dn_alloc(d, desc.w, desc.h))
        goto end;
    full[0] = full[1] = full[4] = 0;
    full[2] = desc.w;
    full[3] = desc.h;
    full[5] = 0x3f800000u;
    touched = 1;
    if (ms_pair(d, dn_surf, dn_depth) < 0 || GM(d, 47, Gout)(d, full) < 0)
        goto end;
    if (dn_frame != g_frames)
    {
        if (GM(d, 43, Gclear)(d, 0, 0, 3, 0, 1.0f, 0) < 0)
            goto end;
        dn_frame = g_frames;
        dn_draws = 0;
        dn_projection_valid = 0;
    }
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    rp_compact_cache_reset();
#endif
    for (u32 i = 0; i < rp_count; i++)
    {
        const struct RPDraw* q = &rp_draw[i];
        if (!q->geometry_ps)
            continue;
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
        if(rp_compact[i].valid)
        {
            if(!rp_compact_bind(d,q,q->geometry_ps,0,0)||GM(d,82,Gdrawidx)(d,q->type,q->base,q->min,q->verts,q->start,q->count)<0)goto end;
            rp_compact_geometry++;dn_draws++;draws++;family_draws[rp_geom_family(q->material)]++;
            dn_projection_record_value(full,rp_compact[i].projection);
            continue;
        }
        rp_compact_cache_reset();
#endif
        if (GM(q->state, 5, G0)(q->state) < 0 || GM(d, 100, GBSetStream)(d, 0, q->vb, q->offset, q->stride) < 0 ||
            GM(d, 104, Gout)(d, q->ib) < 0 || !rp_forward_vertex(d,q) || GM(d, 107, Gout)(d, q->geometry_ps) < 0)
            goto end;
        /* Every staged packet captured the same full-size viewport contract. */
        for (u32 j = 0; j < COUNT(states); j++)
            if (GM(d, 57, Gset)(d, states[j][0], states[j][1]) < 0)
                goto end;
        if (GM(d, 82, Gdrawidx)(d, q->type, q->base, q->min, q->verts, q->start, q->count) < 0)
            goto end;
        dn_draws++;
        draws++;
        family_draws[rp_geom_family(q->material)]++;
        dn_projection_record(d, full);
    }
    ok = draws == rp_geom_pending;
end:
    if (touched)
    {
        if (ms_restore_pair(d, rt, ds) < 0)
            restored = 0;
        if (ms_restore_block(state) < 0)
            restored = 0;
        if (GM(d, 100, GBSetStream)(d, 0, vb, off, stride) < 0)
            restored = 0;
        if (GM(d, 104, Gout)(d, ib) < 0)
            restored = 0;
        if (GM(d, 47, Gout)(d, vp) < 0)
            restored = 0;
    }
    for (u32 i = 0; i < rp_count; i++)
        ms_release(&rp_draw[i].geometry_ps);
    rp_geom_pending = 0;
    ms_release(&other);
    ms_release(&state);
    ms_release(&ib);
    ms_release(&vb);
    ms_release(&ds);
    ms_release(&rt);
    if (ok && restored)
    {
        for (u32 i = 0; i < 3; i++)
            rp_geom_family_draws[i] += family_draws[i];
        rp_geom_batches++;
        rp_geom_draws += draws;
        if (draws > rp_geom_peak)
            rp_geom_peak = draws;
        return 1;
    }
    rp_geom_failures++;
    dn_error(restored ? "retained geometry batch failed" : "retained geometry batch restoration failed");
    if (!restored)
        pl_fault = 1;
    return 0;
}
