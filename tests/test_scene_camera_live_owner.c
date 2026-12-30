#define _GNU_SOURCE
#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <stdint.h>
#include <stdio.h>
#include <sys/mman.h>
typedef uint32_t u32;typedef void *HANDLE;
#define HOST_TEST 1
static u32 slot,script,scene_fov_percent=100,render_generation=1,thread=1,b_owner=1;
static int scene_camera_live_installed=1,render_ready=1,render_dispatching,b_registered=1,b_active,b_restoring,b_armed=1,b_failed=1;
static unsigned b_warm=3,g_capture_active,g_capture_requested;
static void *render_device=(void*)1;
static HANDLE game_window=(void*)1;static int focused=1;
#define PSU_GAME_HWND ((uintptr_t)&game_window)
static int input_has_focus(HANDLE w){return focused&&w==game_window;}
static struct {int active;} b_cam_scope;
static struct {u32 frame;} b_ordinary;
static struct {u32 count;} b_prev={1},b_curr={1};
static struct {u32 valid;} b_font={1};
static struct {u32 state;} b_lod={1};
static u32 mock_thread(void){return thread;}
static u32 (*b_thread_id)(void)=mock_thread;
static int b_resolve(void){return b_thread_id!=0;}
static u32 deny;
static int b_pose_access(u32 a,u32 n,int write){(void)write;return a>=0x10000000u&&a+n>=a&&a+n<=0x10001000u&&a!=deny;}
#define PSU_SCENE_SLOT_ZERO ((uintptr_t)&slot)
#define PSU_SCENE_SCRIPT_CAMERA ((uintptr_t)&script)
#define PSU_SCENE_JOINT_VTABLE 1
#define PSU_RADAR_CAMERA_WRAPPER_VTABLE 2
#define PSU_RADAR_CAMERA_CORE_VTABLE 3
#include "../modules/scene_camera_live.inc"
int main(void){
    u32 *wrapper=mmap((void*)0x10000000u,4096,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);
    HOST_CHECK(wrapper==(void*)0x10000000u);u32 *core=wrapper+64;
    slot=0x10000000u;wrapper[0]=1;wrapper[1]=slot+256;core[0]=3;core[0x130/4]=1;
    for(u32 v=0;v<=200;v++){
        scene_live_cancel();scene_live_queue(v);
        HOST_CHECK(scene_live_pending.percent==((v>=75&&v<=150&&v!=100)?v:0));
    }
    scene_live_queue(120);HOST_CHECK(scene_fov_percent==100&&core[0x130/4]==1&&scene_live_pending.percent==120);
    thread=2;scene_live_consume();HOST_CHECK(scene_live_pending.percent==120&&scene_fov_percent==100);thread=1;
    b_active=1;scene_live_consume();HOST_CHECK(scene_live_pending.percent==120);b_active=0;
    b_restoring=1;scene_live_consume();HOST_CHECK(scene_live_pending.percent==120);b_restoring=0;
    b_cam_scope.active=1;scene_live_consume();HOST_CHECK(scene_live_pending.percent==120);b_cam_scope.active=0;
    b_ordinary.frame=1;scene_live_consume();HOST_CHECK(scene_live_pending.percent==120);b_ordinary.frame=0;
    render_dispatching=1;scene_live_consume();HOST_CHECK(scene_live_pending.percent==120);render_dispatching=0;
    scene_live_consume();HOST_CHECK(scene_fov_percent==120&&core[0x130/4]==3&&scene_live_changes==1&&scene_live_marked==1&&!scene_live_pending.percent);
    HOST_CHECK(!b_armed&&!b_warm&&!b_prev.count&&!b_curr.count&&!b_font.valid&&!b_lod.state&&b_failed);
    scene_live_consume();HOST_CHECK(scene_live_changes==1);
    focused=0;scene_live_queue(75);HOST_CHECK(!scene_live_pending.percent);focused=1;
    scene_live_queue(75);focused=0;scene_live_consume();HOST_CHECK(!scene_live_pending.percent&&scene_fov_percent==120);focused=1;
    scene_live_queue(75);b_owner=2;scene_live_consume();HOST_CHECK(!scene_live_pending.percent&&scene_fov_percent==120);b_owner=1;
    scene_live_queue(75);++render_generation;scene_live_consume();HOST_CHECK(!scene_live_pending.percent&&scene_fov_percent==120);
    scene_live_queue(75);g_capture_requested=1;scene_live_consume();HOST_CHECK(!scene_live_pending.percent&&scene_fov_percent==120);g_capture_requested=0;
    scene_live_queue(75);render_ready=0;scene_live_consume();HOST_CHECK(!scene_live_pending.percent&&scene_fov_percent==120);render_ready=1;
    scene_live_queue(75);deny=wrapper[1];core[0x130/4]=1;scene_live_consume();HOST_CHECK(!scene_live_pending.percent&&scene_fov_percent==120&&core[0x130/4]==1&&scene_live_rejected==1);deny=0;
    scene_live_queue(75);scene_live_queue(120);HOST_CHECK(!scene_live_pending.percent);
    scene_live_queue(75);scene_live_queue(100);scene_live_consume();HOST_CHECK(scene_fov_percent==100&&scene_live_changes==2&&core[0x130/4]==3);
    thread=2;scene_live_queue(120);HOST_CHECK(!scene_live_pending.percent);thread=1;
    b_registered=0;b_owner=0;scene_live_queue(150);scene_live_consume();HOST_CHECK(scene_fov_percent==150&&scene_live_changes==3);
    scene_camera_live_installed=0;scene_live_queue(100);HOST_CHECK(!scene_live_pending.percent);scene_camera_live_installed=1;
    scene_live_queue(100);scene_live_cancel();scene_live_consume();HOST_CHECK(scene_fov_percent==150);
    slot=0;scene_live_queue(100);scene_live_consume();HOST_CHECK(scene_fov_percent==100&&scene_live_marked==0&&scene_live_changes==4);
    HOST_CHECK(!munmap(wrapper,4096));puts("PASS: live request bounds, same-thread/focus/lifecycle/capture/lease gates, atomic rejection, replay history invalidation, neutral reset and UI/B independence");return 0;
}
