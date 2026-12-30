/* Capture only the completed authored emitter pass. This snapshot has a
 * distinct frame-long lease until post-DoF bloom consumes it. */
static void gb_glow_release(int restored)
{
    if(pw_active & (1u<<PW_GLARE)) pw_end(PW_GLARE,restored);
    gb_glow_tex=gb_glow_surf=0;
    gb_glow_valid=gb_glow_armed=gb_glow_w=gb_glow_h=0;
    gb_glow_arm_device=0;gb_glow_bypass_frame=~0u;
}
static int gb_glow_current(void* d)
{
    void* rt=0;
    void* expected=ms_active?ms_color[2]:MS_NATIVE_SURFACE(2);
    int ok=expected && (!ms_active || ms_logical[2]==MS_NATIVE_SURFACE(2)) &&
           GM(d,38,Gobj)(d,0,&rt)>=0 && rt==expected;
    ms_release(&rt);
    return ok;
}
static void gb_glow_begin(void* d)
{
    gb_glow_release(1);
    gb_glow_armed=gb_enabled && gb_view!=1 && !gb_fault && !pw_poisoned && !g_multithread && !g_recording &&
        !ms_scene_lost && !(ms_active&&ms_fault) && gb_frame!=g_frames && gb_glow_current(d);
    if(gb_glow_armed)gb_glow_arms++;
    gb_glow_status=gb_glow_armed?"armed":"entry rejected";
    gb_glow_arm_frame=g_frames;
    gb_glow_arm_device=d;
}
static int gb_glow_depart(void* d)
{
    int ok=gb_glow_armed && gb_glow_arm_frame==g_frames && gb_glow_arm_device==d &&
        gb_enabled && gb_view!=1 && !gb_fault && !pw_poisoned && !g_multithread && !g_recording &&
        !ms_scene_lost && !(ms_active&&ms_fault) && gb_frame!=g_frames && gb_glow_current(d);
    gb_glow_armed=0;
    if(!ok)gb_glow_status="departure rejected";
    return ok;
}
static int gb_glow_alloc(void* d,BPSize size)
{
    if(!pw_begin(d,PW_GLARE)) return 0;
    if(!pw_acquire(d,PW_GLARE,size.w,size.h,113,&gb_glow_tex,&gb_glow_surf)) {
        gb_glow_release(1); return 0;
    }
    gb_glow_w=size.w;gb_glow_h=size.h;
    return 1;
}
static void gb_capture_glow(void* d)
{
    GDesc source_desc,scene_desc;
    BPSize src,dst;
    void *rt=0,*ds=0,*surf=0,*state=0,*vb=0,*other=0;
    void* tex=MS_NATIVE_TEXTURE(2);
    u32 offset=0,stride=0,vp[6],i;
    int ok=0,restored=1;
    gb_glow_valid=0;
    gb_glow_attempts++;
    gb_glow_status="source identity/description rejected";
    gb_glow_source_w=gb_glow_source_h=gb_glow_source_format=gb_glow_source_ms=0;
    if(!tex || !MS_NATIVE_SURFACE(0) || ms_scene_lost || (ms_active&&ms_fault) ||
       GM(tex,10,GU0)(tex)!=3 || GM(tex,18,Gobj)(tex,0,&surf)<0 ||
       !surf || surf!=MS_NATIVE_SURFACE(2) || !ms_desc(surf,&source_desc) ||
       !ms_desc(MS_NATIVE_SURFACE(0),&scene_desc))goto end;
    gb_glow_source_w=source_desc.w;gb_glow_source_h=source_desc.h;
    gb_glow_source_format=source_desc.format;gb_glow_source_ms=source_desc.ms;
    gb_glow_status="source format/size rejected";
    if(source_desc.ms || (source_desc.format!=21 && source_desc.format!=22 && source_desc.format!=36 && source_desc.format!=113) ||
       !source_desc.w || !source_desc.h || !scene_desc.w || !scene_desc.h)goto end;
    gb_glow_status="outgoing target rejected";
    if(GM(d,38,Gobj)(d,0,&rt)<0 || !rt || rt==surf || rt==ms_color[2])goto end;
    gb_glow_status="MRT rejected";
    for(i=1;i<4;i++) {
        if(GM(d,38,Gobj)(d,i,&other)>=0 && other)goto end;
        ms_release(&other);
    }
    gb_glow_status="state query rejected";
    if(GM(d,40,Gout)(d,&ds)<0 || GM(d,48,Gout)(d,vp)<0 ||
       GM(d,101,GBGetStream)(d,0,&vb,&offset,&stride)<0)goto end;
    src.w=source_desc.w;src.h=source_desc.h;
    /* Snapshot in the extraction pass's coordinate domain, even if native glow resolution differs. */
    dst.w=(scene_desc.w+1)/2;dst.h=(scene_desc.h+1)/2;
    gb_glow_status="compile/allocation/state block rejected";
    if(!gb_compile(d) || !gb_optical_ready(d) || !gb_glow_alloc(d,dst) ||
       GM(d,59,GBStateBlock)(d,1,&state)<0 || !state)goto end;
    gb_glow_status="copy failed";
    if(gb_states(d) && gb_pass(d,gb_glow_surf,tex,0,dst,src,src,BO_SNAPSHOT,0)>=0)ok=1;
    if(GM(d,65,Gbind)(d,0,0)<0)restored=0;
    if(GM(d,65,Gbind)(d,1,0)<0)restored=0;
    if(GM(d,65,Gbind)(d,2,0)<0)restored=0;
    if(GM(d,65,Gbind)(d,3,0)<0)restored=0;
    if(ms_restore_pair(d,rt,ds)<0)restored=0;
    if(ms_restore_block(state)<0)restored=0;
    if(GM(d,100,GBSetStream)(d,0,vb,offset,stride)<0)restored=0;
    if(GM(d,47,Gout)(d,vp)<0)restored=0;
    if(!restored){gb_glow_status="restore failed";gb_error("restore authored glow capture",-1);}
    else if(ok) {
        gb_glow_frame=g_frames;gb_glow_valid=1;
        gb_glow_status="captured";
        if(!gb_glow_captures++)g_msg("optical bloom: authored glow captured");
    }
end:
    if(!ok || !restored) gb_glow_release(restored);
    ms_release(&other);ms_release(&vb);ms_release(&state);ms_release(&surf);ms_release(&ds);ms_release(&rt);
}
