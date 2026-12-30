/* Session-only console-style DoF. Same shared scene owner; no depth substitution.
 * Upstream DXVK RESZ or existing-queue interop; optional native NVAPI. */
#include "../research/dof-filter-core/dof_plan.h"
#include "dof_source.inc"
#include "dof_boundary.h"
static DofBoundary df_boundary;
#define DF_INTZ 0x5a544e49u
#define DF_FP16 113u
#define DF_RESZ 0x5a534552u
#define DF_RESZ_MAGIC 0x7fa05000u
enum { DF_DEPTH_NONE, DF_DEPTH_RESZ, DF_DEPTH_NVAPI, DF_DEPTH_INTEROP };
static u32 df_backend;
static u32 df_mode, df_profile, df_radius = 12, df_fault, df_runs, df_skips, df_actual;
enum {
    DF_NOTE_SCENE, DF_NOTE_SCENE_DEPTH, DF_NOTE_BUCKET, DF_NOTE_CALLBACK,
    DF_NOTE_BUCKET_ID, DF_NOTE_PENDING, DF_NOTE_OWNER_FLAGS, DF_NOTE_GATED,
    DF_NOTE_MARK, DF_NOTE_COLOR, DF_NOTE_DEPTH, DF_NOTE_VIEWPORT,
    DF_NOTE_PAIR, DF_NOTE_TEXTURE, DF_NOTE_CAPS, DF_NOTE_INTZ,
    DF_NOTE_NATIVE_API, DF_NOTE_MRT, DF_NOTE_OTHER_RT, DF_NOTE_PLAN,
    DF_NOTE_COMPILER, DF_NOTE_ALLOC, DF_NOTE_COLOR_RESOLVE,
    DF_NOTE_STATE, DF_NOTE_PASS, DF_NOTE_BUSY, DF_NOTE_POST, DF_NOTE_NATIVE_DRAW
};
/* One receipt per reason per process, no per-frame log flood. */
static u32 df_notes;
static void df_note(u32 id, const char* message)
{
    u32 bit = 1u << id;
    if (!(df_notes & bit)) {
        df_notes |= bit;
        g_msg(message);
    }
}
static u32 df_frame = ~0u, df_depth_frame = ~0u, df_generation, df_committed;
static void *df_native_depth, *df_depth_tex, *df_tex[DOF_TARGET], *df_surf[DOF_TARGET], *df_sh[DOF_ENTRY_COUNT];
static u32 df_w, df_h, df_alloc_mode, df_colour_format, df_mrt;
static u32 df_optional_failed, df_folded_passes, df_fold_fetches_saved, df_fold_fetches_saved_kib;
static DofFold df_folds[7];
static u32 df_fold_w,df_fold_h,df_fold_mode,df_fold_count,df_fold_radius;
static HANDLE df_nvlib;
typedef void* (__cdecl *DFQuery)(u32);
typedef int (__cdecl *DFInit)(void);
typedef int (__cdecl *DFRegister)(void*);
typedef int (__cdecl *DFCopy)(void*, void*, const void*, void*, const void*, u32);
static DFRegister df_register, df_unregister;
static DFCopy df_copy;
static u32 df_nv_checked;
typedef GHR(WIN* DFQueryInterface)(void*, const void*, void**);
#include "dxvk_depth_snapshot.inc"
static int df_nvapi(void)
{
    char path[300]; u32 n; DFQuery query; DFInit init;
    if (df_nv_checked) return df_copy != 0;
    df_nv_checked = 1;
    n = GetSystemDirectoryA(path, 260);
    if (!n || n >= 260) return 0;
    *put(path+n, "\\nvapi.dll") = 0;
    df_nvlib = LoadLibraryA(path);
    if (!df_nvlib) return 0;
    query = (DFQuery)GetProcAddress(df_nvlib, "nvapi_QueryInterface");
    if (!query) return 0;
    init = (DFInit)query(0x0150e828u);
    df_register = (DFRegister)query(0xa064bdfcu);
    df_unregister = (DFRegister)query(0xbb2b17aau);
    if (!init || !df_register || !df_unregister || init() != 0) return 0;
    df_copy = (DFCopy)query(0x22de03aau);
    return df_copy != 0;
}
static void df_drop_targets(void)
{
    for (u32 i=0;i<DOF_TARGET;i++) df_surf[i]=df_tex[i]=0;
    ms_release(&df_depth_tex);
    df_w = df_h = df_alloc_mode = df_colour_format = 0;
}
static void df_new_frame(void)
{
    ms_release(&df_native_depth);
    df_depth_frame = df_frame = ~0u;
    df_actual = df_committed = df_backend = 0;
    df_folded_passes=df_fold_fetches_saved=df_fold_fetches_saved_kib=0;
    dof_boundary_reset(&df_boundary);
}
static void df_free(void)
{
    dv_free();
    if(dv.teardownFault) g_msg("DoF: DXVK interop teardown failed; retaining in-flight references");
    df_new_frame(); df_drop_targets();
    for (u32 i=0;i<DOF_ENTRY_COUNT;i++) ms_release(&df_sh[i]);
    df_mrt = 0;df_optional_failed=0;df_fold_count=0;
}
/* Called only after the existing scene-A attachment switch succeeds. */
static void df_mark_scene(void* d)
{
    if (!df_mode || df_fault) return;
    df_note(DF_NOTE_SCENE, "DoF: scene-A attachment boundary reached");
    ms_release(&df_native_depth);
    df_depth_frame = ~0u;
    if (GM(d,40,Gout)(d,&df_native_depth)>=0 && df_native_depth) {
        df_depth_frame = g_frames; df_generation = render_generation;
        df_note(DF_NOTE_SCENE_DEPTH, "DoF: scene-A depth marked");
    }
}
/* Query the upstream interface, not a DLL name or reported GPU vendor.
 * Do not call native NVAPI with DXVK COM objects, even if NVAPI is installed. */
static int df_is_dxvk(void* d)
{
    static const u32 iid[4] = {0x2eaa4b89u, 0x4bdb0107u, 0x540ff787u, 0xe03c491cu};
    void* interop = 0;
    int ok = GM(d,0,DFQueryInterface)(d,iid,&interop)>=0 && interop;
    ms_release(&interop);
    return ok;
}
static int df_capabilities(void* d, DofInput* in)
{
    GPDeviceCreation c; void* f=0; u32 mode[4], caps[128]; int ok=0;
    df_backend = DF_DEPTH_NONE;
    if (GM(d,9,Gout)(d,&c)<0 || GM(d,7,Gout)(d,caps)<0 ||
        GM(d,6,Gout)(d,&f)<0 || !f || GM(f,8,GMode)(f,c.adapter,mode)<0) {
        df_note(DF_NOTE_CAPS, "DoF: device capability query failed"); goto done;
    }
    if (GM(f,10,GAFormat)(f,c.adapter,c.type,mode[3],2,3,DF_INTZ)<0) {
        df_note(DF_NOTE_INTZ, "DoF: INTZ depth texture capability rejected"); goto done;
    }
    if (df_is_dxvk(d)) {
        /* DXVK advertises RESZ as a render-target surface format. Its
           ResolveZ reads current DS and texture slot zero; no dummy draw. */
        if (GM(f,10,GAFormat)(f,c.adapter,c.type,mode[3],1,1,DF_RESZ)>=0)
            df_backend = DF_DEPTH_RESZ;
        else if (dv_prepare(d))
            df_backend = DF_DEPTH_INTEROP;
        else {
            if (!df_skips) g_msg("DoF: DXVK depth resolve and interop unavailable");
            goto done;
        }
    } else {
        if (!df_nvapi()) { df_note(DF_NOTE_NATIVE_API, "DoF: native NVAPI depth-copy API unavailable"); goto done; }
        df_backend = DF_DEPTH_NVAPI;
    }
    in->signed_fp16_rt = GM(f,10,GAFormat)(f,c.adapter,c.type,mode[3],1,3,DF_FP16)>=0;
    in->fp16_filter = GM(f,10,GAFormat)(f,c.adapter,c.type,mode[3],0x20000u,3,DF_FP16)>=0;
    df_mrt = caps[60]; if (df_mrt>4) df_mrt=4;
    in->mrt_count = df_mrt;
    ok = df_mrt!=0;
    if (!ok) df_note(DF_NOTE_MRT, "DoF: no render targets reported");
done: ms_release(&f); return ok;
}
static int df_compile_entry(void* d,u32 entry)
{
    static const char* names[]={"Prepare","ClassicBlur","DiskH1","DiskH2","DiskV1","DiskV2","ClassicComposite","DiskComposite","DofVS","ReducePrepared","MultiComposite","DiskH1Fold9","DiskH1Fold13","DiskH2Fold9","DiskH2Fold13","DiskV1Pair9","DiskV1Pair13","DiskV2Pair9","DiskV2Pair13","DiskV1Pair15","DiskV2Pair15"};
    GBCompile compile; void *blob=0,*err=0; GHR h;
    if (df_sh[entry]) return 1;
    compile=gb_get_compiler(); if (!compile) return 0;
    h=compile(df_source,sizeof(df_source)-1,"PSU DoF",0,0,names[entry],entry==8?"vs_3_0":"ps_3_0",0,0,&blob,&err);
    if (h>=0 && blob) h=GM(d,entry==8?91:106,Gshader)(d,GM(blob,3,GBPointer)(blob),&df_sh[entry]);
    if (h<0 || !df_sh[entry]) { gp_compiler_diagnostic(err,"DoF compile diagnostic: "); ms_release(&df_sh[entry]); }
    ms_release(&err); ms_release(&blob); return df_sh[entry]!=0;
}
/* Folded constants only depend on dimensions, radius and selected mode.
 * Rebuild on plan change, not every frame. Device retirement invalidates it. */
static void df_prepare_folds(const DofPlan* p)
{
    if(df_fold_count==p->count&&df_fold_w==p->w&&df_fold_h==p->h&&
       df_fold_mode==p->mode&&df_fold_radius==df_radius)return;
    for(u32 i=0;i<p->count;++i)dof_fold_step(p,&p->step[i],&df_folds[i]);
    df_fold_count=p->count;df_fold_w=p->w;df_fold_h=p->h;
    df_fold_mode=p->mode;df_fold_radius=df_radius;
}
static void df_return_colour(int restored)
{
    pw_end(PW_DOF,restored);
    for(u32 i=0;i<DOF_TARGET;i++) df_tex[i]=df_surf[i]=0;
    if(restored) pw_trim();
}
typedef GHR(WIN* DFLevelDesc)(void*,u32,GDesc*);
static int df_allocate(void* d,const DofPlan* p,u32 colour)
{
    GDesc z; PWLife life;
    if(!dof_lifetime(p,colour,&life)||!pw_begin(d,PW_DOF)) return 0;
    /* INTZ remains independently owned; only colour scratch is pooled. */
    if(!df_depth_tex || df_w!=p->w || df_h!=p->h) {
        df_drop_targets();
        if (GM(d,23,Gtex_create)(d,p->w,p->h,1,2,DF_INTZ,0,&df_depth_tex,0)<0 || !df_depth_tex ||
            GM(df_depth_tex,17,DFLevelDesc)(df_depth_tex,0,&z)<0 || z.format!=DF_INTZ || z.ms || z.w!=p->w || z.h!=p->h) {
            df_drop_targets(); goto fail;
        }
    }
    df_w=p->w; df_h=p->h; df_alloc_mode=p->mode; df_colour_format=colour;
    if(!pw_acquire_graph(d,PW_DOF,&life,DOF_TARGET,df_tex,df_surf)) goto fail;
    return 1;
fail: df_return_colour(1); return 0;
}
/* Driver API accepts a native D3D9 depth surface and an INTZ destination texture.
 * Register and unregister both within one operation; never transfer ownership.
 * A successful vendor return is not yet proof of sampled GPU depth correctness. */
static int df_snapshot(void* d,void* ds,u32 samples)
{
    if (df_backend == DF_DEPTH_INTEROP)
        return dv_snapshot(d,ds,df_depth_tex,df_w,df_h,samples);
    if (df_backend == DF_DEPTH_RESZ) {
        void* old = 0;
        u32 pointsize = 0;
        int ok, restored;
        /* The caller has captured the full state block and verified the
           current depth identity. Keep the actual DS attached. DXVK handles
           the magic value as a command rather than a rasterizer state. */
        if (GM(d,58,Gget)(d,154,&pointsize)<0 || pointsize==DF_RESZ_MAGIC ||
            GM(d,64,Gobj)(d,0,&old)<0) {
            ms_release(&old);
            return 0;
        }
        ok = GM(d,65,Gbind)(d,0,df_depth_tex)>=0;
        if (ok) ok = GM(d,57,Gset)(d,154,DF_RESZ_MAGIC)>=0;
        restored = GM(d,57,Gset)(d,154,pointsize)>=0;
        if (GM(d,65,Gbind)(d,0,old)<0) restored=0;
        ms_release(&old);
        return ok && restored;
    }
    if (df_backend != DF_DEPTH_NVAPI) return 0;
    int ok, a, b;
    if (df_register(ds)!=0) return 0;
    if (df_register(df_depth_tex)!=0) { df_unregister(ds); return 0; }
    ok=df_copy(d,ds,0,df_depth_tex,0,0)==0;
    a=df_unregister(df_depth_tex); b=df_unregister(ds);
    return ok && !a && !b;
}
static int df_unbind(void* d)
{
    int ok=1;
    for(u32 i=0;i<4;i++) if(GM(d,65,Gbind)(d,i,0)<0) ok=0;
    for(u32 i=1;i<df_mrt;i++) if(GM(d,37,Gbind)(d,i,0)<0) ok=0;
    return ok;
}
static int df_states(void* d)
{
    static const u32 rs[][2]={{7,0},{8,3},{14,0},{15,0},{19,5},{20,6},{22,1},{27,0},{28,0},{52,0},
        {136,1},{137,0},{151,0},{152,0},{161,1},{162,~0u},{167,0},{168,15},{171,1},{174,0},{185,0},{194,0},{206,0}};
    for(u32 i=0;i<COUNT(rs);i++) if(GM(d,57,Gset)(d,rs[i][0],rs[i][1])<0) return 0;
    for(u32 i=1;i<df_mrt;i++) if(GM(d,57,Gset)(d,189+i,15)<0) return 0;
    for(u32 i=0;i<16;i++) if(GM(d,65,Gbind)(d,i,0)<0) return 0;
    return GM(d,39,Gout)(d,0)>=0 && GM(d,89,GBFVF)(d,0x102)>=0 && GM(d,92,Gout)(d,df_sh[8])>=0;
}
static int df_pass(void* d,const DofPlan* p,const DofStep* s,const DofFold* fold,void* scene,void* rt,int* final_attempted)
{
    u32 final=s->write[0]==DOF_TARGET; unsigned w,h;
    dof_size(p,s->write[0],&w,&h);
    u32 vp[6]={0,0,w,h,0,0x3f800000u}; GBVertex q[4];
    float constants[3][4],*step=constants[0];
    for(u32 i=1;i<3;++i)for(u32 j=0;j<4;++j)constants[i][j]=p->c[i][j];
    dof_step_uv(p,s,&step[0],&step[1]);
    step[2]=1.f/p->half_w; step[3]=1.f/p->half_h;
    if(fold->taps){step[0]=1.f/w;step[1]=1.f/h;}
    if(s->entry==DOF_REDUCE)step[0]=(p->half_w==2*w&&p->half_h==2*h)?1.f:0.f;
    static const u32 ss[][2]={{1,3},{2,3},{3,3},{7,0},{10,1},{11,0}};
    if (!df_unbind(d) || GM(d,37,Gbind)(d,0,final?rt:df_surf[s->write[0]])<0) return 0;
    for(u32 j=1;j<s->nwrite;j++) if(GM(d,37,Gbind)(d,j,df_surf[s->write[j]])<0) return 0;
    if(GM(d,47,Gout)(d,vp)<0 || GM(d,107,Gout)(d,df_sh[fold->entry])<0 ||
       GM(d,109,GBConst)(d,0,&constants[0][0],3)<0 ||
       (fold->taps&&GM(d,109,GBConst)(d,4,&fold->c[0][0],fold->taps)<0) ||
       (!fold->taps&&(s->entry==DOF_H1||s->entry==DOF_H2)&&GM(d,109,GBConst)(d,4,&p->c[4][0],17)<0) ||
       (!fold->taps&&(s->entry==DOF_V1||s->entry==DOF_V2)&&GM(d,109,GBConst)(d,21,&p->c[21][0],17)<0) ||
       GM(d,57,Gset)(d,27,final)<0 ||
       GM(d,57,Gset)(d,168,final?7:15)<0) return 0;
    for(u32 j=0;j<s->nread;j++) {
        u32 id=s->read[j], filter=(id==DOF_DEPTH || s->entry==DOF_PREPARE)?1:2;
        void* t=id==DOF_SCENE?scene:id==DOF_DEPTH?df_depth_tex:df_tex[id];
        for(u32 i=0;i<COUNT(ss);i++) if(GM(d,69,Gset2)(d,j,ss[i][0],ss[i][1])<0) return 0;
        if(!t || GM(d,69,Gset2)(d,j,5,filter)<0 || GM(d,69,Gset2)(d,j,6,filter)<0 || GM(d,65,Gbind)(d,j,t)<0) return 0;
    }
    for(u32 i=0;i<4;i++) {
        q[i].x=(i&1?1.f:-1.f)-1.f/w; q[i].y=(i&2?-1.f:1.f)+1.f/h; q[i].z=0;
        q[i].u=(i&1)?1.f:0; q[i].v=(i&2)?1.f:0;
    }
    /* A failed native-target draw is not proof of zero writes. A setup
       failure is safe to fall back from; an attempted final draw is not. */
    if(final)*final_attempted=1;
    return GM(d,83,Gdrawup)(d,5,2,q,sizeof(GBVertex))>=0;
}
static u32 df_timing_stage(const DofStep* s)
{
    switch(s->entry) {
    case DOF_PREPARE: return GT_DOF_PREPARE;
    case DOF_CLASSIC_BLUR: return GT_DOF_HALF_H;
    case DOF_H1: case DOF_H2: return dof_quarter(s->write[0])?GT_DOF_QUARTER_H:GT_DOF_HALF_H;
    case DOF_V1: case DOF_V2: return dof_quarter(s->write[0])?GT_DOF_QUARTER_V:GT_DOF_HALF_V;
    case DOF_REDUCE: return GT_DOF_REDUCE;
    default: return GT_DOF_COMPOSITE;
    }
}
/* At the verified legacy DoF callback; suppress legacy after a final RGB
 * draw attempt or failed restoration. Earlier safe failures retain it. Preview uses depth
 * at this boundary (not yet proven identical to console's earlier resolve). */
static int df_run(void* d)
{
    DofInput in={0}; DofPlan p; DofFold* folds=df_folds; GDesc rd,zd; u32 vp[6],off=0,stride=0;
    void *rt=0,*ds=0,*level=0,*state=0,*vb=0,*other=0,*scene=0;
    int ok=0,changed=0,restored=1,paired=0,submitted=0,transient=0,leased=0;
    if (df_mode && df_frame==g_frames && df_committed) return 1;
    if (!df_mode || df_fault || pw_poisoned) return 0;
    if (g_capture_active || g_capture_requested || g_capture_modes.active || mt_debug_active() ||
        !gp_active(d) || !render_scene_open || ms_scene_lost || g_recording) {
        df_note(DF_NOTE_GATED, "DoF: runtime state gated (capture/debug/device/scene/recording)"); return 0;
    }
    if(df_frame==g_frames) return df_committed;
    df_frame=g_frames;
    gt_begin(GT_DOF);
    if(df_depth_frame!=g_frames || df_generation!=render_generation || !df_native_depth) {
        df_note(DF_NOTE_MARK, "DoF: missing/stale scene-A depth mark"); goto done;
    }
    if(GM(d,38,Gobj)(d,0,&rt)<0 || !ms_desc(rt,&rd) || (rd.format!=21 && rd.format!=36)) {
        df_note(DF_NOTE_COLOR, "DoF: current color target query/format rejected"); goto done;
    }
    if(GM(d,40,Gout)(d,&ds)<0 || ds!=df_native_depth || !ms_desc(ds,&zd) || zd.format!=75 ||
       zd.w!=rd.w || zd.h!=rd.h || zd.ms!=rd.ms || zd.quality!=rd.quality) {
        df_note(DF_NOTE_DEPTH, "DoF: current depth identity/descriptor differs from scene-A color/depth pair"); goto done;
    }
    if(GM(d,48,Gout)(d,vp)<0 || vp[0] || vp[1] || vp[2]!=rd.w || vp[3]!=rd.h || vp[4] || vp[5]!=0x3f800000u) {
        df_note(DF_NOTE_VIEWPORT, "DoF: viewport not full target with depth range 0..1"); goto done;
    }
    paired=ms_active && rt==ms_color[0] && ds==ms_depth && ms_logical[0]==MS_NATIVE_SURFACE(0) && rd.ms==ms_request && !ms_fault;
    if(!paired && (ms_active || rd.ms || rt!=MS_NATIVE_SURFACE(0))) {
        df_note(DF_NOTE_PAIR, "DoF: native scene/MSAA pair identity rejected"); goto done;
    }
    scene=MS_NATIVE_TEXTURE(0);
    if(!scene || GM(scene,18,Gobj)(scene,0,&level)<0 || level!=MS_NATIVE_SURFACE(0)) {
        df_note(DF_NOTE_TEXTURE, "DoF: native scene texture/surface identity rejected"); goto done;
    }
    if(!df_capabilities(d,&in)) { if(!df_skips) g_msg("DoF: native depth-copy capability unavailable"); df_fault=1; goto done; }
    for(u32 i=1;i<df_mrt;i++) {
        if(GM(d,38,Gobj)(d,i,&other)>=0 && other) {
            df_note(DF_NOTE_OTHER_RT, "DoF: extra render target bound"); goto done;
        }
        ms_release(&other);
    }
    in.width=in.depth_width=rd.w; in.height=in.depth_height=rd.h;
    in.generation=in.depth_generation=render_generation; in.frame=in.depth_frame=g_frames;
    in.expected_scene=in.boundary_verified=in.complete_device_depth=1;
    in.mode=df_mode; in.native_mode=df_profile; in.radius_reference_pixels=(float)df_radius;
    for(;;) {
        int ready=1;
        if(!dof_build(&p,&in)) { df_note(DF_NOTE_PLAN, "DoF: filter plan rejected"); goto done; }
        if(!df_compile_entry(d,8)) { df_note(DF_NOTE_COMPILER, "DoF: shader compile/create failed"); df_fault=1; goto done; }
        df_prepare_folds(&p);
        for(u32 i=0;i<p.count;i++) {
            DofFold* f=&folds[i];
            if(f->taps) {
                u32 bit=1u<<(f->entry-DOF_H1FOLD9);
                if((df_optional_failed&bit)||!df_compile_entry(d,f->entry)) {
                    df_optional_failed|=bit;f->entry=p.step[i].entry;f->taps=0;
                }
            }
            if(!df_compile_entry(d,f->entry))ready=0;
        }
        if(!ready) df_note(DF_NOTE_COMPILER, "DoF: shader compile/create failed");
        else if(df_allocate(d,&p,rd.format)) { leased=1; break; }
        if(ready) df_note(DF_NOTE_ALLOC, "DoF: intermediate/depth texture allocation failed");
        if(p.mode==DOF_CLASSIC) { df_fault=1; goto done; }
        in.mode=p.mode-1;
    }
    /* Depth texture has no separate validity channel; native copy covers all
       pixels, including clear depth. The raw-input switch is in the shader. */
    p.c[1][3]=1.f;
    if(ms_scene_lost || (paired && (ms_fault || !ms_resolve(d,0,1)))) {
        df_note(DF_NOTE_COLOR_RESOLVE, "DoF: scene lost or MSAA color resolve failed"); goto done;
    }
    if(GM(d,101,GBGetStream)(d,0,&vb,&off,&stride)<0 || GM(d,59,GBStateBlock)(d,1,&state)<0 || !state) {
        df_note(DF_NOTE_STATE, "DoF: state capture failed"); goto done;
    }
    changed=1;
    { int snap=df_snapshot(d,ds,zd.ms);
      if(snap<=0) {
          if(snap<0) { transient=1; df_note(DF_NOTE_BUSY, "DoF: depth snapshot queue busy"); }
          else { df_fault=1; g_msg("DoF: native depth copy failed"); }
          goto done;
      }
    }
    if(!df_states(d)) { df_note(DF_NOTE_PASS, "DoF: pass state setup failed"); goto done; }
    for(u32 i=0;i<p.count;i++) {
        u32 stage=df_timing_stage(&p.step[i]);
        int drawn;
        gt_begin(stage);
        drawn=df_pass(d,&p,&p.step[i],&folds[i],scene,rt,&submitted);
        gt_end(stage);
        if(!drawn) { df_note(DF_NOTE_PASS, "DoF: filter pass submission failed"); goto done; }
        if(folds[i].taps) {
            u32 e=p.step[i].entry,channels=e==DOF_V2?4:e==DOF_V1?2:1;
            unsigned w,h; u32 saved=(17-folds[i].taps)*channels;
            dof_size(&p,p.step[i].write[0],&w,&h);
            df_folded_passes++;df_fold_fetches_saved+=saved;
            df_fold_fetches_saved_kib+=(w*h/1024u)*saved;
        }
    }
    ok=1;
done:
    if(changed) {
        if(!df_unbind(d)) restored=0;
        if(ms_restore_pair(d,rt,ds)<0) restored=0;
        if(ms_restore_block(state)<0) restored=0;
        if(GM(d,100,GBSetStream)(d,0,vb,off,stride)<0) restored=0;
        if(GM(d,47,Gout)(d,vp)<0) restored=0;
        if((!ok && !transient) || !restored) { df_fault=1; g_msg("DoF: pass or state restoration failed"); }
    }
    if(leased) df_return_colour(restored);
    if(ok && restored) { df_actual=p.mode; if(!df_runs++) g_msg(df_backend==DF_DEPTH_RESZ?"DoF: DXVK RESZ preview active":df_backend==DF_DEPTH_INTEROP?"DoF: DXVK interop preview active":"DoF: NVAPI preview active"); }
    else df_skips++;
    if(!restored) { g_msg("DoF: persistent restoration failure; suppressing legacy callback on invalid state"); }
    df_committed = submitted || !restored;
    ms_release(&other); ms_release(&vb); ms_release(&state); ms_release(&level); ms_release(&ds); ms_release(&rt);
    /* Once native RGB submission was attempted, never stack legacy blur on top. A restore fault
       is separately latched and reported; subsequent frames return to native. */
    gt_end(GT_DOF);
    return df_committed;
}
