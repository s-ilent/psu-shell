/* Native asset provenance and CPU mutation barriers for live-test forward
 * admission. No texture copies, retained CPU pixel arrays or COM vtable edits.
 * Unknown producers remain immediate. A write permanently revokes provenance
 * for that object; the game's actual LockRect/UnlockRect still run once. */
#include "forward_texture_policy.inc"
static const u32 fw_tex_guid[4]={0x5a1d9e3bu,0x4a0d0cb1u,0x83f5a392u,0x24d17960u};
static u32 fw_tex_tagged,fw_tex_revoked,fw_tex_rejected,fw_tex_drains,fw_tex_fault,fw_tex_cross_thread;
static void fw_barrier(void*d);
static int fw_texture_lookup(void*t){
    FWTextureTag tag={0};u32 bytes=sizeof(tag);
    return t&&GM(t,5,GUPrivateGet)(t,fw_tex_guid,&tag,&bytes)>=0&&fw_texture_tag_valid(&tag,bytes,render_generation);
}
static int fw_texture_publish(void*d,void*t){
    GDesc desc;FWTextureTag tag={FW_TEXTURE_MAGIC,render_generation};
    if(!t||!gp_active(d)||!mt_tracking()||!feature_enabled(FEATURE_LIVE_GRAPHICS_TEST)||fw_tex_fault||!gu_owner(t,d)||GM(t,10,GU0)(t)!=3||GM(t,17,GHR(WIN*)(void*,u32,GDesc*))(t,0,&desc)<0||!fw_texture_desc(GM(t,10,GU0)(t),desc.usage,desc.pool,desc.w,desc.h))return 0;
    if(GM(t,4,GUPrivateSet)(t,fw_tex_guid,&tag,sizeof(tag),0)<0)return 0;
    fw_tex_tagged++;return 1;
}
static int fw_texture_slots(void*d,u32 mask){
    if(!mask)return 1;
    if(fw_tex_fault||!mt_tracking()||(mask&~7u)){fw_tex_rejected++;return 0;}
    for(u32 i=0;i<3;i++)if(mask&(1u<<i)){
        void*t=0;int ok=GM(d,64,Gobj)(d,i,&t)>=0&&fw_texture_lookup(t);
        ms_release(&t);if(!ok){fw_tex_rejected++;return 0;}
    }
    return 1;
}
static void fw_texture_before_write(void*t,u32 flags){
    if(!feature_enabled(FEATURE_LIVE_GRAPHICS_TEST)||!t||(flags&0x10u)||!render_device||!render_ready||g_multithread)return;
    /* A non-render-thread write cannot safely execute the drain. The native
       device contract is single-threaded: latch admission off and report. */
    if(!mt_tracking()){
        if(rp_forward_pending||rp_geom_pending||rp_count){fw_tex_cross_thread++;fw_tex_fault=1;}
        /* No cross-thread D3D calls. If coverage may have changed, fail the
           auxiliary depth pass rather than consume an untrustworthy snapshot. */
        if(rp_geom_pending||rp_count)dn_fault=1;
        return;
    }
    int tagged=fw_texture_lookup(t);
    if(rp_forward_pending||(tagged&&rp_geom_pending)){fw_tex_drains++;fw_barrier(render_device);}
    if(!tagged)return;
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    rp_compact_invalidate_colour();
#endif
    if(GM(t,6,GUPrivateFree)(t,fw_tex_guid)<0){fw_tex_fault=1;g_msg("forward texture provenance revocation failed");}
    else fw_tex_revoked++;
    /* Already drained textured packets must not be enhanced later using
       mutated contents. Conservative whole-prefix exclusion on tagged writes. */
    for(u32 i=0;i<rp_count;i++){
        if(rp_draw[i].texture_guarded)rp_draw[i].replay_skip=1;
        if(rp_draw[i].forward==3&&(rp_diffuse_textures(rp_draw[i].material)||rp_native_material(rp_draw[i].material)))rp_draw[i].forward=2;
    }
}
typedef GHR(WIN *FWLoad)(void*,const void*,u32,void**);
typedef GHR(WIN *FWLoadEx)(void*,const void*,u32,u32,u32,u32,u32,u32,u32,u32,u32,u32,void*,void*,void**);
static GHR WIN fw_load_texture(void*d,const void*data,u32 bytes,void**out){
    GHR h=((FWLoad)0x73f136u)(d,data,bytes,out);
    if(h>=0&&out&&*out)fw_texture_publish(d,*out);return h;
}
static GHR WIN fw_load_texture_ex(void*d,const void*data,u32 bytes,u32 w,u32 h,u32 levels,u32 usage,u32 format,u32 pool,u32 filter,u32 mipfilter,u32 key,void*info,void*palette,void**out){
    GHR result=((FWLoadEx)0x73f130u)(d,data,bytes,w,h,levels,usage,format,pool,filter,mipfilter,key,info,palette,out);
    if(result>=0&&out&&*out&&!usage&&pool==1)fw_texture_publish(d,*out);return result;
}
