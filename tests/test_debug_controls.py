"""Exercise the real B command owner and the E05 bridge with mouse gating."""
from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import subprocess,tempfile
from source_slice import declaration_start, declaration_range
root=_REPO_ROOT
owner=(root/'tests/test_highfps_live_owner.c').read_text()
owner=owner[:declaration_start(owner, 'int main(void)')]
mesh=(root/'modules/mesh_filter.inc').read_text()
toggle=declaration_range(mesh,'static void mf_toggle','static u32 mf_cap')
d=(root/'modules/debug_overlay.inc').read_text()
bridge=d[d.index('static PsuDebugCommand debug_af_pending;'):d.index('#include "native_ui_gallery.inc"')]
head=r'''
#include "core/debug_controls.h"
#define FEATURE_MESH_FILTER 14
#define FEATURE_LIVE_UI_TEST 29
#include "core/ui_scale.h"
static u32 mock_width=3840,mock_height=2160,render_generation=1;
static int render_ready=1,render_scene_open;
#define PSU_SCREEN_WIDTH ((uintptr_t)&mock_width)
#define PSU_SCREEN_HEIGHT ((uintptr_t)&mock_height)
static int eligible(u32 w,u32 h){return w>1280&&h>720&&w<=16384&&h<=16384&&w*9==h*16;}
static u32 enabled_features,mf_limit,mf_fault,mf_draws,mf_samplers,g_af_draws,g_af_samplers;
static int mf_live_enabled=1;
static int feature_enabled(u32 id){return (enabled_features&(1u<<id))!=0;}
static void mf_log(const char*s){(void)s;}
static u32 g_capture_active,g_capture_requested;
static u32 scene_fov_percent=100,scene_live_changes,scene_live_marked,scene_live_rejected;
static struct {u32 percent;} scene_live_pending;
static int mock_fov_available;
static int scene_live_available(void){return mock_fov_available;}
static void scene_live_queue(u32 percent){scene_live_pending.percent=percent;}
static int gp_live_prepared(u32 id){return feature_enabled(id);}
static u32 gp_live_available(void){return 0;}
static void gp_live_queue(u32 a,u32 v){(void)a;(void)v;}
static void gp_live_snapshot(PsuGraphicsLive*s){(void)s;}
'''
body=r'''
int main(void){
    unsigned cases=0;
    for(unsigned avail=0;avail<32;avail++)for(unsigned mask=0;mask<64;mask++){
        PsuDebugCommand c={mask,120,1,0,1,B_CTL_MODEL};unsigned b=mask&~PSU_TEST_AF;
        HOST_CHECK(debug_command_valid(&c,avail)==(mask!=0&&!(mask&~avail)&&!(b&(b-1))));cases++;
    }
    for(unsigned rate=0;rate<=300;rate++){
        PsuDebugCommand c={PSU_TEST_RATE,rate,0,0,0,0};HOST_CHECK(debug_command_valid(&c,31)==(rate==60||rate==90||rate==120||rate==144||rate==165||rate==180||rate==240));cases++;
    }
    for(unsigned field=2;field<=8;field*=2)for(unsigned value=0;value<4;value++){
        PsuDebugCommand c={field,120,value,value,value,0};HOST_CHECK(debug_command_valid(&c,31)==(value<=1));cases++;
    }
    for(unsigned row=0;row<32;row++){
        PsuDebugCommand c={PSU_TEST_B_ACTION,0,0,0,0,row};HOST_CHECK(debug_command_valid(&c,31)==(row>=B_CTL_MODEL&&row<B_CTL_COUNT));cases++;
    }
    PsuDebugCommand c={PSU_TEST_RATE|PSU_TEST_AF,60,0,0,0,0};PsuDebugSnapshot s={0};
    b_registered=0;debug_live_queue(&c);HOST_CHECK(!b_control_pending&&!debug_af_pending.mask);
    b_registered=1;enabled_features=1u<<FEATURE_MESH_FILTER;
    g_capture_active=1;debug_live_queue(&c);HOST_CHECK(!b_control_pending&&!debug_af_pending.mask);g_capture_active=0;
    b_active=1;debug_live_queue(&c);HOST_CHECK(!b_control_pending&&!debug_af_pending.mask);b_active=0;
    debug_live_queue(&c);HOST_CHECK(b_config_rate==120&&mf_live_enabled&&b_control_pending==B_CTL_RATE+1&&debug_af_pending.mask==8);
    debug_live_snapshot(&s);HOST_CHECK(s.live_available==8&&s.live_pending==24&&s.live_rate==120&&!s.live_af);
    b_active=1;debug_live_begin();HOST_CHECK(mf_live_enabled&&debug_af_pending.mask);
    b_active=0;debug_live_begin();HOST_CHECK(!mf_live_enabled&&!debug_af_pending.mask);
    b_armed=1;b_warm=3;b_prev.count=b_curr.count=b_font.valid=b_lod.state=1;
    b_control_at_frame();HOST_CHECK(b_config_rate==60&&!b_armed&&!b_warm&&!b_prev.count&&!b_curr.count&&!b_font.valid&&!b_lod.state&&!b_control_pending);
    c=(PsuDebugCommand){1,165,0,0,0,0};debug_live_queue(&c);b_control_at_frame();HOST_CHECK(b_config_rate==165);
    c=(PsuDebugCommand){2,0,0,0,0,0};debug_live_queue(&c);b_control_at_frame();HOST_CHECK(!b_config_camera);
    c=(PsuDebugCommand){16,0,0,0,0,B_CTL_MATERIAL};debug_live_queue(&c);b_control_at_frame();HOST_CHECK(b_config_material);
    c=(PsuDebugCommand){16,0,0,0,0,B_CTL_NATIVE};debug_live_queue(&c);b_control_at_frame();HOST_CHECK(b_config_native_smooth&&b_config_native);
    c=(PsuDebugCommand){1,120,0,0,0,0};debug_live_queue(&c);b_failed=1;b_control_at_frame();HOST_CHECK(b_failed&&b_config_rate==165&&!b_control_pending);
    debug_live_queue(&c);HOST_CHECK(!b_control_pending);b_failed=0;
    thread=2;debug_live_queue(&c);HOST_CHECK(!b_control_pending);thread=1;
    c=(PsuDebugCommand){8,0,0,0,1,0};mf_fault=1;mf_draws=mf_samplers=5;debug_live_queue(&c);debug_live_begin();HOST_CHECK(mf_live_enabled&&mf_fault&&!mf_draws&&!mf_samplers);
    enabled_features|=1u<<FEATURE_LIVE_UI_TEST;
    for(unsigned v=0;v<=150;v++){
        c=(PsuDebugCommand){0};c.mask=PSU_TEST_UI_SCALE;c.ui_scale=v;
        HOST_CHECK(debug_command_valid(&c,PSU_TEST_UI_SCALE)==(v>=50&&v<=100));
        HOST_CHECK(!debug_command_valid(&c,0));c.mask|=PSU_TEST_AF;HOST_CHECK(!debug_command_valid(&c,127));
    }
    c=(PsuDebugCommand){0};c.mask=PSU_TEST_UI_SCALE;c.ui_scale=50;
    b_armed=1;b_warm=3;b_font.valid=1;b_failed=1;
    debug_live_queue(&c);HOST_CHECK(debug_ui_pending==50&&ui_scale_percent==100);
    debug_live_snapshot(&s);HOST_CHECK(s.live_pending&PSU_TEST_UI_SCALE);
    render_scene_open=1;debug_ui_after_pace();HOST_CHECK(debug_ui_pending==50&&ui_scale_percent==100);render_scene_open=0;
    b_active=1;debug_ui_after_pace();HOST_CHECK(debug_ui_pending==50&&ui_scale_percent==100);b_active=0;
    debug_ui_after_pace();HOST_CHECK(ui_scale_percent==50&&!debug_ui_pending&&!b_armed&&!b_warm&&!b_font.valid&&b_failed);
    c.ui_scale=75;debug_live_queue(&c);++render_generation;debug_ui_after_pace();HOST_CHECK(ui_scale_percent==50&&!debug_ui_pending);
    debug_live_queue(&c);g_capture_requested=1;debug_ui_after_pace();HOST_CHECK(ui_scale_percent==50&&!debug_ui_pending);g_capture_requested=0;
    mock_width=1280;mock_height=720;debug_live_queue(&c);HOST_CHECK(!debug_ui_pending);mock_width=3840;mock_height=2160;
    debug_live_queue(&c);render_ready=0;debug_ui_after_pace();HOST_CHECK(ui_scale_percent==50&&!debug_ui_pending);render_ready=1;
    enabled_features&=~(1u<<FEATURE_LIVE_UI_TEST);debug_live_queue(&c);HOST_CHECK(!debug_ui_pending);enabled_features|=1u<<FEATURE_LIVE_UI_TEST;
    c.ui_scale=100;debug_live_queue(&c);debug_ui_after_pace();HOST_CHECK(ui_scale_percent==100&&!debug_ui_pending);b_failed=0;
    puts("453 live UI scale value/mask checks; pace, replay, device generation, loss, capture, eligibility and fault isolation PASS");
    for(unsigned a=0;a<8;a++) {
        c=(PsuDebugCommand){0};c.mask=PSU_TEST_GALLERY;c.gallery_action=a;
        HOST_CHECK(debug_command_valid(&c,PSU_TEST_GALLERY)==(a>=1&&a<=6));
        HOST_CHECK(!debug_command_valid(&c,0));c.mask|=PSU_TEST_FOV;
        HOST_CHECK(!debug_command_valid(&c,PSU_TEST_GALLERY|PSU_TEST_FOV));
    }
    /* Exhaust all masks containing FOV and all availability combinations,
       including requests that also carry otherwise-valid B/graphics/UI data. */
    unsigned long long fov_cases=0;
    for(unsigned a=0;a<256;a++)for(unsigned m=PSU_TEST_FOV;m<256;m++)for(unsigned v=0;v<=200;v++){
        c=(PsuDebugCommand){0};c.mask=m;c.rate=120;c.b_action=B_CTL_MODEL;c.fov_percent=v;c.ui_scale=100;
        HOST_CHECK(debug_command_valid(&c,a)==(m==PSU_TEST_FOV&&(a&PSU_TEST_FOV)&&v>=75&&v<=150));++fov_cases;
    }
    HOST_CHECK(fov_cases==6586368ull);
    c=(PsuDebugCommand){0};c.mask=PSU_TEST_FOV;c.fov_percent=125;
    debug_live_queue(&c);HOST_CHECK(!scene_live_pending.percent);
    mock_fov_available=1;b_active=1;debug_live_queue(&c);HOST_CHECK(!scene_live_pending.percent);b_active=0;
    g_capture_active=1;debug_live_queue(&c);HOST_CHECK(!scene_live_pending.percent);g_capture_active=0;
    g_capture_requested=1;debug_live_queue(&c);HOST_CHECK(!scene_live_pending.percent);g_capture_requested=0;
    debug_live_queue(&c);HOST_CHECK(scene_live_pending.percent==125&&scene_fov_percent==100);
    debug_live_snapshot(&s);HOST_CHECK((s.live_available&PSU_TEST_FOV)&&(s.live_pending&PSU_TEST_FOV)&&s.fov_percent==100);
    HOST_CHECK(!b_control_pending&&!debug_af_pending.mask&&!debug_ui_pending);
    scene_live_pending.percent=0;scene_fov_percent=125;scene_live_changes=1;scene_live_marked=2;scene_live_rejected=3;
    debug_live_snapshot(&s);HOST_CHECK(!(s.live_pending&PSU_TEST_FOV)&&s.fov_percent==125&&s.fov_changes==1&&s.fov_marked==2&&s.fov_rejected==3);
    c.mask=PSU_TEST_UI_SCALE;c.ui_scale=75;debug_live_queue(&c);HOST_CHECK(debug_ui_pending==75&&!scene_live_pending.percent);
    debug_ui_after_pace();HOST_CHECK(ui_scale_percent==75&&scene_fov_percent==125);
    c.mask=PSU_TEST_FOV;c.fov_percent=100;debug_live_queue(&c);HOST_CHECK(scene_live_pending.percent==100&&ui_scale_percent==75);
    printf("%llu FOV command range, availability and exclusive-mask checks; bridge dispatch, snapshot and UI isolation PASS\n",fov_cases);
    for(unsigned i=0;i<1000;i++){
        PsuDebugMouseGate g={0};HOST_CHECK(!debug_mouse_gate(&g,1,1));HOST_CHECK(!debug_mouse_gate(&g,1,1));
        HOST_CHECK(!debug_mouse_gate(&g,1,0));HOST_CHECK(debug_mouse_gate(&g,1,1));HOST_CHECK(debug_mouse_gate(&g,1,1));
        HOST_CHECK(!debug_mouse_gate(&g,0,1));HOST_CHECK(!debug_mouse_gate(&g,1,1));HOST_CHECK(!debug_mouse_gate(&g,1,0));HOST_CHECK(debug_mouse_gate(&g,1,1));HOST_CHECK(!debug_mouse_gate(&g,1,0));
    }
    printf("%u command validity cases, unified owner/AF boundary, thread/replay/fault isolation, 1000 held-click/focus cycles PASS\n",cases);
}
'''
with tempfile.TemporaryDirectory() as tmp:
    c=Path(tmp)/'test.c';c.write_text(owner+'\n'+head+toggle+bridge+body)
    exe=Path(tmp)/'test';subprocess.run(['clang','-std=c11','-O1','-g','-fsanitize=address,undefined','-I',str(root/'tests'),'-I',str(root),str(c),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
