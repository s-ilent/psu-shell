/* Exact AOTI shadow writer identity, not a generic render-target allowance. */
#include "forward_shadow_policy.inc"
#ifndef FW_SHADOW_TEXTURE
#define FW_SHADOW_TEXTURE (*(void**)0xd5e900u)
#define FW_SHADOW_ALIAS (*(void**)0xd5da40u)
#define FW_SHADOW_SURFACE (*(void**)0xd5e8fcu)
#endif
static FWShadowPhase fw_shadow_phase;
static void *fw_shadow_texture,*fw_shadow_surface;
static u32 fw_shadow_ready_count,fw_shadow_reject;
static void fw_shadow_reset(void){
    ms_release(&fw_shadow_surface);ms_release(&fw_shadow_texture);fw_shadow_reset_phase(&fw_shadow_phase);
}
static void fw_shadow_invalidate(void){
    fw_shadow_reset();
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    rp_compact_invalidate_colour();
#endif
    /* Already drained native packets cannot be replayed against a new map. */
    for(u32 i=0;i<rp_count;i++)if(rp_draw[i].forward==3&&rp_native_material(rp_draw[i].material))rp_draw[i].forward=2;
}
static void fw_shadow_target(void*d,u32 site,u32 slot,void*s,GHR h){
    void*t=0,*level=0;GDesc desc;
    if(slot||!feature_enabled(FEATURE_LIVE_GRAPHICS_TEST))return;
    if(site==0x5d09a2u){
        fw_shadow_invalidate();
        if(h<0||!s||s!=FW_SHADOW_SURFACE||!(t=FW_SHADOW_TEXTURE)||t!=FW_SHADOW_ALIAS||!gu_owner(t,d)||GM(t,10,GU0)(t)!=3||GM(t,13,GU0)(t)!=1||GM(t,17,GHR(WIN*)(void*,u32,GDesc*))(t,0,&desc)<0||desc.pool||desc.usage!=1||desc.ms||desc.w!=1024||desc.h!=1024||GM(t,18,Gobj)(t,0,&level)<0||level!=s){ms_release(&level);return;}
        GM(t,1,GU0)(t);fw_shadow_texture=t;fw_shadow_surface=level;
        fw_shadow_phase.frame=g_frames;fw_shadow_phase.phase=FW_SHADOW_BOUND;return;
    }
    if(site==0x5d0fc5u){
        if(!fw_shadow_advance(&fw_shadow_phase,g_frames,FW_SHADOW_CLEARED,FW_SHADOW_DETACHED,h>=0&&s&&s!=fw_shadow_surface))fw_shadow_invalidate();
    }else if(s==fw_shadow_surface||(fw_shadow_phase.phase!=FW_SHADOW_EMPTY&&fw_shadow_phase.phase!=FW_SHADOW_READY))fw_shadow_invalidate();
}
static void fw_shadow_clear(void*d,u32 site,u32 flags,GHR h){
    void*rt=0;
    if(site!=0x5d09f8u||fw_shadow_phase.phase!=FW_SHADOW_BOUND)return;
    int ok=h>=0&&flags==3&&GM(d,38,Gobj)(d,0,&rt)>=0&&rt==fw_shadow_surface;
    ms_release(&rt);if(!fw_shadow_advance(&fw_shadow_phase,g_frames,FW_SHADOW_BOUND,FW_SHADOW_CLEARED,ok))fw_shadow_invalidate();
}
static void fw_shadow_depth(u32 site,GHR h){
    if(site!=0x5d0ffcu)return;
    if(fw_shadow_advance(&fw_shadow_phase,g_frames,FW_SHADOW_DETACHED,FW_SHADOW_READY,h>=0))fw_shadow_ready_count++;
    else fw_shadow_invalidate();
}
static int fw_shadow_slots(void*d,u32 kind){
    if(!fw_shadow_phase_ready(&fw_shadow_phase,g_frames)||!fw_shadow_texture||fw_shadow_texture!=FW_SHADOW_TEXTURE||fw_shadow_texture!=FW_SHADOW_ALIAS||fw_shadow_surface!=FW_SHADOW_SURFACE){fw_shadow_reject++;return 0;}
    for(u32 j=kind==RP_NATIVE_N?2:3;j<=3;j++){
        void*t=0;int ok=GM(d,64,Gobj)(d,j,&t)>=0&&t&&(t==fw_shadow_texture||(j==2&&fw_texture_lookup(t)));
        ms_release(&t);if(!ok){fw_shadow_reject++;return 0;}
    }
    return 1;
}
