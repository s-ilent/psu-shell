/* Reuse the renderer's retained geometry and same-frame AO boundary.
 * Exact original identity is required; baseline SM3 compilation is not. */
static u32 ns_world_candidates, ns_world_state_rejects, ns_world_projection_rejects, ns_world_identity_rejects,
    ns_world_compile_rejects;
static int ns_geometry(void* d, u32 slot, u32 bucket, u32 type, int base, u32 min, u32 verts, u32 start, u32 count, u32 pixel_lit)
{
    void *vs = 0, *ps = 0, *newvs, *newps;
    float proj[16], v[4], old[4];
    u32 kind, before;
    GHR h;
    int touched = 0, restored = 1, done = 0, desert = 0;
    if (slot >= NS_SLOTS || !ns_vs[slot] || !ns_ps[slot] || ns_fault || pl_fault || !gp_live_active() ||
        !gp_geometry_active() || dn_closed || dn_fault || !gp_scene_a(d))
        return 0;
    if (bucket == 5)
        ns_world_candidates++;
    if (slot == 12)
        desert = ns_equal_name(ns_programs[ns_vs[slot] - 1].name, "SceneUserMatCallback_Desert");
    kind = rp_native_kind(slot, desert);
    if (!rp_native_material(kind))
        return 0;
    int fog_ok = pl_state(d, 28, 0);
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    if (!fog_ok)
    {
        float fog[12];
        fog_ok = de_native_fog_read(d, fog);
    }
#endif
    if (!pl_state(d, 7, 1) || !pl_state(d, 14, 1) || !fog_ok)
    {
        if (bucket == 5)
            ns_world_state_rejects++;
        return 0;
    }
    for (u32 i = 0; i < rp_diffuse_textures(kind); i++)
        if (!pl_texture(d, i))
            return 0;
    if (GM(d, 45, Gget)(d, 3, (u32*)proj) < 0 || !de_projection(proj, v))
    {
        if (bucket == 5)
            ns_world_projection_rejects++;
        goto end;
    }
    /* ns_begin just verified this exact pair and ns_end restored it before
       the caller reached this synchronous sidecar. Borrow the retained
       identities; querying both bindings again is redundant. */
    vs=ns_identity[slot][0]; ps=ns_identity[slot][1];
    if (!vs || !ps || !ns_live_pair(slot, vs, ps))
    {
        if (bucket == 5)
            ns_world_identity_rejects++;
        goto end;
    }
    if (!(newvs = ns_ao_compile_variant(d, kind, 0, pixel_lit ? 2 : 0)) || !(newps = ns_ao_compile_variant(d, kind, 1, pixel_lit ? 2 : 0)))
    {
        if (bucket == 5)
            ns_world_compile_rejects++;
        goto end;
    }
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    if(pixel_lit)
    {
        RPCompactInput input={newvs,proj,v};
        if(rp_stage_geometry_mode(d,type,base,min,verts,start,count,kind,bucket==5,newps,2,&input)==1)
            return 1; /* packet owns VS/geometry PS, no redundant live shader bind */
    }
#endif
    if(GM(d,95,GBConst)(d,190,old,1)<0)goto end;
    touched = 1;
    h = GM(d, 94, GBConst)(d, 190, v, 1);
    if (h >= 0)
        h = GM(d, 92, Gout)(d, newvs);
    if (h >= 0)
        h = GM(d, 107, Gout)(d, newps);
    if (h >= 0)
    {
        int staged = rp_stage_geometry_ex(d, type, base, min, verts, start, count, kind, bucket == 5, newps, pixel_lit ? 2 : 0);
        if (staged == 1)
        {
            rp_draw[rp_count - 1].pixel_lit = pixel_lit;
            done = 1;
        }
        else if (rp_flush_geometry(d))
        {
            before = dn_draws;
            dn_replay(d, type, base, min, verts, start, count);
            if (dn_draws > before && !dn_closed)
            {
                done = 1;
                ns_ao_geometry_draws++;
                if (rp_native_baked(kind))
                    ns_ao_baked_geometry_draws++;
                if (!staged)
                {
                    u32 count_before = rp_frame == g_frames ? rp_count : 0;
                    rp_record_ex(d, type, base, min, verts, start, count, 1, kind, bucket == 5);
                    if (rp_count > count_before)
                        rp_draw[rp_count - 1].pixel_lit = pixel_lit;
                }
            }
        }
    }
    else
    {
        ns_ao_disable(kind, 1);
        g_msg("native scene AO geometry bind failed");
    }
end:
    if (touched)
    {
        if (GM(d, 107, Gout)(d, ps) < 0)
            restored = 0;
        if (GM(d, 92, Gout)(d, vs) < 0)
            restored = 0;
        if (GM(d, 94, GBConst)(d, 190, old, 1) < 0)
            restored = 0;
        if (!restored)
        {
            ns_fault = pl_fault = dn_fault = 1;
            g_msg("native scene AO geometry restoration failed");
        }
    }
    return done && restored;
}
