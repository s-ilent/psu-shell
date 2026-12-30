"""Exercise actual graphics command owner with the strict scene-MSAA COM mock."""
from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import ast, subprocess, tempfile
root = _REPO_ROOT
source = ast.parse((root/'graphics/test_scene_msaa.py').read_text())
mock = ast.literal_eval(next(n.value for n in source.body if isinstance(n, ast.Assign) and any(isinstance(t, ast.Name) and t.id == 'src' for t in n.targets)))
# The real surface allocator and strict reference-counting device are reused.
head = mock.split('int main(void){', 1)[0]
setup = mock.split('int main(void){', 1)[1].split('/* Native shadow pass',1)[0]
setup = setup[:setup.index('HOST_CHECK(!ms_switch')]
state = r'''
#include "debug/debug_api.h"
#include "core/debug_controls.h"
#define FEATURE_SCENE_PRECISION 12
#define FEATURE_PRESENT_PRECISION 13
#define FEATURE_SCENE_MSAA 16
#define FEATURE_CUTOUT_AA 17
#define FEATURE_PER_PIXEL 18
#define FEATURE_BLOOM 19
#define FEATURE_GRAPHICS_CAPTURE 20
#define FEATURE_LIVE_AO 21
#define FEATURE_SOFT_PARTICLES 22
#define FEATURE_DISPLAY_GRADE 23
#define FEATURE_SDF_FONT 25
#define FEATURE_LIVE_GRAPHICS_TEST 26
static u32 gb_glow_gain=160,gb_glare_shape=70,gb_glow_captures,gb_glow_uses,gb_glow_bypass_departures,gb_glow_departures;
static u32 flags,render_generation=1,graphics_msaa_samples=4,graphics_distance_scale=100;
static int feature_enabled(u32 f){return (flags&(1u<<f))!=0;}
static void *render_device=&device,*gp_module;
static int ready=1,b_active;
static int gp_active(void*d){return ready&&d==render_device;}
static u32 ga_fault,ga_ssaa_supported=1,ga_mode=1,ga_paused=1;
static u32 pl_fault,pl_enabled,pl_draws,gb_fault,gb_enabled,gb_strength=35,gb_threshold=70,gb_view,gb_runs;
static u32 gb_knee=20,gb_peak=25,gb_spread=150,gb_coarse=80,gb_levels,gc_gamma=235,gc_sat=100;
static u32 rp_live_fault,ao_live_fault,gu_fault,dn_fault,rp_buffer_fault,sp_fault,gc_fault,fs_fault;
static u32 fw_enabled,fw_fault,fw_tex_fault,fw_queued,fw_draws,fw_baseline,rp_forward_lost,sp_direct;
static int fw_can_withhold_colour(void){return 1;}
static u32 rp_live_runs,sp_draws,gc_runs,fs_draws,g_live_ao,g_soft_particles,gc_enabled,g_ao_phases=2,gr_enabled;
static u32 g_capture_active,g_capture_requested,g_limit,gp_paths_ok=1;
static u32 df_mode,df_profile,df_radius=12,df_fault,df_runs,df_skips,df_actual;
static u32 mt_debug,mt_debug_fault,mt_mask_fault,mt_mask_count,md_draws,mt_prepared,mt_light,md_lit_fault,md_lit_draws;
static u32 fs_enabled,fs_pack_count,fs_cache_prefer_a8,pack_opens,pack_available;
static int fs_pack_open(void*m){(void)m;pack_opens++;fs_pack_count=pack_available?8167:0;return fs_pack_count!=0;}
static int fs_cache_a8_supported(void*d){HOST_CHECK(d==render_device);return 1;}
static u32 state=5,transition,field_root=0x12345678u,native_scene=2,native_object=2,native_threshold=0x44bb8000u,native_block;
static volatile u32 *native_ptr(u32 va,int write){
    if(write&&native_block)return 0;
    switch(va){case 0xd532f8u:return &state;case 0xd53320u:return &transition;case 0xd61c60u:return &field_root;
    case 0x9a3b04u:return &native_scene;case 0x9a3b08u:return &native_object;case 0x96d018u:return &native_threshold;default:HOST_CHECK(0);return 0;}
}
#define GP_NATIVE_PTR(va,write) native_ptr(va,write)
#include "graphics/modules/graphics_live.inc"
static void apply(u32 a,u32 v){gp_live_queue(a,v);HOST_CHECK(gp_live_action==a+1);gp_live_begin();HOST_CHECK(!gp_live_action);}
'''
body = r'''
    const u32 all=(1u<<GL_COUNT)-1;
    const u32 admitted=PSU_BLOOM_OPTICAL?all:(all&~GL_OPTICAL_TUNING);
    unsigned checked=0;
    for(u32 a=0;a<GL_COUNT+2;a++)for(u32 v=0;v<=802;v++){
        int valid=a>=GL_COUNT?0:a==GL_MSAA?(v==0||v==2||v==4||v==8):a==GL_AO_PHASES?(v==1||v==2||v==4):a==GL_BLOOM_STRENGTH||a==GL_BLOOM_THRESHOLD?v<=100:a==GL_BLOOM_VIEW?v<=3:a==GL_CAPTURE?v==1:a==GL_BLOOM_KNEE||a==GL_BLOOM_PEAK||a==GL_BLOOM_COARSE?v<=100:a==GL_BLOOM_SPREAD?v>=25&&v<=300:a==GL_BLOOM_LEVELS?v<=7:a==GL_GRADE_GAMMA?v>=100&&v<=300:a==GL_GRADE_SAT?v<=150:a==GL_NATIVE_SCENE||a==GL_NATIVE_OBJECT?v<=2:a==GL_DOF_MODE?v<=3:a==GL_DOF_RADIUS?v>=2&&v<=32:a==GL_GLOW_GAIN?v<=800:a==GL_GLARE_SHAPE?v<=100:v<=1;
        HOST_CHECK(gl_request_valid(a,v,all)==valid);HOST_CHECK(!gl_request_valid(a,v,0));
        PsuDebugCommand c={0};c.mask=PSU_TEST_GRAPHICS;c.graphics_action=a;c.graphics_value=v;
        HOST_CHECK(debug_command_valid(&c,PSU_TEST_GRAPHICS)==valid);c.mask|=PSU_TEST_AF;HOST_CHECK(!debug_command_valid(&c,63));checked++;
    }
    HOST_CHECK(!gp_live_available());
    flags=1u<<FEATURE_LIVE_GRAPHICS_TEST;mt_prepared=1;HOST_CHECK(gp_live_available()==(admitted&~GL_BIT(GL_CAPTURE)));
    flags|=(1u<<FEATURE_SCENE_PRECISION)|(1u<<FEATURE_PRESENT_PRECISION);g_limit=4;HOST_CHECK(gp_live_available()==admitted);
    HOST_CHECK(!fw_enabled);apply(GL_FORWARD,1);HOST_CHECK(fw_enabled&&g_live_ao&&pl_enabled&&gr_enabled);apply(GL_FORWARD,0);HOST_CHECK(!fw_enabled);apply(GL_AO,0);
    gp_live_queue(GL_BLOOM,1);HOST_CHECK(!gb_enabled&&gp_live_action);gp_live_queue(GL_LIGHT,1);HOST_CHECK(gp_live_action==GL_BLOOM+1);
    b_active=1;gp_live_begin();HOST_CHECK(!gb_enabled&&gp_live_action);b_active=0;gp_live_begin();HOST_CHECK(gb_enabled&&!gp_live_action);
    apply(GL_BLOOM_STRENGTH,62);apply(GL_BLOOM_THRESHOLD,44);apply(GL_BLOOM_VIEW,2);HOST_CHECK(gb_strength==62&&gb_threshold==44&&gb_view==2);apply(GL_BLOOM_VIEW,3);HOST_CHECK(gb_view==3);apply(GL_BLOOM_VIEW,2);
    apply(GL_BLOOM_KNEE,32);apply(GL_BLOOM_PEAK,61);apply(GL_BLOOM_SPREAD,225);apply(GL_BLOOM_COARSE,40);apply(GL_BLOOM_LEVELS,5);apply(GL_GRADE_GAMMA,220);apply(GL_GRADE_SAT,90);
    HOST_CHECK(gb_knee==32&&gb_peak==61&&gb_spread==225&&gb_coarse==40&&gb_levels==5&&gc_gamma==220&&gc_sat==90);
    if(PSU_BLOOM_OPTICAL){apply(GL_GLOW_GAIN,250);apply(GL_GLARE_SHAPE,45);HOST_CHECK(gb_glow_gain==250&&gb_glare_shape==45);}else {gp_live_queue(GL_GLOW_GAIN,250);HOST_CHECK(!gp_live_action);}
    for(u32 old=0;old<3;old++)for(u32 tier=0;tier<3;tier++){
        native_scene=native_object=old;native_threshold=gp_scene_distance_bits(old);
        apply(GL_NATIVE_SCENE,tier);apply(GL_NATIVE_OBJECT,tier);HOST_CHECK(native_scene==tier&&native_object==tier&&native_threshold==gp_scene_distance_bits(tier));
    }
    graphics_distance_scale=150;native_scene=native_object=2;native_threshold=gp_scene_distance_bits(2);
    HOST_CHECK(!(gp_live_available()&GL_BIT(GL_NATIVE_SCENE))&&(gp_live_available()&GL_BIT(GL_NATIVE_OBJECT)));
    gp_live_queue(GL_NATIVE_SCENE,0);HOST_CHECK(!gp_live_action&&native_scene==2&&native_threshold==gp_scene_distance_bits(2));
    graphics_distance_scale=100;
    native_scene=2;native_threshold=0x12345678;HOST_CHECK(!(gp_live_available()&GL_BIT(GL_NATIVE_SCENE)));gp_live_queue(GL_NATIVE_SCENE,0);HOST_CHECK(!gp_live_action&&native_scene==2&&native_threshold==0x12345678);native_threshold=gp_scene_distance_bits(2);
    gp_live_queue(GL_NATIVE_SCENE,0);field_root++;gp_live_begin();HOST_CHECK(native_scene==2&&native_threshold==gp_scene_distance_bits(2));
    gp_live_queue(GL_NATIVE_OBJECT,0);transition=1;gp_live_begin();HOST_CHECK(native_object==2);transition=0;
    native_block=1;HOST_CHECK(!(gp_live_available()&(GL_BIT(GL_NATIVE_SCENE)|GL_BIT(GL_NATIVE_OBJECT))));native_block=0;
    state=0;HOST_CHECK(!(gp_live_available()&(GL_BIT(GL_NATIVE_SCENE)|GL_BIT(GL_NATIVE_OBJECT))));state=5;
    apply(GL_MATERIAL_ID,1);HOST_CHECK(mt_debug&&pl_enabled);apply(GL_MATERIAL_ID,0);HOST_CHECK(!mt_debug&&pl_enabled);apply(GL_MATERIAL_ID,1);mt_mask_fault=1;apply(GL_MATERIAL_ID,0);HOST_CHECK(!mt_debug&&!(gp_live_available()&GL_BIT(GL_MATERIAL_ID)));mt_mask_fault=0;
    apply(GL_MATERIAL_LIGHT,1);HOST_CHECK(mt_light&&pl_enabled);apply(GL_MATERIAL_LIGHT,0);HOST_CHECK(!mt_light&&pl_enabled);apply(GL_MATERIAL_LIGHT,1);md_lit_fault=1;apply(GL_MATERIAL_LIGHT,0);HOST_CHECK(!mt_light&&!(gp_live_available()&GL_BIT(GL_MATERIAL_LIGHT)));md_lit_fault=0;
    apply(GL_AO,1);HOST_CHECK(g_live_ao&&pl_enabled&&gr_enabled);apply(GL_AO_PHASES,4);HOST_CHECK(g_ao_phases==4);apply(GL_SOFT,1);HOST_CHECK(g_soft_particles);apply(GL_LIGHT,0);HOST_CHECK(!pl_enabled&&!g_live_ao&&!g_soft_particles);
    apply(GL_GRADE,1);HOST_CHECK(gc_enabled);apply(GL_SDF,1);HOST_CHECK(fs_enabled&&!fs_pack_count&&pack_opens==1);apply(GL_SDF,0);pack_available=1;apply(GL_SDF,1);HOST_CHECK(fs_pack_count==8167&&fs_cache_prefer_a8&&pack_opens==2);
    apply(GL_DOF_MODE,3);apply(GL_DOF_RADIUS,22);apply(GL_DOF_PROFILE,1);HOST_CHECK(df_mode==3&&df_radius==22&&df_profile==1&&gr_enabled);df_fault=1;apply(GL_DOF_MODE,0);HOST_CHECK(!df_mode);df_fault=0;
    apply(GL_CAPTURE,1);HOST_CHECK(g_capture_requested&&!gp_live_available());gp_live_cancel();g_capture_active=1;HOST_CHECK(!gp_live_available());gp_live_queue(GL_LIGHT,1);HOST_CHECK(!gp_live_action);g_capture_active=0;
    gp_live_queue(GL_LIGHT,1);render_generation++;gp_live_begin();HOST_CHECK(!pl_enabled&&!gp_live_action);gp_live_queue(GL_LIGHT,1);gp_live_cancel();gp_live_begin();HOST_CHECK(!pl_enabled);
    // Real MSAA manager: finish and restore old pair, free inactive resources,
    // recreate at a different sample count, then return to native rendering.
    HOST_CHECK(!ms_switch(&device,0x49b497,0,a)&&ms_active);HOST_CHECK(((S*)rt)->d.ms==4);HOST_CHECK(!gp_live_available());gp_live_queue(GL_MSAA,2);HOST_CHECK(!gp_live_action);ms_finish(&device);HOST_CHECK(!ms_active&&rt==a&&ds==depth);bind(&rt,back);
    void* old_color=ms_color[0];void* old_depth=ms_depth;HOST_CHECK(((S*)old_color)->refs&&((S*)old_depth)->refs);
    apply(GL_MSAA,2);HOST_CHECK(ms_request==2&&!ms_color[0]&&!ms_depth&&!((S*)old_color)->refs&&!((S*)old_depth)->refs);
    HOST_CHECK(!ms_switch(&device,0x49b497,0,a)&&ms_active&&((S*)rt)->d.ms==2&&((S*)ds)->d.ms==2);ms_finish(&device);bind(&rt,back);
    apply(GL_MSAA,0);HOST_CHECK(!ms_request&&ga_paused&&!ms_color[0]&&!ms_depth);HOST_CHECK(!ms_switch(&device,0x49b497,0,a)&&!ms_active&&rt==a&&ds==depth);bind(&rt,back);
    apply(GL_CUTOUT,1);HOST_CHECK(ms_request==4&&!ga_paused);apply(GL_MSAA,8);HOST_CHECK(ms_request==8);HOST_CHECK(!ms_switch(&device,0x49b497,0,a)&&ms_active&&((S*)rt)->d.ms==8);ms_finish(&device);bind(&rt,back);
    ms_fault=1;HOST_CHECK(!(gp_live_available()&(GL_BIT(GL_MSAA)|GL_BIT(GL_CUTOUT))));gp_live_queue(GL_MSAA,2);HOST_CHECK(!gp_live_action&&ms_request==8&&ms_fault);ms_fault=0;
    gb_fault=1;HOST_CHECK((gp_live_available()&GL_BIT(GL_BLOOM))&&!(gp_live_available()&(GL_BIT(GL_BLOOM_STRENGTH)|GL_BIT(GL_BLOOM_VIEW))));
    apply(GL_BLOOM,0);HOST_CHECK(!gb_enabled&&!(gp_live_available()&GL_BIT(GL_BLOOM)));
    PsuGraphicsLive snap={0};gp_live_snapshot(&snap);HOST_CHECK(snap.value[GL_MSAA]==8&&snap.pack_count==8167&&snap.faults==GL_BIT(GL_BLOOM)&&!(snap.available&(GL_BLOOM_TUNING|GL_OPTICAL_TUNING))&&snap.value[GL_NATIVE_SCENE]==2&&snap.ms_frames==3&&snap.ms_proven);
    ms_free();bind(&rt,0);bind(&ds,0);rel(back);rel(depth);rel(a);rel(b);rel(shadow);rel(shadowdepth);for(int i=0;i<n;i++)HOST_CHECK(!pool[i].refs);
    printf("%u command/value cases, actual MSAA 4->2->off->8 transitions, native tier/threshold, root/transition/access checks, capture/replay/generation/fault isolation and zero leaked surface refs PASS\n",checked);
    return 0;
}
'''
for optical in (0,1):
    with tempfile.TemporaryDirectory() as tmp:
        p=Path(tmp)/'test.c';p.write_text(head+state+'int main(void){'+setup+body)
        exe=Path(tmp)/'test'
        subprocess.run(['clang','-std=c11','-O1','-g','-fsanitize=address,undefined',f'-DPSU_BLOOM_TEST_LEGACY={1-optical}','-I',str(root),'-I',str(root/'graphics'),str(p),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
