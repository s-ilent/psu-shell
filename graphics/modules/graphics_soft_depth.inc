/* Soft-only path reuses the same DXVK queue and validated INTZ format,
 * but owns a separate snapshot: later DoF must observe its own boundary. */
static void sp_depth_begin_frame(void* d)
{
    sp_depth_frame=sp_mark_frame=~0u;
    ms_release(&sp_native_depth);
    sp_direct=0;
    if(!g_soft_particles||g_live_ao||sp_fault||pl_fault||g_capture_active||g_capture_requested||
       g_capture_modes.active||mt_debug_active()||!gp_active(d))return;
    /* DXVK-only capability selection occurs before the first opaque draw.
       Unsupported backends retain the established geometry path. */
    sp_direct=dv_prepare(d)!=0;
}
static void sp_depth_mark_scene(void* d)
{
    if(!sp_direct)return;
    ms_release(&sp_native_depth);sp_mark_frame=~0u;
    if(GM(d,40,Gout)(d,&sp_native_depth)>=0&&sp_native_depth){
        sp_mark_frame=g_frames;sp_mark_generation=render_generation;
    }
}
static void sp_depth_capture(void* d)
{
    void *rt=0,*ds=0;GDesc rd,zd,td;u32 vp[6];float p[16],v[4];int ok=0;
    if(!sp_direct||sp_depth_frame==g_frames||sp_fault||ms_scene_lost||
       sp_mark_frame!=g_frames||sp_mark_generation!=render_generation||!sp_native_depth)return;
    if(GM(d,38,Gobj)(d,0,&rt)<0||!ms_desc(rt,&rd)||!rd.w||!rd.h||
       (rd.format!=21&&rd.format!=36)||GM(d,40,Gout)(d,&ds)<0||ds!=sp_native_depth||
       !ms_desc(ds,&zd)||zd.format!=75||zd.w!=rd.w||zd.h!=rd.h||zd.ms!=rd.ms||zd.quality!=rd.quality)goto done;
    if(ms_active ? (rt!=ms_color[0]||ds!=ms_depth||ms_logical[0]!=MS_NATIVE_SURFACE(0)||rd.ms!=ms_request||ms_fault)
                 : (rd.ms||rt!=MS_NATIVE_SURFACE(0)))goto done;
    if(GM(d,48,Gout)(d,vp)<0||vp[0]||vp[1]||vp[2]!=rd.w||vp[3]!=rd.h||vp[4]||vp[5]!=0x3f800000u||
       GM(d,45,Gget)(d,3,(u32*)p)<0||!de_projection(p,v)||!(p[14]<0&&p[14]>-1e8f&&p[10]*p[11]>=1&&p[10]*p[11]<2))goto done;
    if(!sp_depth_tex||sp_depth_w!=rd.w||sp_depth_h!=rd.h) {
        ms_release(&sp_depth_tex);
        if(GM(d,23,Gtex_create)(d,rd.w,rd.h,1,2,DF_INTZ,0,&sp_depth_tex,0)<0||!sp_depth_tex||
           GM(sp_depth_tex,17,DFLevelDesc)(sp_depth_tex,0,&td)<0||td.format!=DF_INTZ||td.ms||td.w!=rd.w||td.h!=rd.h) {
            ms_release(&sp_depth_tex);goto done;
        }
        sp_depth_w=rd.w;sp_depth_h=rd.h;
    }
    if(dv_snapshot(d,ds,sp_depth_tex,rd.w,rd.h,zd.ms)<=0)goto done;
    for(u32 i=0;i<16;i++)sp_depth_projection[i]=p[i];
    sp_depth_generation=render_generation;sp_depth_frame=g_frames;ok=1;
done:
    if(ok){if(!sp_depth_runs++)g_msg("soft particles: DXVK opaque-depth snapshot active (no geometry replay)");}
    else {if(!sp_depth_skips++)g_msg("soft particles: opaque-depth snapshot unavailable; native blend this frame");}
    ms_release(&ds);ms_release(&rt);
}
