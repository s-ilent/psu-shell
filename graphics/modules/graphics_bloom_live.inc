/* Optical bloom at the ordered post-DoF scene boundary. The original scene is SDR;
 * restore bypassed authored glow only on verified same-frame departures. */
#include "bloom_plan.inc"
#include "bloom_source.inc"
#include "../../core/graphics_live.h"
#if PSU_BLOOM_OPTICAL
#include "bloom_optical_plan.inc"
static void *gb_glow_tex,*gb_glow_surf,*gb_glow_arm_device;
static u32 gb_glow_w,gb_glow_h,gb_glow_frame,gb_glow_arm_frame,gb_glow_valid,gb_glow_armed;
static u32 gb_glow_captures,gb_glow_uses,gb_glow_entries,gb_glow_arms,gb_glow_departures,gb_glow_attempts;
static u32 gb_glow_source_w,gb_glow_source_h,gb_glow_source_format,gb_glow_source_ms,gb_glow_bypass_departures;
static u32 gb_glow_bypass_frame=~0u,gb_glow_direct_uses;
static u32 gb_glow_gain=160,gb_glare_shape=70,gb_optical_state;
static const char* gb_glow_status="not observed";
#endif
static u32 gb_enabled, gb_levels, gb_strength, gb_threshold, gb_knee, gb_peak, gb_spread = 150, gb_coarse = 100;
static u32 gb_view, gb_compare_key, gb_compare_down;
static u32 gc_enabled, gc_gamma = 235, gc_sat = 100, gc_key = 118, gc_down, gc_fault, gc_runs, gc_skips,
                       gc_frame = 0xffffffffu;
static void *gc_tex, *gc_surf;
static u32 gc_w, gc_h;
/* 0=normal composite, 1=off, 2=isolated bloom with 4x preview gain,
 * 3=raw authored glow (no grade, no threshold, no native scene sampling). */
static u32 gb_next_view(u32 view)
{
    return view == 0 ? 1 : view == 1 ? 2 : view == 2 ? 3 : 0;
}
static u32 gb_frame = 0xffffffffu, gb_runs, gb_fault, gb_skips;
enum { GB_LINEAR_EXTRACT=14, GB_LINEAR_OPTICAL=15, GB_GT7=16, GB_LINEAR_COMPOSITE=17, GB_RAW_GLOW=18, GB_LUT_BAKE=19, GB_LUT_GRADE=20, GB_LUT_COMPOSITE=21, GB_GLOW_ADD=22, GB_SHADER_COUNT=23 };
static u32 gb_linear_failed,gb_linear_cap,gc_map_actual,gb_linear_attempted,gb_linear_completed;
/* 0 not selected, 1 snapshot shown, 2 no same-frame snapshot (black),
 * 3 optical candidate not built (black), 4 shader/draw rejected. */
static u32 gb_raw_status;
/* Request comes from the previous submitted overlay. The two logical
 * results stay leased only through the next synchronous overlay draw. */
static u32 gb_preview_request,gb_preview_mask,gb_preview_frame=~0u;
static u32 gb_preview_result,gb_preview_shape;
static BPSize gb_preview_size[16];
static void *gc_lut_tex,*gc_lut_surf;
/* 0 untried, 1 allocated, 2 baked, 3 unavailable until device reset. */
static u32 gc_lut_state,gc_lut_used;
static void *gb_dev, *gb_shader[GB_SHADER_COUNT], *gb_tex[16], *gb_surf[16];
static u32 gb_w, gb_h, gb_n, gb_format, gb_in_place, gb_wanted_format = 21;
static HANDLE gb_compiler;
typedef GHR(WIN* GBCompile)(const void*, u32, const char*, const void*, void*, const char*, const char*, u32, u32,
                            void**, void**);
typedef void*(WIN* GBPointer)(void*);
#include "compiler_diagnostic.h"
typedef GHR(WIN* GBConst)(void*, u32, const float*, u32);
typedef GHR(WIN* GBStateBlock)(void*, u32, void**);
typedef GHR(WIN* GBGetStream)(void*, u32, void**, u32*, u32*);
typedef GHR(WIN* GBSetStream)(void*, u32, void*, u32, u32);
typedef GHR(WIN* GBFVF)(void*, u32);
typedef struct
{
    float x, y, z, u, v;
} GBVertex;
static void gb_free_targets(void)
{
    u32 i;
    for (i = 0; i < 16; i++)
    {
        gb_surf[i] = gb_tex[i] = 0;
    }
    gb_w = gb_h = gb_n = gb_format = gb_in_place = 0;
    gb_preview_frame=~0u;gb_preview_mask=0;
}
static void gb_return_targets(int restored)
{
    u32 i;
    pw_end(PW_BLOOM, restored);
    for (i = 0; i < 16; ++i)
        gb_surf[i] = gb_tex[i] = 0;
    if (restored)
        pw_trim();
}
static void gb_preview_release(void)
{
    if(gb_preview_mask)gb_return_targets(!pw_poisoned);
    gb_preview_mask=0;gb_preview_frame=~0u;
}
static void gc_free_targets(void)
{
    gc_surf = gc_tex = 0;
    gc_w = gc_h = 0;
}
static void gb_free(void)
{
    u32 i;
    gb_preview_release();
    gc_free_targets();
    gb_free_targets();
    for (i = 0; i < COUNT(gb_shader); i++)
        ms_release(&gb_shader[i]);
    gb_dev = 0;
    gb_linear_failed=gb_linear_cap=0;
    ms_release(&gc_lut_surf);ms_release(&gc_lut_tex);gc_lut_state=gc_lut_used=0;
#if PSU_BLOOM_OPTICAL
    gb_optical_state = 0;
#endif
}
static void gb_error(const char* why, GHR h)
{
    char b[240], *p = put(put(b, "bloom failure: "), why);
    g_emit(b, g_hex(p, " hr=", (u32)h));
    gb_fault = 1;
}
static GBCompile gb_get_compiler(void)
{
    char path[300];
    u32 n;
    if (!gb_compiler)
    {
        n = GetSystemDirectoryA(path, 260);
        if (n && n < 260)
        {
            *put(path + n, "\\d3dcompiler_47.dll") = 0;
            gb_compiler = LoadLibraryA(path);
            if (!gb_compiler)
            {
                *put(path + n, "\\d3dcompiler_43.dll") = 0;
                gb_compiler = LoadLibraryA(path);
            }
        }
    }
    return gb_compiler ? (GBCompile)GetProcAddress(gb_compiler, "D3DCompile") : 0;
}
static int gb_compile(void* d)
{
    static const char* entries[] = {
#if PSU_BLOOM_OPTICAL
        0,0,0,
#else
        "ExtractDownsample","Downsample","Upsample",
#endif
        "AddBloom","FullscreenVS"};
    GBCompile compile;
    u32 i;
    GHR h;
    void *blob = 0, *err = 0;
    if(gb_dev==d) {
        for(i=0;i<COUNT(entries);++i)if(entries[i]&&!gb_shader[i])break;
        if(i==COUNT(entries))return 1;
    }
    if (gb_dev != d)
        gb_free();
    gb_dev = d;
    compile = gb_get_compiler();
    if (!compile)
    {
        gb_error("D3DCompile unavailable", -1);
        return 0;
    }
    for (i = 0; i < 5; i++)
    {
        if (!entries[i]||gb_shader[i])
            continue;
        h = compile(gb_source, sizeof(gb_source) - 1, "PSU bloom", 0, 0, entries[i], i == 4 ? "vs_3_0" : "ps_3_0", 0, 0,
                    &blob, &err);
        if (h < 0 || !blob)
        {
            gp_compiler_diagnostic(err, "bloom compile diagnostic: ");
            ms_release(&err);
            ms_release(&blob);
            gb_error(entries[i], h);
            return 0;
        }
        ms_release(&err);
        h = GM(d, i == 4 ? 91 : 106, Gshader)(d, GM(blob, 3, GBPointer)(blob), &gb_shader[i]);
        ms_release(&blob);
        if (h < 0 || !gb_shader[i])
        {
            gb_error(entries[i], h);
            return 0;
        }
    }
    g_msg("bloom shaders compiled and created");
    return 1;
}
static u32 gb_auto_levels(u32 h)
{
    u32 n = 0;
    do
    {
        h = (h + 1) / 2;
        n++;
    } while (h > 48 && n < BP_LEVELS);
    return n;
}
/* Query the actual adapter for texture render-target post-PS blending.
 * The existing out-of-place graph remains the fallback. Cache via allocation. */
static int gb_blend_supported(void* d, u32 format)
{
    struct { u32 adapter, type; HANDLE window; u32 behavior; } c;
    struct { u32 w, h, refresh, format; } m;
    void* factory = 0;
    int ok = 0;
    typedef GHR(WIN* GetMode)(void*, u32, void*);
    typedef GHR(WIN* CheckFormat)(void*, u32, u32, u32, u32, u32, u32);
    if (GM(d, 9, Gout)(d, &c) < 0 || GM(d, 8, GetMode)(d, 0, &m) < 0 ||
        GM(d, 6, Gout)(d, &factory) < 0 || !factory)
        goto done;
    ok = GM(factory, 10, CheckFormat)(factory, c.adapter, c.type, m.format,
                                     1u | 0x80000u, 3, format) == 0;
done:
    ms_release(&factory);
    return ok;
}
static int gb_compile_blend(void* d)
{
    GBCompile compile;
    void *blob = 0, *err = 0;
    GHR h;
    if (gb_shader[7])
        return 1;
    compile = gb_get_compiler();
    if (!compile)
        return 0;
    h = compile(gb_source, sizeof(gb_source) - 1, "PSU bloom blend", 0, 0,
                "UpsampleBlend", "ps_3_0", 0, 0, &blob, &err);
    if (h >= 0 && blob)
        h = GM(d, 106, Gshader)(d, GM(blob, 3, GBPointer)(blob), &gb_shader[7]);
    if (h < 0)
        ms_release(&gb_shader[7]);
    ms_release(&blob);
    ms_release(&err);
    return gb_shader[7] != 0;
}
#if PSU_BLOOM_OPTICAL
/* Optical capability is cached per device. Rejection leaves native colour
 * intact; the retired graph is never selected in product builds. */
static int gb_optical_ready(void* d)
{
    static const char* names[]={"OpticalExtract","OpticalGaussian","OpticalDownsample","OpticalStreak","OpticalMix","GlowSnapshot"};
    struct {u32 adapter,type;HANDLE window;u32 behavior;} c;
    struct {u32 w,h,refresh,format;} m;
    typedef GHR(WIN* GetMode)(void*,u32,void*);
    typedef GHR(WIN* CheckFormat)(void*,u32,u32,u32,u32,u32,u32);
    void *f=0,*blob=0,*err=0;
    GBCompile compile;
    GHR h;
    u32 i;
    if(gb_optical_state) return gb_optical_state==1;
    if(GM(d,9,Gout)(d,&c)<0 || GM(d,8,GetMode)(d,0,&m)<0 ||
       GM(d,6,Gout)(d,&f)<0 || !f ||
       GM(f,10,CheckFormat)(f,c.adapter,c.type,m.format,1u|0x20000u,3,113u)<0)
        goto fail;
    compile=gb_get_compiler();
    if(!compile) goto fail;
    for(i=0;i<COUNT(names);++i) {
        h=compile(gb_source,sizeof(gb_source)-1,"PSU optical bloom",0,0,names[i],"ps_3_0",0,0,&blob,&err);
        if(h>=0 && blob)
            h=GM(d,106,Gshader)(d,GM(blob,3,GBPointer)(blob),&gb_shader[BO_EXTRACT+i]);
        if(h<0 || !gb_shader[BO_EXTRACT+i]) {
            gp_compiler_diagnostic(err,"optical bloom compile diagnostic: ");
            goto fail;
        }
        ms_release(&blob);ms_release(&err);
    }
    ms_release(&f);
    gb_optical_state=1;
    return 1;
fail:
    ms_release(&f);ms_release(&blob);ms_release(&err);
    for(i=BO_EXTRACT;i<=BO_SNAPSHOT;++i) ms_release(&gb_shader[i]);
    gb_optical_state=2;
    g_msg("optical bloom unavailable; native scene preserved");
    return 0;
}
#endif
/* Optional shader family: failure preserves the reference SDR path. */
static int gb_linear_entry(void* d,u32 id)
{
    static const char* names[]={"LinearExtractDownsample","LinearOpticalExtract","GT7DisplayGrade","LinearOpticalComposite","RawGlowView","GT7BakeLUT","GT7DisplayLUT","LinearOpticalLUT","GlowAdd"};
    GBCompile compile;void *blob=0,*err=0;GHR h=-1;
    u32 bit;
    if(id<GB_LINEAR_EXTRACT||id>GB_GLOW_ADD)return 0;
    bit=1u<<(id-GB_LINEAR_EXTRACT);
    if(gb_shader[id])return 1;
    if(gb_linear_failed&bit)return 0;
    compile=gb_get_compiler();
    if(compile)h=compile(gb_source,sizeof(gb_source)-1,"PSU linear optics",0,0,
        names[id-GB_LINEAR_EXTRACT],"ps_3_0",0,0,&blob,&err);
    if(h>=0&&blob)h=GM(d,106,Gshader)(d,GM(blob,3,GBPointer)(blob),&gb_shader[id]);
    if(h<0||!gb_shader[id]) {
        gp_compiler_diagnostic(err,"linear optics compile diagnostic: ");
        ms_release(&gb_shader[id]);gb_linear_failed|=bit;
    }
    ms_release(&blob);ms_release(&err);return gb_shader[id]!=0;
}
static int gb_linear_format(void* d)
{
    struct {u32 adapter,type;HANDLE window;u32 behavior;} c;
    struct {u32 w,h,refresh,format;} m;
    typedef GHR(WIN* GetMode)(void*,u32,void*);
    typedef GHR(WIN* CheckFormat)(void*,u32,u32,u32,u32,u32,u32);
    void* f=0;int ok=0;
    if(gb_linear_cap)return gb_linear_cap==1;
    if(GM(d,9,Gout)(d,&c)>=0&&GM(d,8,GetMode)(d,0,&m)>=0&&GM(d,6,Gout)(d,&f)>=0&&f)
        ok=GM(f,10,CheckFormat)(f,c.adapter,c.type,m.format,1u|0x20000u,3,113u)>=0;
    ms_release(&f);gb_linear_cap=ok?1:2;return ok;
}
static int gc_compile(void* d);
static int gc_alloc(void* d,u32 w,u32 h,u32 format);
static int gb_alloc(void* d, BPPlan* p, int in_place)
{
    PWLife life;u32 keep=0,result,shape=0;
    if(!p->count||p->count>BP_MAX_PASSES)return 0;
    result=p->pass[p->count-1].coarse;
#if PSU_BLOOM_OPTICAL
    if(p->levels>=3&&p->pass[0].kind==BO_EXTRACT)shape=12;
#endif
    if((gb_preview_request&(1u<<DB_BLOOM))&&result)keep|=1u<<result;
    if((gb_preview_request&(1u<<DB_GLARE))&&shape)keep|=1u<<shape;
    for(;;) {
        if(!bp_lifetime_preview(p,gb_wanted_format,keep,&life)||!pw_begin(d,PW_BLOOM))return 0;
        gb_free_targets();
        if(pw_acquire_graph(d,PW_BLOOM,&life,16,gb_tex,gb_surf))break;
        pw_end(PW_BLOOM,1);gb_free_targets();
        /* A debug window may extend lifetimes but may not prevent the real
           effect from running. Retry without its optional extended leases. */
        if(!keep||pw_poisoned)return 0;
        pw_discard_idle();keep=0;
    }
    gb_preview_mask=keep;gb_preview_result=result;gb_preview_shape=shape;
    for(u32 i=0;i<16;++i)if(keep&(1u<<i))gb_preview_size[i]=p->size[i];
    gb_w = p->size[0].w;
    gb_h = p->size[0].h;
    gb_n = p->levels;
    gb_format = gb_wanted_format;
    gb_in_place = (u32)in_place;
    return 1;
}
static int gb_states(void* d)
{
    static const u32 rs[][2] = {{7, 0},   {8, 3},    {14, 0},  {15, 0},  {19, 2},
                                {20, 2},  {22, 1},   {27, 0},  {28, 0},  {52, 0},
                                {136, 1}, {137, 0},  {151, 0}, {152, 0}, {162, 0xffffffffu},
                                {167, 0}, {168, 15}, {171, 1}, {174, 0}, {185, 0},
                                {194, 0}, {206, 0}};
    u32 i, j;
    GHR h;
    for (i = 0; i < COUNT(rs); i++)
        if ((h = GM(d, 57, Gset)(d, rs[i][0], rs[i][1])) < 0)
            return 0;
    for (i = 0; i < 16; i++)
        if (GM(d, 65, Gbind)(d, i, 0) < 0)
            return 0;
    for (j = 0; j < 4; j++)
    {
        static const u32 ss[][2] = {{1, 3}, {2, 3}, {3, 3}, {5, 2}, {6, 2}, {7, 0}, {10, 1}, {11, 0}};
        for (i = 0; i < COUNT(ss); i++)
            if (GM(d, 69, Gset2)(d, j, ss[i][0], ss[i][1]) < 0)
                return 0;
    }
    return GM(d, 39, Gout)(d, 0) >= 0 && GM(d, 89, GBFVF)(d, 0x102) >= 0 && GM(d, 92, Gout)(d, gb_shader[4]) >= 0;
}
static GHR gb_pass_parameter(void* d, void* target, void* src, void* coarse, BPSize dst, BPSize ss, BPSize cs, u32 shader,
                   int add, float parameter)
{
    float c[12];
    GBVertex q[4];
    float x, y;
    u32 i;
    GHR h;
    u32 vp[6] = {0, 0, 0, 0, 0, 0x3f800000u};
    if (GM(d, 65, Gbind)(d, 0, 0) < 0 || GM(d, 65, Gbind)(d, 1, 0) < 0 || GM(d,65,Gbind)(d,2,0)<0 || GM(d,65,Gbind)(d,3,0)<0)
        return -1;
    if ((h = GM(d, 37, Gbind)(d, 0, target)) < 0)
        return h;
    vp[2] = dst.w;
    vp[3] = dst.h;
    if ((h = GM(d, 47, Gout)(d, vp)) < 0)
        return h;
    if (GM(d, 65, Gbind)(d, 0, src) < 0 || GM(d, 65, Gbind)(d, 1, coarse) < 0 ||
        GM(d, 107, Gout)(d, gb_shader[shader]) < 0)
        return -1;
    if((shader==GB_LUT_GRADE||shader==GB_LUT_COMPOSITE)&&
       (gc_lut_state!=2||GM(d,65,Gbind)(d,2,gc_lut_tex)<0))return -1;
    c[0] = 1.0f / (float)ss.w;
    c[1] = 1.0f / (float)ss.h;
    c[2] = (float)gb_peak * .01f;
    c[3] = ((shader==2||shader==7)&&gb_spread==100)?1.0f:0.0f;
    c[4] = 1.0f / (float)cs.w;
    c[5] = 1.0f / (float)cs.h;
    c[6] = (float)gb_coarse * .01f;
    c[7] = (float)gb_spread * .01f;
    c[8] = (float)gb_threshold * .01f;
    c[9] = (float)gb_knee * .01f;
    c[10] = gb_view == 2 ? 4.0f : (float)gb_strength * .01f;
    c[11] = 0;
#if PSU_BLOOM_OPTICAL
    if(shader==BO_EXTRACT)c[11]=parameter;
    if(shader==BO_DOWN||shader==BO_SNAPSHOT)c[3]=(ss.w==2*dst.w&&ss.h==2*dst.h)?1.f:0.f;
    if(shader==BO_GAUSS){if(parameter>0)c[0]=0;else c[1]=0;}
    if(shader==BO_MIX){c[6]=parameter;c[3]=gb_coarse*.01f;}
#else
    (void)parameter;
#endif
    if(shader==GB_RAW_GLOW||shader==GB_GLOW_ADD)c[11]=parameter;
#if PSU_BLOOM_OPTICAL
    if((shader==GB_LINEAR_COMPOSITE||shader==GB_LUT_COMPOSITE)&&parameter>0) {
        if(!gb_glow_valid||gb_glow_frame!=g_frames||GM(d,65,Gbind)(d,3,gb_glow_tex)<0)return -1;
        c[11]=parameter;
    }
#endif
    if(shader==GB_LINEAR_EXTRACT||shader==GB_LINEAR_OPTICAL) {
        c[3]=gc_gamma*.01f;
        if(shader==GB_LINEAR_OPTICAL)c[11]=parameter;
    }
    if (shader == 5 || shader==GB_GT7 || shader==GB_LINEAR_COMPOSITE || shader==GB_LUT_GRADE || shader==GB_LUT_COMPOSITE)
    {
        c[8] = (float)gc_gamma * .01f;
        c[9] = (float)gc_sat * .01f;
    }
    if ((h = GM(d, 109, GBConst)(d, 0, c, 3)) < 0)
        return h;
    /* add=3 is internal convex reconstruction, independent of preview mode.
     * Explicitly reset factors on every pass, including the final ONE/ONE add. */
    if (GM(d, 57, Gset)(d, 19, add == 3 ? 5 : 2) < 0 ||
        GM(d, 57, Gset)(d, 20, add == 3 ? 6 : 2) < 0 ||
        GM(d, 57, Gset)(d, 27, add == 3 || (add == 1 && gb_view != 2)) < 0 ||
        GM(d, 57, Gset)(d, 168, add ? 7 : 15) < 0)
        return -1;
    x = 1.0f / (float)dst.w;
    y = 1.0f / (float)dst.h;
    for (i = 0; i < 4; i++)
    {
        q[i].x = (i & 1 ? 1.0f : -1.0f) - x;
        q[i].y = (i & 2 ? -1.0f : 1.0f) + y;
        q[i].z = 0;
        q[i].u = (i & 1) ? 1.0f : 0;
        q[i].v = (i & 2) ? 1.0f : 0;
    }
    return GM(d, 83, Gdrawup)(d, 5, 2, q, sizeof(GBVertex));
}
static GHR gb_pass(void* d,void* target,void* src,void* coarse,BPSize dst,BPSize ss,BPSize cs,u32 shader,int add)
{
    return gb_pass_parameter(d,target,src,coarse,dst,ss,cs,shader,add,0);
}
/* Persistent, immutable after bake; separate from transient pool. A failed
 * bake retains its objects until retirement (they may still be bound). */
static int gc_lut_prepare(void* d)
{
    GDesc desc;
    if(gc_lut_state)return gc_lut_state!=3;
    if(!gb_linear_format(d)||!gb_linear_entry(d,GB_LUT_BAKE)||
       !gb_linear_entry(d,GB_LUT_GRADE)||!gb_linear_entry(d,GB_LUT_COMPOSITE)||
       GM(d,23,Gtex_create)(d,1089,33,1,1,113,0,&gc_lut_tex,0)<0||!gc_lut_tex||
       GM(gc_lut_tex,18,Gobj)(gc_lut_tex,0,&gc_lut_surf)<0||!gc_lut_surf||
       !ms_desc(gc_lut_surf,&desc)||desc.w!=1089||desc.h!=33||desc.format!=113||desc.ms) {
        ms_release(&gc_lut_surf);ms_release(&gc_lut_tex);gc_lut_state=3;return 0;
    }
    gc_lut_state=1;return 1;
}
/* Called only inside the existing captured post state; no native writes. */
static int gc_lut_bake(void* d)
{
    BPSize sz={1089,33};
    if(gc_lut_state==1) {
        if(gb_pass(d,gc_lut_surf,0,0,sz,sz,sz,GB_LUT_BAKE,0)<0)gc_lut_state=3;
        else gc_lut_state=2;
    }
    return gc_lut_state==2;
}
#if PSU_BLOOM_OPTICAL
#include "bloom_optical_live.inc"
#endif
static void gb_run(void* d)
{
    BPPlan plan;
    GDesc desc;
    void *rt = 0, *ds = 0, *tex = 0, *surf = 0, *state = 0, *vb = 0, *other = 0;
    u32 offset = 0, stride = 0, vp[6], i, shader;
    GHR h = 0;
    int changed = 0, ok = 0, restore_ok = 1, paired = 0, in_place = 0, leased = 0;
    int linear=0,grade_lease=0,lut=0;
    char line[180], *p;
#if PSU_BLOOM_OPTICAL
    int optical=0,direct=0;
    void* glow=0;
#endif
    if (!gb_enabled || gb_view == 1 || gb_fault || pw_poisoned || g_multithread || g_recording || ms_scene_lost || (ms_active && ms_fault) ||
        gb_frame == g_frames)
        return;
    gb_frame = g_frames;
    if (GM(d, 38, Gobj)(d, 0, &rt) < 0 || !rt || !ms_desc(rt, &desc) || (desc.format != 21 && desc.format != 36))
        goto skip;
    paired = ms_active && rt == ms_color[0] && ms_logical[0] == MS_NATIVE_SURFACE(0) && desc.ms == ms_request;
    if (!paired && (rt != MS_NATIVE_SURFACE(0) || desc.ms))
        goto skip;
    tex = MS_NATIVE_TEXTURE(0);
    if (!tex || GM(tex, 10, GU0)(tex) != 3 || GM(tex, 18, Gobj)(tex, 0, &surf) < 0 || surf != MS_NATIVE_SURFACE(0))
        goto skip;
    /* Combined mode resolves A for sampling but composites into the live MSAA
       attachment. The ensuing native target switch resolves the new result. */

    for (i = 1; i < 4; i++)
    {
        if (GM(d, 38, Gobj)(d, i, &other) >= 0 && other)
        {
            ms_release(&other);
            goto skip;
        }
        ms_release(&other);
    }
    if (GM(d, 40, Gout)(d, &ds) < 0 || GM(d, 48, Gout)(d, vp) < 0 ||
        GM(d, 101, GBGetStream)(d, 0, &vb, &offset, &stride) < 0)
        goto skip;
    if (vp[0] || vp[1] || vp[2]!=desc.w || vp[3]!=desc.h || vp[4] || vp[5]!=0x3f800000u)
        goto skip;
    if(gb_view==3)gb_raw_status=4;
    if (!gb_compile(d))
        goto skip;
    /* Raw view uses the borrowed, same-frame emitter snapshot directly.
       No extra allocation, no pyramid, no retained debug pointer. */
    if(gb_view==3) {
        void* raw=0;
        BPSize full={desc.w,desc.h},small=full;
        gb_raw_status=4;
        if(!gb_linear_entry(d,GB_RAW_GLOW))goto skip;
#if PSU_BLOOM_OPTICAL
        if(gb_glow_valid&&gb_glow_frame==g_frames&&gb_glow_tex) {
            raw=gb_glow_tex;small.w=gb_glow_w;small.h=gb_glow_h;
        }
#endif
        h=GM(d,59,GBStateBlock)(d,1,&state);
        if(h<0||!state)goto skip;
        changed=1;
        if(!gb_states(d))goto done;
        h=gb_pass_parameter(d,rt,raw,0,full,small,small,GB_RAW_GLOW,2,raw?1.f:0.f);
        if(h<0)goto done;
        gb_raw_status=raw?1:PSU_BLOOM_OPTICAL?2:3;
        ok=1;goto done;
    }
#if PSU_BLOOM_OPTICAL
    if(!gb_optical_ready(d)){gb_fault=1;goto skip;}
#endif
    /* Grade opt-in selects the combined linear route. Never change native
       blend domain or comparison modes. Preflight before any pass. */
    if(gc_enabled&&!gc_fault&&gc_frame!=g_frames&&gb_view==0&&gb_linear_format(d)&&
       gb_linear_entry(d,PSU_BLOOM_OPTICAL?GB_LINEAR_OPTICAL:GB_LINEAR_EXTRACT)&&gb_linear_entry(d,GB_LINEAR_COMPOSITE)&&
       (paired||gc_compile(d))) {
        if(paired||gc_alloc(d,desc.w,desc.h,desc.format)) {
            linear=1;grade_lease=!paired;
        }
    }
#if PSU_BLOOM_OPTICAL
    if(!bo_build(&plan,desc.w,desc.h,gb_levels&&gb_levels<5?gb_levels:5))goto skip;
    gb_wanted_format=113;
    if(!gb_alloc(d,&plan,0)) {
        /* Combined grading can increase live pressure. Retry only the same
           optical graph, before any native write, with grade scratch released. */
        if(!grade_lease||pw_poisoned)goto skip;
        pw_end(PW_GRADE,1);gc_free_targets();grade_lease=0;linear=0;
        pw_discard_idle();
        if(!gb_alloc(d,&plan,0))goto skip;
    }
    optical=leased=1;
    if(gb_glow_valid && gb_glow_frame==g_frames && gb_glow_w==plan.size[2].w && gb_glow_h==plan.size[2].h)
        glow=gb_glow_tex;
    direct=glow&&gb_glow_gain&&gb_view==0&&gb_glow_bypass_frame==g_frames;
    if(direct&&!linear&&!gb_linear_entry(d,GB_GLOW_ADD))direct=0;
#else
    if(!leased) {
        gb_wanted_format = linear?113u:desc.format;
        if (!bp_build(&plan, desc.w, desc.h, gb_levels ? gb_levels : gb_auto_levels(desc.h)))
            goto skip;
        if (gb_w == desc.w && gb_h == desc.h && gb_n == plan.levels && gb_format == gb_wanted_format)
            in_place = gb_in_place;
        else
            in_place = gb_blend_supported(d, gb_wanted_format) && gb_compile_blend(d);
        if (in_place) bp_in_place(&plan);
        if (!gb_alloc(d, &plan, in_place)) {
            if(!linear) { gb_error("scratch workspace", -1); goto skip; }
            /* No native writes yet. Release output scratch and retry legacy. */
            if(grade_lease){pw_end(PW_GRADE,1);gc_free_targets();grade_lease=0;}
            linear=0;gb_wanted_format=desc.format;
            if(!bp_build(&plan,desc.w,desc.h,gb_levels?gb_levels:gb_auto_levels(desc.h)))goto skip;
            in_place=gb_blend_supported(d,desc.format)&&gb_compile_blend(d);
            if(in_place)bp_in_place(&plan);
            if(!gb_alloc(d,&plan,in_place)){gb_error("scratch workspace",-1);goto skip;}
        }
        leased = 1;
    }
#endif
    /* No resolve or native write until the complete graph is admitted. */
    if(paired&&!ms_resolve(d,0,1))goto skip;
    if(linear)lut=gc_lut_prepare(d);
    h = GM(d, 59, GBStateBlock)(d, 1, &state);
    if (h < 0 || !state)
    {
        gb_error("CreateStateBlock", h);
        goto skip;
    } /* D3DSBT_ALL is captured on creation. */
    changed = 1;
    if (!gb_states(d))
    {
        h = -1;
        goto done;
    }
    if(lut)lut=gc_lut_bake(d);
    if(linear)gb_linear_attempted=1;
    for (i = 0; i < plan.count; i++)
    {
        BPPass* pass = &plan.pass[i];
        BPSize a = plan.size[pass->src], b = plan.size[pass->coarse];
        void* source = pass->src ? gb_tex[pass->src] : tex;
        void* coarse = pass->coarse ? gb_tex[pass->coarse] : 0;
        void* dst = gb_surf[pass->dst];
        float parameter=0;
        if (pass->kind == 2)
        {
            if(linear) {
                /* Keep native A unchanged until the final RGB-only submission.
                   Non-MSAA A is sampled into separate mapped SDR scratch. */
                source=tex;a=plan.size[0];dst=paired?rt:gc_surf;shader=lut?GB_LUT_COMPOSITE:GB_LINEAR_COMPOSITE;
#if PSU_BLOOM_OPTICAL
                parameter=direct?gb_glow_gain*.01f:0;
#endif
            } else {
                source = coarse;
                a = b;
                coarse = 0;
                dst = rt;
                shader = 3;
            }
        }
        else {
#if PSU_BLOOM_OPTICAL
            if(optical) {
                shader=pass->kind;parameter=pass->param;
                if(shader==BO_EXTRACT) {
                    if(linear)shader=GB_LINEAR_OPTICAL;
                    coarse=glow?glow:tex;b=glow?plan.size[2]:a;parameter=glow?gb_glow_gain*.01f:0;
                } else if(shader==BO_MIX && pass->dst==12) parameter=gb_glare_shape*.01f;
            } else
#endif
                shader = pass->kind == 3 ? 7 : pass->kind == 1 ? 2 : i ? 1 : linear ? GB_LINEAR_EXTRACT : 0;
        }
        /* Never run a second grade after attempting the native mapped write. */
        if(linear&&pass->kind==2&&paired)gc_frame=g_frames;
        h = gb_pass_parameter(d, dst, source, coarse, pass->size, a, b, shader,
                              pass->kind == 3 ? 3 : pass->kind == 2 ? (linear?(paired?2:0):1):0, parameter);
        if (h < 0)
            goto done;
        if(linear&&pass->kind==2&&!paired) {
            gc_frame=g_frames;
            h=gb_pass(d,rt,gc_tex,0,plan.size[0],plan.size[0],plan.size[0],6,2);
            if(h<0)goto done;
        }
    }
#if PSU_BLOOM_OPTICAL
    if(direct&&!linear) {
        h=gb_pass_parameter(d,rt,glow,0,plan.size[0],plan.size[2],plan.size[2],GB_GLOW_ADD,1,gb_glow_gain*.01f);
        if(h<0)goto done;
    }
#endif
    ok = 1;
done:
    if (changed)
    { /* Explicit targets, viewport and stream are restored in addition to the complete state block. */
        if (GM(d, 65, Gbind)(d, 0, 0) < 0)
            restore_ok = 0;
        if (GM(d, 65, Gbind)(d, 1, 0) < 0)
            restore_ok = 0;
        if (GM(d,65,Gbind)(d,2,0)<0)restore_ok=0;
        if (GM(d,65,Gbind)(d,3,0)<0)restore_ok=0;
        if (ms_restore_pair(d, rt, ds) < 0)
            restore_ok = 0;
        if (ms_restore_block(state) < 0)
            restore_ok = 0;
        if (GM(d, 100, GBSetStream)(d, 0, vb, offset, stride) < 0)
            restore_ok = 0;
        if (GM(d, 47, Gout)(d, vp) < 0)
            restore_ok = 0;
        if (!restore_ok)
            gb_error("restore game state", -1);
        else if (!ok)
            gb_error("execute pass", h);
    }
    if(gb_view==3&&!restore_ok){gb_raw_status=4;pw_poisoned=1;}
    if (ok && restore_ok)
    {
        gb_runs++;
        if(gb_view==3)goto skip;
        if(linear){gc_runs++;gc_map_actual=2;gb_linear_completed=1;gc_lut_used=lut;}
#if PSU_BLOOM_OPTICAL
        if(direct)gb_glow_direct_uses++;
        if(glow && !gb_glow_uses++) g_msg("optical bloom: authored glow consumed");
#endif
        if (gb_runs == 1)
        {
            p = g_num(put(line, "bloom active"), " levels=", plan.levels);
            p = g_num(p, " passes=", plan.count);
            p = g_num(p, " in_place=", in_place);
#if PSU_BLOOM_OPTICAL
            p = g_num(p, " optical=", optical);
#endif
            g_emit(line, g_num(p, " strength=", gb_strength));
        }
    }
skip:
    if(leased&&ok&&restore_ok&&gb_preview_mask)gb_preview_frame=g_frames;
    else if(leased){gb_return_targets(restore_ok);gb_preview_mask=0;gb_preview_frame=~0u;}
    if(grade_lease){pw_end(PW_GRADE,restore_ok);gc_free_targets();}
    if (!ok)
        gb_skips++;
    ms_release(&vb);
    ms_release(&state);
    ms_release(&surf);
    ms_release(&ds);
    ms_release(&rt);
}

/* Independent SDR display transform at the ordered pre-UI boundary.
 * In MSAA mode resolve A for reading and write to the live MSAA attachment.
 * Without MSAA grade into scratch then copy RGB back. No depth modification. */
static void gc_error(const char* why, GHR h)
{
    char b[240], *p = put(put(b, "display grade failure: "), why);
    g_emit(b, g_hex(p, " hr=", (u32)h));
    gc_fault = 1;
}
static int gc_compile(void* d)
{
    static const char* entry[] = {"FullscreenVS", "DisplayGrade", "DisplayCopy"};
    GBCompile compile;
    u32 i;
    GHR h;
    void *blob = 0, *err = 0;
    if (gb_dev != d)
    {
        gb_free();
        gb_dev = d;
    }
    if (gb_shader[4] && gb_shader[5] && gb_shader[6])
        return 1;
    compile = gb_get_compiler();
    if (!compile)
    {
        gc_error("D3DCompile unavailable", -1);
        return 0;
    }
    for (i = 0; i < 3; i++)
    {
        if (gb_shader[4 + i])
            continue;
        h = compile(gb_source, sizeof(gb_source) - 1, "PSU display", 0, 0, entry[i], i ? "ps_3_0" : "vs_3_0", 0, 0,
                    &blob, &err);
        if (h < 0 || !blob)
        {
            gp_compiler_diagnostic(err, "display compile diagnostic: ");
            ms_release(&err);
            ms_release(&blob);
            gc_error(entry[i], h);
            return 0;
        }
        ms_release(&err);
        h = GM(d, i ? 106 : 91, Gshader)(d, GM(blob, 3, GBPointer)(blob), &gb_shader[4 + i]);
        ms_release(&blob);
        if (h < 0 || !gb_shader[4 + i])
        {
            gc_error(entry[i], h);
            return 0;
        }
    }
    g_msg("display grade shaders compiled and created");
    return 1;
}
static int gc_alloc(void* d, u32 w, u32 h,u32 format)
{
    if (!pw_begin(d, PW_GRADE))
        return 0;
    if (!pw_acquire(d, PW_GRADE, w, h, format, &gc_tex, &gc_surf))
    {
        pw_end(PW_GRADE, 1);
        return 0;
    }
    gc_w = w;
    gc_h = h;
    return 1;
}
static void gc_run(void* d)
{
    GDesc desc;
    BPSize sz;
    void *rt = 0, *ds = 0, *tex = 0, *surf = 0, *state = 0, *vb = 0, *other = 0;
    u32 offset = 0, stride = 0, vp[6], i, map_shader=5;
    GHR h = 0;
    int changed = 0, ok = 0, restore_ok = 1, paired = 0, leased = 0,lut=0;
    char line[180], *p;
    if (!gc_enabled || gc_fault || pw_poisoned || g_multithread || g_recording || ms_scene_lost || (ms_active && ms_fault) ||
        gc_frame == g_frames || (gb_enabled && gb_view >= 2))
        return;
    if (GM(d,38,Gobj)(d,0,&rt)<0||!rt||!ms_desc(rt,&desc)||
        (desc.format!=21&&desc.format!=22&&desc.format!=36)||!desc.w||!desc.h)
        goto skip;
    paired = ms_active && rt == ms_color[0] && ms_logical[0] == MS_NATIVE_SURFACE(0) && desc.ms == ms_request;
    if (!paired && (rt != MS_NATIVE_SURFACE(0) || desc.ms))
        goto skip;
    tex = MS_NATIVE_TEXTURE(0);
    if (!tex || GM(tex, 10, GU0)(tex) != 3 || GM(tex, 18, Gobj)(tex, 0, &surf) < 0 || surf != MS_NATIVE_SURFACE(0))
        goto skip;
    for (i = 1; i < 4; i++)
    {
        if (GM(d, 38, Gobj)(d, i, &other) >= 0 && other)
        {
            ms_release(&other);
            goto skip;
        }
        ms_release(&other);
    }
    if (GM(d, 40, Gout)(d, &ds) < 0 || GM(d, 48, Gout)(d, vp) < 0 ||
        GM(d, 101, GBGetStream)(d, 0, &vb, &offset, &stride) < 0)
        goto skip;
    if (vp[0] || vp[1] || vp[2]!=desc.w || vp[3]!=desc.h || vp[4] || vp[5]!=0x3f800000u)
        goto skip;
    gc_frame=g_frames;
    if (!gc_compile(d) || pw_poisoned)
        goto skip;
    if(gb_linear_entry(d,GB_GT7))map_shader=GB_GT7;
    lut=gc_lut_prepare(d);
    if (!paired)
    {
        if (!gc_alloc(d, desc.w, desc.h,desc.format))
            goto skip;
        leased = 1;
    }
    if (paired && !ms_resolve(d, 0, 1))
        goto skip;
    h = GM(d, 59, GBStateBlock)(d, 1, &state);
    if (h < 0 || !state)
    {
        gc_error("CreateStateBlock", h);
        goto skip;
    } /* D3DSBT_ALL is captured on creation. */
    changed = 1;
    if (!gb_states(d))
    {
        h = -1;
        goto done;
    }
    if(lut&&gc_lut_bake(d))map_shader=GB_LUT_GRADE;
    sz.w = desc.w;
    sz.h = desc.h;
    h = gb_pass(d, paired ? rt : gc_surf, tex, 0, sz, sz, sz, map_shader, paired ? 2 : 0);
    if (h < 0)
        goto done;
    if (!paired)
    {
        h = gb_pass(d, rt, gc_tex, 0, sz, sz, sz, 6, 2);
        if (h < 0)
            goto done;
    }
    ok = 1;
done:
    if (changed)
    {
        if (GM(d, 65, Gbind)(d, 0, 0) < 0)
            restore_ok = 0;
        if (GM(d, 65, Gbind)(d, 1, 0) < 0)
            restore_ok = 0;
        if (GM(d,65,Gbind)(d,2,0)<0)restore_ok=0;
        if (GM(d,65,Gbind)(d,3,0)<0)restore_ok=0;
        if (ms_restore_pair(d, rt, ds) < 0)
            restore_ok = 0;
        if (ms_restore_block(state) < 0)
            restore_ok = 0;
        if (GM(d, 100, GBSetStream)(d, 0, vb, offset, stride) < 0)
            restore_ok = 0;
        if (GM(d, 47, Gout)(d, vp) < 0)
            restore_ok = 0;
        if (!restore_ok)
            gc_error("restore game state", -1);
        else if (!ok)
            gc_error("execute pass", h);
    }
    if (ok && restore_ok)
    {
        gc_runs++;
        gc_map_actual=(map_shader==GB_GT7||map_shader==GB_LUT_GRADE)?1:3;
        gc_lut_used=map_shader==GB_LUT_GRADE;
        if (gc_runs == 1)
        {
            p = g_num(put(line, "display grade active"), " gamma_x100=", gc_gamma);
            p = g_num(p, " saturation=", gc_sat);
            g_emit(line, g_num(p, " msaa=", paired));
        }
    }
skip:
    if (leased)
    {
        pw_end(PW_GRADE, restore_ok);
        gc_free_targets();
        if (restore_ok)
            pw_trim();
    }
    else if (!restore_ok)
        pw_poisoned = 1;
    if (!ok || !restore_ok)
        gc_skips++;
    ms_release(&vb);
    ms_release(&state);
    ms_release(&surf);
    ms_release(&ds);
    ms_release(&rt);
}
