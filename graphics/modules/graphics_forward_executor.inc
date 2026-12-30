/* Ordered forward executor: retain actual baseline state and require the
 * experimental material texture and native shadow dependency contracts. */
#include "graphics_forward_shader.inc"
#include "forward_restore_reserve.inc"
/* Explicit session request. Hook preparation alone never enables deferral. */
static u32 fw_enabled,fw_fault,fw_queued,fw_draws,fw_baseline,fw_runs,fw_barriers;
/* Explicit session-only experiment; the normal configuration remains
 * immediate. Eligibility and state reservation are checked for every suffix. */
static int fw_can_withhold_colour(void){return 1;}
typedef struct {void*d;u32 vp[6];} FWContext;
static int fw_is_pending(void*ctx,u32 i){return rp_draw[i].forward==1;}
static int fw_apply(void*ctx,u32 i){FWContext*c=ctx;void*d=c->d;const struct RPDraw*q=&rp_draw[i];
    return GM(q->state,5,G0)(q->state)>=0&&GM(d,100,GBSetStream)(d,0,q->vb,q->offset,q->stride)>=0&&GM(d,104,Gout)(d,q->ib)>=0&&GM(d,47,Gout)(d,c->vp)>=0;
}
static int fw_bind_ao(void*ctx,u32 i){FWContext*c=ctx;void*d=c->d;const struct RPDraw*q=&rp_draw[i];
    static const u32 ss[][2]={{1,3},{2,3},{3,3},{5,1},{6,1},{7,0},{10,1},{11,0}};
    float grid[4]={(float)dn_w,(float)dn_h,(float)((dn_w+1)/2),(float)((dn_h+1)/2)},policy[4]={0,0,1,1};
    void*shader=fw_shader_material(d,q->material,q->pixel_lit);
    if(!shader||!ao_pending_texture||ao_pending_frame!=g_frames||!dn_tex||dn_frame!=g_frames||dn_fault)return 0;
    /* The real baseline WB constants already contain fog. Preserve native
       depth writes/function, colour mask, alpha test and blend verbatim. */
    if(!rp_forward_vertex(d,q)||GM(d,107,Gout)(d,shader)<0||GM(d,65,Gbind)(d,4,ao_pending_texture)<0||GM(d,65,Gbind)(d,5,dn_tex)<0||GM(d,109,GBConst)(d,60,grid,1)<0||GM(d,109,GBConst)(d,61,policy,1)<0)return 0;
    for(u32 j=4;j<=5;j++)for(u32 k=0;k<COUNT(ss);k++)if(GM(d,69,Gset2)(d,j,ss[k][0],ss[k][1])<0)return 0;
    return 1;
}
static int fw_draw(void*ctx,u32 i){FWContext*c=ctx;void*d=c->d;const struct RPDraw*q=&rp_draw[i];return GM(d,82,Gdrawidx)(d,q->type,q->base,q->min,q->verts,q->start,q->count)>=0;}
static void fw_complete(void*ctx,u32 i,int ao){
    (void)ctx;rp_forward_pending--;
    if(ao==1){rp_draw[i].forward=2;fw_draws++;}
    else if(!ao){rp_draw[i].forward=3;fw_baseline++;}
    else {rp_draw[i].forward=2;rp_forward_lost++;fw_fault=1;}
}
#include "forward_pending.inc"
static int fw_drain(void*d,int ao){
    void *rt=0,*ds=0,*vb=0,*ib=0;u32 off=0,stride=0;
    FWContext c={0};int ok=0,touched=0,restored=1;c.d=d;
    if(!rp_forward_pending)return 1;
    if(ms_scene_lost||rp_frame!=g_frames||GM(d,38,Gobj)(d,0,&rt)<0||rt!=rp_target||GM(d,40,Gout)(d,&ds)<0||ds!=rp_native_depth||GM(d,48,Gout)(d,c.vp)<0||GM(d,101,GBGetStream)(d,0,&vb,&off,&stride)<0||GM(d,105,Gout)(d,&ib)<0||!fw_restore_capture(d))goto end;
    if(c.vp[0]||c.vp[1]||c.vp[2]!=dn_w||c.vp[3]!=dn_h||c.vp[4]||c.vp[5]!=0x3f800000u)ao=0;
    /* Use the packet's original full viewport rather than an intervening
       caller's viewport. Restore the caller's own viewport after execution. */
    {GDesc desc;u32 saved[6];for(u32 j=0;j<6;j++)saved[j]=c.vp[j];
     if(!ms_desc(rt,&desc)||!desc.w||!desc.h)goto end;
     c.vp[0]=c.vp[1]=c.vp[4]=0;c.vp[2]=desc.w;c.vp[3]=desc.h;c.vp[5]=0x3f800000u;
     touched=1;ok=fw_run_suffix(0,rp_count,ao&&!fw_fault,&c);
     if(!fw_restore_apply())restored=0;if(GM(d,100,GBSetStream)(d,0,vb,off,stride)<0)restored=0;if(GM(d,104,Gout)(d,ib)<0)restored=0;if(GM(d,47,Gout)(d,saved)<0)restored=0;
    }
 end:
    if(rp_forward_pending){for(u32 j=0;j<rp_count;j++)if(rp_draw[j].forward==1)fw_complete(&c,j,-1);}
    fw_restore_drop();ms_release(&ib);ms_release(&vb);ms_release(&ds);ms_release(&rt);
    if(!ok||!restored){fw_fault=1;fw_enabled=0;g_msg(restored?"forward submission failed; native path latched":"forward state restoration failed; native path latched");}
    if(!restored)pl_fault=dn_fault=1;
    if(touched)fw_runs++;
    return ok&&restored;
}
static void fw_barrier(void*d){
    if((!rp_forward_pending&&!rp_geom_pending)||!gp_active(d)||!render_scene_open||ms_scene_lost)return;
    if(rp_forward_pending){fw_barriers++;if(rp_geom_pending)rp_flush_geometry(d);fw_drain(d,0);}
    else if(rp_geom_pending)rp_flush_geometry(d);
}
static int fw_stage_common(void*d,u32 site){
    u32 blend=1;return fw_can_withhold_colour()&&fw_enabled&&feature_enabled(FEATURE_LIVE_GRAPHICS_TEST)&&!fw_fault&&!fw_tex_fault&&gp_live_active()&&!g_capture_active&&!g_capture_requested&&!g_recording&&!dn_closed&&!ms_scene_lost&&(site==0x7248b3u||site==0x724947u)&&gp_scene_a(d)&&GM(d,58,Gget)(d,27,&blend)>=0&&!blend&&fw_restore_reserve(d);
}
static int fw_commit_stage(void){
    rp_draw[rp_count-1].forward=1;rp_forward_pending++;fw_queued++;return 1;
}
static int fw_try_stage(void*d,u32 type,int base,u32 min,u32 verts,u32 start,u32 count,u32 site,const WBChange*c){
    u32 mask,kind;
    if(!c->active||c->mode>2||!fw_stage_common(d,site))return 0;
    mask=fw_world_texture_mask(c->mode);kind=RP_WORLD_FIXED_COLOUR+c->mode;
    if(!fw_texture_slots(d,mask)||!fw_shader(d,kind)||!de_compile(d))return 0;
    if(rp_stage_geometry_ex(d,type,base,min,verts,start,count,kind,1,de_shader[c->mode==2?5:2+c->mode],mask!=0)!=1)return 0;
    return fw_commit_stage();
}
static int fw_try_stage_lit(void*d,u32 type,int base,u32 min,u32 verts,u32 start,u32 count,u32 site,u32 bucket,int character){
    u32 mask=fw_lit_texture_mask(pl_combiner,pl_third_op),kind=character?RP_CHARACTER:RP_LIT;void*ps;
    if(!mask||!fw_stage_common(d,site)||!fw_texture_slots(d,mask)||(character&&!md_replay_current(d))||!fw_shader(d,kind)||!(ps=pl_geometry_shader(d)))return 0;
    if(rp_stage_geometry_ex(d,type,base,min,verts,start,count,kind,bucket==5,ps,1)!=1)return 0;
    return fw_commit_stage();
}
static int fw_try_stage_native(void*d,u32 type,int base,u32 min,u32 verts,u32 start,u32 count,u32 site,u32 bucket,const NSChange*c){
    u32 kind,slots;void *vs,*ps;float projection[16],v[4];int desert;
    if(!c->active||c->slot>=NS_SLOTS||!fw_stage_common(d,site)||fw_tex_fault||!mt_tracking()||!ns_live_pair(c->slot,c->vs,c->ps))return 0;
    /* Explicit fog variants have different baseline constants; retain their
       established immediate+AO path until forward fog parity is verified. */
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    if(c->fog)return 0;
#endif
    desert=c->slot==12&&ns_equal_name(ns_programs[ns_vs[c->slot]-1].name,"SceneUserMatCallback_Desert");
    kind=rp_native_kind(c->slot,desert);if(!rp_native_material(kind))return 0;
    slots=(1u<<rp_diffuse_textures(kind))-1u;
    if(!fw_texture_slots(d,slots)||!fw_shadow_slots(d,kind)||!fw_shader_material(d,kind,c->pixel_lit)||!(vs=ns_ao_compile_variant(d,kind,0,c->pixel_lit?2:0))||!(ps=ns_ao_compile_variant(d,kind,1,c->pixel_lit?2:0)))return 0;
    if(GM(d,45,Gget)(d,3,(u32*)projection)<0||!de_projection(projection,v))return 0;
    if(rp_stage_geometry_ex(d,type,base,min,verts,start,count,kind,bucket==5,ps,1|(c->pixel_lit?2:0))!=1)return 0;
    struct RPDraw*q=&rp_draw[rp_count-1];GM(vs,1,GU0)(vs);q->forward_vs=vs;q->pixel_lit=c->pixel_lit;
    for(u32 i=0;i<4;i++)q->forward_projection[i]=v[i];
    return fw_commit_stage();
}
static void fw_report(void){char b[768],*q=g_num(put(b,"ordered forward")," frame=",g_frames);q=g_num(q," enabled=",fw_enabled);q=g_num(q," queued=",fw_queued);q=g_num(q," ao_draws=",fw_draws);q=g_num(q," baseline=",fw_baseline);q=g_num(q," runs=",fw_runs);q=g_num(q," barriers=",fw_barriers);q=g_num(q," lost=",rp_forward_lost);q=g_num(q," texture_tagged=",fw_tex_tagged);q=g_num(q," texture_revoked=",fw_tex_revoked);q=g_num(q," texture_rejected=",fw_tex_rejected);q=g_num(q," texture_drains=",fw_tex_drains);q=g_num(q," texture_cross_thread=",fw_tex_cross_thread);q=g_num(q," texture_fault=",fw_tex_fault);q=g_num(q," shadow_ready=",fw_shadow_ready_count);q=g_num(q," shadow_reject=",fw_shadow_reject);q=g_num(q," reserve_fail=",fw_reserve_failures);q=g_num(q," capture_retry=",fw_capture_retries);q=g_num(q," capture_fail=",fw_capture_failures);q=g_num(q," restore_retry=",fw_restore_retries);g_emit(b,g_num(q," fault=",fw_fault));}
static GHR WIN gd_idx_up_barrier(void*d,u32 type,u32 min,u32 verts,u32 count,const void*indices,u32 format,const void*vertices,u32 stride){fw_barrier(d);return GM(d,84,Gdrawidxup)(d,type,min,verts,count,indices,format,vertices,stride);}
static GHR WIN gd_up_barrier(void*d,u32 type,u32 count,const void*v,u32 stride){fw_barrier(d);return GM(d,83,Gdrawup)(d,type,count,v,stride);}
static GHR WIN gd_draw_barrier(void*d,u32 type,u32 start,u32 count){fw_barrier(d);return GM(d,81,Gdraw)(d,type,start,count);}
static GHR WIN gd_clear_barrier(void*d,u32 count,const void*rects,u32 flags,u32 colour,float depth,u32 stencil){fw_barrier(d);GHR h=GM(d,43,Gclear)(d,count,rects,flags,colour,depth,stencil);
#ifdef GD_SITE_ADDRESS
    fw_shadow_clear(d,GD_SITE_ADDRESS,flags,h);
#endif
    return h;}
