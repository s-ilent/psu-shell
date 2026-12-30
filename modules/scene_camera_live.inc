#include "../core/scene_camera_live.h"
/* Only the native manager refresh may consume the render-thread request.
   No matrix writes, cached object pointers, or code writes during a session. */
static struct {u32 percent,generation,thread;} scene_live_pending;
static u32 scene_live_changes,scene_live_marked,scene_live_rejected;
static int scene_live_available(void){return scene_camera_live_installed&&render_ready&&render_device!=0;}
static int scene_live_focused(void){return input_has_focus(*(HANDLE volatile*)PSU_GAME_HWND);}
static void scene_live_cancel(void){scene_live_pending.percent=0;}
static void scene_live_queue(u32 percent){
    u32 thread;
    if(!scene_live_available()||percent<75||percent>150||b_active||g_capture_active||g_capture_requested||!scene_live_focused()||!b_resolve())return;
    thread=b_thread_id();
    if(!thread||(b_registered&&b_owner&&thread!=b_owner))return;
    if(percent==scene_fov_percent){scene_live_cancel();return;}
    scene_live_pending.generation=render_generation;scene_live_pending.thread=thread;scene_live_pending.percent=percent;
}
static u32 *scene_live_access(u32 address,u32 bytes,int write){
    return b_pose_access(address,bytes,write)?(u32*)address:0;
}
static void scene_live_consume(void){
    u32 next=scene_live_pending.percent;int marked;
    if(!next||!b_thread_id||b_thread_id()!=scene_live_pending.thread)return;
    if(!scene_live_available()||scene_live_pending.generation!=render_generation||g_capture_active||g_capture_requested||next<75||next>150||
       (b_registered&&b_owner&&scene_live_pending.thread!=b_owner)||!scene_live_focused()){scene_live_cancel();return;}
    if(b_active||b_restoring||b_cam_scope.active||b_ordinary.frame||render_dispatching)return;
    scene_live_cancel();
    if(next==scene_fov_percent)return;
    marked=scene_live_mark(*(volatile u32*)PSU_SCENE_SLOT_ZERO,*(volatile u32*)PSU_SCENE_SCRIPT_CAMERA,
        PSU_SCENE_JOINT_VTABLE,PSU_RADAR_CAMERA_WRAPPER_VTABLE,PSU_RADAR_CAMERA_CORE_VTABLE,scene_live_access);
    if(marked<0){++scene_live_rejected;return;}
    scene_fov_percent=next;scene_live_marked=(u32)marked;++scene_live_changes;
    /* Disarm this frame's replay; ordinary native camera publication still
       runs. The next ordinary frame starts a fresh projection history. */
    b_armed=0;b_warm=0;b_prev.count=b_curr.count=0;b_font.valid=b_lod.state=0;
}
#ifndef HOST_TEST
static void __cdecl scene_live_before_refresh(void){
    u32 error=GetLastError();scene_live_consume();SetLastError(error);
}
/* Original CALL enters native refresh with no arguments. Preserve all
   incoming registers/flags; the no-request path does not invoke C code. */
static __declspec(naked) void hook_scene_refresh(void){__asm {
    pushfd
    cmp dword ptr [scene_live_pending],0
    je scene_refresh_native
    pushad
    call scene_live_before_refresh
    popad
scene_refresh_native:
    popfd
    push PSU_SCENE_REFRESH_TARGET
    ret
}}
#endif
