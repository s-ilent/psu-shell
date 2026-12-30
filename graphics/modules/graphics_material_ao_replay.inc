/* Same-frame material replay. Native scene draws are never withheld; live
 * replay only replaces provably opaque coverage against native depth.
 * Snapshot indexed packets into private buffers and replay against frozen auxiliary
 * depth, once with AO and once without, using the same shader inputs. */
#include "world_ao_policy.inc"

static struct RPDraw
{
    void *state, *vb, *ib, *geometry_ps;
    u32 offset, stride, type, min, verts, start, count;
    int base;
    u32 alpha_gate, material, world, pixel_lit, forward;
    u32 texture_guarded, replay_skip;
    void* forward_vs;
    float forward_projection[4];
} rp_draw[RP_MAX];
#include "forward_vertex.inc"
static u32 rp_forward_pending, rp_forward_lost;
static u32 rp_world_count, rp_world_colour_count, rp_world_rejects, rp_world_mirror_rejects, rp_live_world_draws;
static u32 rp_world_admitted, rp_world_state_rejects, rp_world_attachment_rejects;
static u32 rp_geom_pending, rp_count, rp_reject, rp_frame = 0xffffffffu, rp_done;
static void *rp_surfaces[2], *rp_target, *rp_native_depth, *rp_live_shader;
static u32 rp_live_fault, rp_live_runs, rp_live_draws, rp_live_skips, rp_live_baked_draws, rp_live_native_mask;
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
#include "native_pixel_constants.inc"
enum {RP_MEASURE_COMPACT_CAPTURE,RP_MEASURE_FULL_CAPTURE,RP_MEASURE_COMPACT_BIND,RP_MEASURE_COUNT};
static struct {GTick ticks[RP_MEASURE_COUNT];u32 calls[RP_MEASURE_COUNT],active;} rp_measure;
static GTick rp_measure_start(void){return rp_measure.active?gt_cpu_now():0;}
static void rp_measure_end(u32 kind,GTick start)
{
    if(start){GTick end=gt_cpu_now();if(end>=start){rp_measure.ticks[kind]+=end-start;rp_measure.calls[kind]++;}}
}
#endif
#include "graphics_compact_packet.inc"
static void rp_release_packets(void)
{
    if (rp_forward_pending) {rp_forward_lost += rp_forward_pending; rp_forward_pending = 0; g_msg("pending forward packets lost at lifecycle boundary");}
    for (u32 i = 0; i < rp_count; i++)
    {
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
        rp_compact_drop(&rp_compact[i]);
#endif
        ms_release(&rp_draw[i].state);
        ms_release(&rp_draw[i].vb);
        ms_release(&rp_draw[i].ib);
        ms_release(&rp_draw[i].geometry_ps);
        ms_release(&rp_draw[i].forward_vs);
    }
    rp_geom_pending = 0;
    rp_count = rp_world_count = rp_world_colour_count = 0;
    rp_bytes = 0;
    ms_release(&rp_target);
    ms_release(&rp_native_depth);
}
static void rp_free(void)
{
    rp_release_packets();
    for (u32 i = 0; i < 2; i++)
        ms_release(&rp_surfaces[i]);
    rp_frame = 0xffffffffu;
    rp_reject = rp_done = 0;
    for (u32 i = 0; i < RP_REASON_COUNT; i++)
        rp_reasons[i] = 0;
}
/* Only overwrite pixels whose original blend is equivalent to replacement.
   SRCALPHA/INVSRCALPHA is allowed only where the shader's alpha is 1. */
static int rp_live_policy(u32 z, u32 zw, u32 func, u32 stencil, u32 mask, u32 blend, u32 src, u32 dst, u32 op,
                          u32 separate, u32* alpha_gate)
{
    *alpha_gate = 0;
    if (z != 1 || !zw || (func != 2 && func != 4) || stencil || mask != 15 || separate)
        return 0;
    if (!blend)
        return 1;
    if (op != 1)
        return 0;
    if (src == 2 && dst == 1)
        return 1;
    if (src == 5 && dst == 6)
    {
        *alpha_gate = 1;
        return 1;
    }
    return 0;
}
static int rp_live_eligible(void* d, u32* alpha_gate, u32 kind)
{
    static const u32 ids[] = {7, 14, 23, 52, 168, 27, 19, 20, 171, 206};
    u32 v[10];
    void* t = 0;
    GDesc desc;
    if (rp_live_fault)
        return 0;
    for (u32 i = 0; i < COUNT(ids); i++)
        if (GM(d, 58, Gget)(d, ids[i], &v[i]) < 0)
            return 0;
    if (kind >= RP_WORLD_COLOUR && v[4] == 7)
        v[4] = 15; /* RGB-only native writes are sufficient for world colour. */
    if (!rp_live_policy(v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], v[8], v[9], alpha_gate))
        return 0;
    /* Dynamic textures can change between submission and replay. */
    for (u32 i = 0; i < rp_diffuse_textures(kind); i++)
    {
        if (GM(d, 64, Gobj)(d, i, &t) < 0)
        {
            ms_release(&t);
            return 0;
        }
        if (t)
        {
            int ok = GM(t, 10, GU0)(t) == 3 && ((GHR(WIN*)(void*, u32, GDesc*))GVT(t)[17])(t, 0, &desc) >= 0 &&
                     !(desc.usage & 0x203);
            ms_release(&t);
            if (!ok)
                return 0;
        }
    }
    return 1;
}
static void rp_record_ex_mode(void* d, u32 type, int base, u32 min, u32 verts, u32 start, u32 count, int live, u32 kind,
                         u32 world,const void* compact)
{
    struct RPDraw* q;
    void *vb = 0, *ib = 0, *state = 0, *copy_vb = 0, *copy_ib = 0;
    u32 offset = 0, stride = 0, alpha_gate = 0, mirrored = 0;
    void *rt = 0, *ds = 0;
    const char* reason = "capacity";
    RPDesc vd, id;
    RPRange range;
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    GTick stamp=rp_measure_start();
#endif
    if (rp_frame != g_frames)
    {
        rp_free();
        rp_frame = g_frames;
    }
    if (!rp_partition_admit(rp_count, rp_world_count, world, kind) || rp_buffer_fault)
        goto fail;
    if (live)
    {
        reason = "live blend/texture contract";
        if (!rp_live_eligible(d, &alpha_gate, kind))
        {
            if (world)
                rp_world_state_rejects++;
            goto fail;
        }
        reason = "live attachments";
        if (GM(d, 38, Gobj)(d, 0, &rt) < 0 || !rt || GM(d, 40, Gout)(d, &ds) < 0 || !ds ||
            (rp_target && (rt != rp_target || ds != rp_native_depth)))
        {
            if (world)
                rp_world_attachment_rejects++;
            goto fail;
        }
    }

    reason = "vertex stream";
    if (GM(d, 101, GBGetStream)(d, 0, &vb, &offset, &stride) < 0 || !stride)
        goto fail;
    reason = "index stream";
    if (GM(d, 105, Gout)(d, &ib) < 0)
        goto fail;
    reason = "upload mirror";
    if (gu_mirror(d, vb, 6, &copy_vb, &vd) && gu_mirror(d, ib, 7, &copy_ib, &id))
    {
        vd.usage &= ~8u;
        id.usage &= ~8u; /* bounds only: mirrors are complete native uploads */
        mirrored = rp_range(&range, &vd, &id, offset, stride, type, base, min, verts, start, count) &&
                   gu_mirror_coverage(d, copy_vb, &vd, range.vertex_offset, range.vertex_bytes, stride, verts) &&
                   gu_mirror_coverage(d, copy_ib, &id, range.index_offset, range.index_bytes, 0, 0);
    }
    if (!mirrored)
    {
        ms_release(&copy_vb);
        ms_release(&copy_ib);
        if (live)
        {
            if (world)
                rp_world_mirror_rejects++;
            goto fail;
        }
        reason = "readable geometry snapshot";
        if (!rp_snapshot(d, vb, ib, offset, stride, type, base, min, verts, start, count, &copy_vb, &copy_ib))
        {
            if (rp_reason < RP_REASON_COUNT)
                rp_reasons[rp_reason]++;
            goto fail;
        }
    }
    reason = "state block creation";
    if(compact)
    {
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
        if(!rp_compact_capture(d,&rp_compact[rp_count],kind,(const RPCompactInput*)compact))goto fail;
#else
        goto fail;
#endif
    }
    else if (GM(d, 59, GBStateBlock)(d, 1, &state) < 0 || !state)
        goto fail;
    /* CreateStateBlock(D3DSBT_ALL) already captures current state. */
    if (live && !rp_target)
    {
        rp_target = rt;
        rt = 0;
        rp_native_depth = ds;
        ds = 0;
    }

    q = &rp_draw[rp_count++];
    q->state = state;
    q->vb = copy_vb;
    q->ib = copy_ib;
    q->geometry_ps = 0;
    q->offset = mirrored ? offset : 0;
    q->stride = stride;
    q->type = type;
    q->base = mirrored ? base : 0;
    q->min = mirrored ? min : 0;
    q->verts = verts;
    q->start = mirrored ? start : 0;
    q->count = count;
    q->alpha_gate = alpha_gate;
    q->material = kind;
    q->pixel_lit = compact!=0;
    q->forward = 0;
    q->texture_guarded = q->replay_skip = 0;
    q->forward_vs = 0;
    q->world = world;
    rp_world_count += world != 0;
    rp_world_admitted += world != 0;
    rp_world_colour_count += rp_world_needs_scene(kind);
    ms_release(&rt);
    ms_release(&ds);
    ms_release(&vb);
    ms_release(&ib);
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    rp_measure_end(compact?RP_MEASURE_COMPACT_CAPTURE:RP_MEASURE_FULL_CAPTURE,stamp);
#endif
    return;
fail:
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    rp_measure_end(compact?RP_MEASURE_COMPACT_CAPTURE:RP_MEASURE_FULL_CAPTURE,stamp);
#endif
    rp_reject++;
    if (world)
        rp_world_rejects++;
    if (!live)
    {
        char b[160];
        g_emit(b, put(put(b, "packet rejection: "), reason));
    }
    ms_release(&rt);
    ms_release(&ds);
    ms_release(&state);
    ms_release(&vb);
    ms_release(&ib);
    ms_release(&copy_vb);
    ms_release(&copy_ib);
}
static void rp_record_ex(void*d,u32 type,int base,u32 min,u32 verts,u32 start,u32 count,int live,u32 kind,u32 world)
{
    rp_record_ex_mode(d,type,base,min,verts,start,count,live,kind,world,0);
}
static void rp_record(void* d, u32 type, int base, u32 min, u32 verts, u32 start, u32 count, int live, int material)
{
    rp_record_ex(d, type, base, min, verts, start, count, live, material ? RP_CHARACTER : RP_LIT, 0);
}
static void rp_record_world(void* d, u32 type, int base, u32 min, u32 verts, u32 start, u32 count, unsigned kind)
{
    rp_record_ex(d, type, base, min, verts, start, count, 1, kind, 1);
}
static int rp_compile(void* d, void** out, int live)
{
    GBCompile compile = gb_get_compiler();
    void *blob = 0, *err = 0;
    GHR hr = -1;
    if (!compile)
        return 0;
    hr = compile(pl_ps_source, sizeof(pl_ps_source) - 1, "PSU material AO", 0, 0, live ? "LitAOReplacePS" : "LitAOPS",
                 "ps_3_0", 0, 0, &blob, &err);
    if (hr < 0 || !blob)
    {
        gp_compiler_diagnostic(err, "material AO compiler: ");
        goto end;
    }
    hr = GM(d, 106, Gshader)(d, GM(blob, 3, GBPointer)(blob), out);
end:
    ms_release(&blob);
    ms_release(&err);
    return hr >= 0 && *out;
}
static int rp_one(void* d, const struct RPDraw* q, void* shader, int use_ao, const u32* vp, const float* grid)
{
    static const u32 ss[][2] = {{1, 3}, {2, 3}, {3, 3}, {5, 1}, {6, 1}, {7, 0}, {10, 1}, {11, 0}};
    float debug[4];
    if (GM(q->state, 5, G0)(q->state) < 0 || GM(d, 100, GBSetStream)(d, 0, q->vb, q->offset, q->stride) < 0 ||
        GM(d, 104, Gout)(d, q->ib) < 0 || GM(d, 47, Gout)(d, (void*)vp) < 0)
        return 0;
    /* Compare against the already completed single-sample geometry depth. */
    if (GM(d, 57, Gset)(d, 7, 1) < 0 || GM(d, 57, Gset)(d, 14, 0) < 0 || GM(d, 57, Gset)(d, 23, 3) < 0 ||
        GM(d, 57, Gset)(d, 52, 0) < 0 || GM(d, 57, Gset)(d, 161, 0) < 0 || GM(d, 110, GBConst)(d, 8, debug, 1) < 0)
        return 0;
    debug[3] = 0;
    if (GM(d, 109, GBConst)(d, 8, debug, 1) < 0)
        return 0;
    if (use_ao)
    {
        const float diagnostic_policy[4] = {0, 0, 0, 0};
        if (GM(d, 109, GBConst)(d, 61, diagnostic_policy, 1) < 0 || GM(d, 107, Gout)(d, shader) < 0 ||
            GM(d, 65, Gbind)(d, 4, ao_pending_texture) < 0 || GM(d, 65, Gbind)(d, 5, dn_tex) < 0 ||
            GM(d, 109, GBConst)(d, 60, grid, 1) < 0)
            return 0;
        for (u32 j = 4; j <= 5; j++)
            for (u32 i = 0; i < COUNT(ss); i++)
                if (GM(d, 69, Gset2)(d, j, ss[i][0], ss[i][1]) < 0)
                    return 0;
    }
    return GM(d, 82, Gdrawidx)(d, q->type, q->base, q->min, q->verts, q->start, q->count) >= 0;
}
static void rp_execute(void* d)
{
    void *rt = 0, *ds = 0, *vb = 0, *ib = 0, *state = 0, *shader = 0, *other = 0;
    u32 offset = 0, stride = 0, vp[6], full[6] = {0, 0, dn_w, dn_h, 0, 0x3f800000u};
    float grid[4] = {(float)dn_w, (float)dn_h, (float)((dn_w + 1) / 2), (float)((dn_h + 1) / 2)};
    u32 touched = 0, ok = 0, restored = 1, draws[2] = {0, 0};
    char b[260], *p;
    if (rp_frame != g_frames || !rp_count || !ao_pending_texture || !dn_depth || dn_fault || rp_buffer_fault)
        goto end;
    if (!rp_compile(d, &shader, 0))
        goto end;
    for (u32 i = 0; i < 2; i++)
        if (GM(d, 28, Gsurface_create)(d, dn_w, dn_h, 21, 0, 0, 0, &rp_surfaces[i], 0) < 0 || !rp_surfaces[i])
            goto end;
    if (GM(d, 38, Gobj)(d, 0, &rt) < 0 || !rt || GM(d, 40, Gout)(d, &ds) < 0 || GM(d, 48, Gout)(d, vp) < 0 ||
        GM(d, 101, GBGetStream)(d, 0, &vb, &offset, &stride) < 0 || GM(d, 105, Gout)(d, &ib) < 0)
        goto end;
    for (u32 i = 1; i < 4; i++)
    {
        if (GM(d, 38, Gobj)(d, i, &other) >= 0 && other)
            goto end;
        ms_release(&other);
    }
    if (GM(d, 59, GBStateBlock)(d, 1, &state) < 0 || !state || GM(state, 4, G0)(state) < 0)
        goto end;
    touched = 1;
    for (u32 j = 0; j < 2; j++)
    {
        if (ms_pair(d, rp_surfaces[j], dn_depth) < 0 || GM(d, 47, Gout)(d, full) < 0 ||
            GM(d, 43, Gclear)(d, 0, 0, 1, 0, 1.0f, 0) < 0)
            goto end;
        for (u32 i = 0; i < rp_count; i++)
        {
            if (!rp_one(d, &rp_draw[i], shader, j, full, grid))
                goto end;
            draws[j]++;
        }
    }
    ok = 1;
end:
    if (touched)
    {
        if (GM(d, 65, Gbind)(d, 4, 0) < 0)
            restored = 0;
        if (GM(d, 65, Gbind)(d, 5, 0) < 0)
            restored = 0;
        if (ms_restore_pair(d, rt, ds) < 0)
            restored = 0;
        if (ms_restore_block(state) < 0)
            restored = 0;
        if (GM(d, 100, GBSetStream)(d, 0, vb, offset, stride) < 0)
            restored = 0;
        if (GM(d, 104, Gout)(d, ib) < 0)
            restored = 0;
        if (GM(d, 47, Gout)(d, vp) < 0)
            restored = 0;
    }
    if (!restored)
    {
        dn_fault = 1;
        pl_fault = 1;
    }
    p = g_num(put(b, "material AO replay"), " retained=", rp_count);
    p = g_num(p, " rejected=", rp_reject);
    p = g_num(p, " snapshot_bytes=", rp_bytes);
    p = g_num(p, " buffer_fault=", rp_buffer_fault);
    p = g_num(p, " baseline=", draws[0]);
    p = g_num(p, " ambient_ao=", draws[1]);
    p = g_num(p, " completed=", ok);
    g_emit(b, g_num(p, " restored=", restored));
    {
        char line[220], *q = put(line, "snapshot failures");
        static const char* labels[] = {" ok=",   " descriptor=", " range=", " budget=", " allocation=",
                                       " read=", " write=",      " index=", " unlock=", " blocked="};
        for (u32 i = 1; i < RP_REASON_COUNT; i++)
            q = g_num(q, labels[i], rp_reasons[i]);
        g_emit(line, q);
    }
    rp_done = ok && restored;
    if (!rp_done)
        for (u32 i = 0; i < 2; i++)
            ms_release(&rp_surfaces[i]);
    rp_release_packets();
    ms_release(&other);
    ms_release(&ib);
    ms_release(&vb);
    ms_release(&state);
    ms_release(&ds);
    ms_release(&rt);
    ms_release(&shader);
}
static void rp_export(void)
{
    if (rp_done && rp_frame == g_frames)
    {
        HANDLE lib = GetModuleHandleA("d3dx9_33.dll");
        GSaveSurface save = lib ? (GSaveSurface)GetProcAddress(lib, "D3DXSaveSurfaceToFileA") : 0;
        for (u32 i = 0; i < 2; i++)
        {
            GHR hr = save ? save(g_material_ao_paths[i], 3, rp_surfaces[i], 0, 0) : -1;
            if (hr >= 0)
                g_material_ao_ok |= 1u << i;
            else
                DeleteFileA(g_material_ao_paths[i]);
        }
    }
    rp_free();
}

/* Live path: native scene already contains the correct baseline. Re-shade
   only eligible pixels at native equal depth before translucent callbacks.
   No depth/stencil write and no second blend of partially transparent pixels. */
#include "graphics_replay_shader_select.inc"
static void rp_live_free(void)
{
    ms_release(&rp_live_shader);
    wa_free();
    rp_live_fault = rp_lit_fault = 0;
}
static int rp_live_one(void* d, const struct RPDraw* q, const u32* vp, const float* grid, void* world_source,
                       u32 multisampled)
{
    static const u32 ss[][2] = {{1, 3}, {2, 3}, {3, 3}, {5, 1}, {6, 1}, {7, 0}, {10, 1}, {11, 0}};
    float debug[4], fog[12], policy[4] = {(float)q->alpha_gate, (float)multisampled, 1, 0};
    void* shader;
    int colour = rp_world_colour(q->material), needs_scene = rp_world_needs_scene(q->material);
    policy[1] = needs_scene ? (float)multisampled : 0;
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    {
        const RPCompact* p=&rp_compact[q-rp_draw];
        if(p->valid)
        {
            if(p->skip)return 2;
            shader=ns_ao_compile_variant(d,q->material,2,2u|(p->fog[3]!=0));
            if(!shader)return 2;
            if(!rp_compact_bind(d,q,shader,1,grid)||GM(d,82,Gdrawidx)(d,q->type,q->base,q->min,q->verts,q->start,q->count)<0)return 0;
            rp_compact_colour++;rp_live_native_mask|=1u<<q->material;return 1;
        }
        rp_compact_cache_reset();
    }
#endif
    if (GM(q->state, 5, G0)(q->state) < 0 || GM(d, 100, GBSetStream)(d, 0, q->vb, q->offset, q->stride) < 0 ||
        GM(d, 104, Gout)(d, q->ib) < 0 || GM(d, 47, Gout)(d, (void*)vp) < 0)
        return 0;
    if (!rp_forward_vertex(d, q)) return 0;
    /* The original material draw is already in the scene. Skip a stale mask
     * instead of overwriting it with unenhanced AO or a stale sidecar. */
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    if (rp_native_material(q->material))
    {
        if (!de_native_fog_read(d, fog))
            return 2;
        if (q->pixel_lit)
        {
            float light[24];
            shader = ns_ao_compile_variant(d, q->material, 2, 2u | (fog[3] != 0));
            if (!shader || !ns_pixel_read(d,light))
                return 2; /* keep the successfully rendered per-pixel colour */
            if (GM(d, 109, GBConst)(d, 80, light, 6) < 0)
                return 0;
        }
        else
            shader = fog[3] != 0 ? ns_ao_fog_shader(d, q->material) : rp_select_shader(d, q->material, world_source != 0);
        if (fog[3] != 0)
        {
            if (!shader)
                return 2;
            if (GM(d, 109, GBConst)(d, 75, fog, 3) < 0 || GM(d, 57, Gset)(d, 28, 0) < 0)
                return 0;
        }
    }
    else
#endif
        shader = rp_select_shader(d, q->material, world_source != 0);
    if (!shader)
        return 2;
    if (colour)
    {
        /* Direct fixed materials evaluate fog after AO, without sampling a
         * resolved scene. Re-read the original captured state before editing. */
        if (!needs_scene && q->forward != 3)
        {
            if (!de_fog_read(d, fog))
                return 2;
            if (GM(d, 109, GBConst)(d, 75, fog, 3) < 0)
                return 0;
        }
        /* Source already contains native fog and shadows. RGB overwrite only;
         * original alpha test and depth equality still determine coverage. */
        if (GM(d, 57, Gset)(d, 168, 7) < 0 || GM(d, 57, Gset)(d, 28, 0) < 0)
            return 0;
        if (needs_scene && (GM(d, 57, Gset)(d, 194, 0) < 0 || GM(d, 65, Gbind)(d, 6, world_source) < 0))
            return 0;
        if (needs_scene)
            for (u32 i = 0; i < COUNT(ss); i++)
                if (GM(d, 69, Gset2)(d, 6, ss[i][0], ss[i][1]) < 0)
                    return 0;
    }
    if (GM(d, 57, Gset)(d, 7, 1) < 0 || GM(d, 57, Gset)(d, 14, 0) < 0 || GM(d, 57, Gset)(d, 23, 3) < 0 ||
        GM(d, 57, Gset)(d, 52, 0) < 0 || GM(d, 57, Gset)(d, 27, 0) < 0 || GM(d, 110, GBConst)(d, 8, debug, 1) < 0)
        return 0;
    debug[3] = 0;
    if (GM(d, 109, GBConst)(d, 8, debug, 1) < 0 || GM(d, 107, Gout)(d, shader) < 0 ||
        GM(d, 65, Gbind)(d, 4, ao_pending_texture) < 0 || GM(d, 65, Gbind)(d, 5, dn_tex) < 0 ||
        GM(d, 109, GBConst)(d, 60, grid, 1) < 0 || GM(d, 109, GBConst)(d, 61, policy, 1) < 0)
        return 0;
    for (u32 j = 4; j <= 5; j++)
        for (u32 i = 0; i < COUNT(ss); i++)
            if (GM(d, 69, Gset2)(d, j, ss[i][0], ss[i][1]) < 0)
                return 0;
    if (GM(d, 82, Gdrawidx)(d, q->type, q->base, q->min, q->verts, q->start, q->count) < 0)
        return 0;
    if (colour)
        wa_draws++;
    if (rp_native_baked(q->material))
        rp_live_baked_draws++;
    if (rp_native_material(q->material))
        rp_live_native_mask |= 1u << q->material;
    return 1;
}
static void rp_execute_live(void* d)
{
    void *rt = 0, *ds = 0, *state = 0, *vb = 0, *ib = 0, *other = 0, *world_source = 0;
    u32 off = 0, stride = 0, vp[6], draws = 0, world_draws = 0, multisampled = 0;
    int touched = 0, ok = 0, restored = 1, scene_ok = 1;
    if (rp_forward_pending == rp_count && rp_count) return;
    float grid[4] = {(float)dn_w, (float)dn_h, (float)((dn_w + 1) / 2), (float)((dn_h + 1) / 2)};
    if (rp_live_fault || rp_buffer_fault || rp_frame != g_frames || !rp_count || ao_pending_frame != g_frames ||
        !ao_pending_texture || !dn_tex || dn_fault)
        goto end;
    if (GM(d, 38, Gobj)(d, 0, &rt) < 0 || rt != rp_target || GM(d, 40, Gout)(d, &ds) < 0 || ds != rp_native_depth ||
        !ds || GM(d, 48, Gout)(d, vp) < 0 || vp[0] || vp[1] || vp[2] != dn_w || vp[3] != dn_h || vp[4] ||
        vp[5] != 0x3f800000u)
        goto end;
    for (u32 i = 1; i < 4; i++)
    {
        if (GM(d, 38, Gobj)(d, i, &other) >= 0 && other)
            goto end;
        ms_release(&other);
    }
    if (GM(d, 101, GBGetStream)(d, 0, &vb, &off, &stride) < 0 || GM(d, 105, Gout)(d, &ib) < 0 ||
        GM(d, 59, GBStateBlock)(d, 1, &state) < 0 || !state || GM(state, 4, G0)(state) < 0)
        goto end;
    touched = 1;
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    rp_compact_cache_reset();
#endif
    if (rp_world_colour_count)
    {
        world_source = wa_scene(d, rt, &scene_ok, &multisampled);
        if (!scene_ok)
            goto end;
    }
    for (u32 i = 0; i < rp_count; i++)
    {
        if (rp_draw[i].forward == 1 || rp_draw[i].forward == 2 || rp_draw[i].replay_skip) continue;
        int result = rp_live_one(d, &rp_draw[i], vp, grid, world_source, multisampled);
        if (!result)
            goto end;
        if (result == 1)
        {
            draws++;
            world_draws += rp_draw[i].world != 0;
        }
    }
    ok = 1;
end:
    if (touched)
    {
        if (GM(d, 65, Gbind)(d, 4, 0) < 0)
            restored = 0;
        if (GM(d, 65, Gbind)(d, 5, 0) < 0)
            restored = 0;
        if (world_source && GM(d, 65, Gbind)(d, 6, 0) < 0)
            restored = 0;
        if (ms_restore_block(state) < 0)
            restored = 0;
        if (GM(d, 100, GBSetStream)(d, 0, vb, off, stride) < 0)
            restored = 0;
        if (GM(d, 104, Gout)(d, ib) < 0)
            restored = 0;
        if (GM(d, 47, Gout)(d, vp) < 0)
            restored = 0;
        if (!ok || !restored)
        {
            rp_live_fault = 1;
            g_msg(restored ? "live AO replay failed; disabled" : "live AO restore failed; disabled");
        }
    }
    if (!restored)
    {
        dn_fault = 1;
        pl_fault = 1;
    }
    if (ok && restored)
    {
        rp_live_draws += draws;
        rp_live_world_draws += world_draws;
        if (!rp_live_runs++)
        {
            char b[180], *p = g_num(put(b, "live material AO active"), " draws=", draws);
            p = g_num(p, " rejected=", rp_reject);
            g_emit(b, g_num(p, " mirrored_uploads=", gu_mirrored));
        }
    }
    else
        rp_live_skips++;
    ms_release(&world_source);
    ms_release(&other);
    ms_release(&ib);
    ms_release(&vb);
    ms_release(&state);
    ms_release(&ds);
    ms_release(&rt);
    if (!rp_forward_pending) rp_release_packets();
}
