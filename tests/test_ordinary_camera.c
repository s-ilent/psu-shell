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
#include <string.h>
#include <sys/mman.h>
typedef uint32_t u32;
#include "camera_predict.h"
#include "camera_scope.h"
static uintptr_t lo;
#define A(o) ((u32)(lo + (o)))
#define B_U32(a) (*(volatile u32*)(uintptr_t)(a))
#define B_U8(a) (*(volatile unsigned char*)(uintptr_t)(a))
#define PSU_B_ROOT A(0)
#define PSU_B_CAMERA_INDEX A(4)
#define PSU_B_CAMERA_TABLE A(0x10)
#define PSU_B_CAM_LIGHT_DEVICE A(0x40)
#define PSU_B_CAM_DIRTY_PTR A(0x44)
#define PSU_B_CAM_PROJ_MODE A(0x48)
#define PSU_B_VIEW_GLOBAL A(0x100)
#define PSU_B_CAM_PROJ_GLOBAL A(0x140)
#define PSU_B_CAM_LIGHT_REFRESH 1
static BCameraScope b_cam_scope;
static u32 b_camera_attempted, b_ord_camera_ok, b_ord_camera_interrupted, b_ord_camera_reject;
static int b_active, b_config_camera = 1, b_restoring, b_failed, render_ready = 1;
static u32 b_camera, b_root = 7, b_generation = 1, render_generation = 1, b_tick = 2;
static void* render_device = (void*)0x1234;
static struct
{
    u32 camera, root, tick, frame, count;
    float view[16], projection[16];
} b_prev, b_curr;
static double phase = .5;
static int b_pose_access(u32 a, u32 n, int write)
{
    (void)write;
    return a >= lo && a - lo <= 65536u && n <= 65536u - (a - lo);
}
static int b_pose_readable(u32 a, u32 n)
{
    return b_pose_access(a, n, 0);
}
static int b_device_ok(void)
{
    return render_ready;
}
static double b_visual_phase(void)
{
    return phase;
}
static void b_fail(const char* why)
{
    (void)why;
    b_failed = 1;
}
static u32 refreshes;
static float light_x;
static void native_light(void)
{
    HOST_CHECK(b_restoring);
    ++refreshes;
    light_x = ((float*)(uintptr_t)PSU_B_VIEW_GLOBAL)[12];
}
#define B_NATIVE(a) native_light()
#include "ordinary_camera.inc"
static void camera(float* v, float* i, float* d, float x)
{
    for (u32 k = 0; k < 16; k++)
        v[k] = 0;
    v[0] = v[5] = v[10] = v[15] = 1;
    v[12] = -x;
    double p[3] = {x, 0, 0};
    bca_derived(v, p, i, d);
}
static float* at(u32 a)
{
    return (float*)(uintptr_t)a;
}
static void reset(void)
{
    memset((void*)lo, 0, 65536);
    memset(&b_cam_scope, 0, sizeof b_cam_scope);
    b_camera_attempted = b_failed = b_active = refreshes = 0;
    render_ready = 1;
    render_generation = b_generation = 1;
    phase = .5;
    b_camera = A(0x400);
    B_U32(PSU_B_ROOT) = b_root;
    B_U32(PSU_B_CAMERA_TABLE) = A(0x300);
    B_U32(A(0x304)) = b_camera;
    B_U32(PSU_B_CAM_LIGHT_DEVICE) = (u32)(uintptr_t)render_device;
    B_U32(PSU_B_CAM_DIRTY_PTR) = A(0x800);
    camera(at(b_camera + 0x10), at(b_camera + 0x50), at(b_camera + 0xd0), 1);
    float inv[16], dir[6];
    camera(b_prev.view, inv, dir, 0);
    memcpy(b_curr.view, at(b_camera + 0x10), 64);
    memcpy(at(PSU_B_VIEW_GLOBAL), b_curr.view, 64);
    b_prev.projection[0] = b_prev.projection[5] = b_prev.projection[10] = b_prev.projection[15] = 1;
    memcpy(b_curr.projection, b_prev.projection, 64);
    memcpy(at(b_camera + 0x90), b_curr.projection, 64);
    memcpy(at(PSU_B_CAM_PROJ_GLOBAL), b_curr.projection, 64);
    b_prev.camera = b_curr.camera = b_camera;
    b_prev.root = b_curr.root = b_root;
    b_prev.tick = 1;
    b_curr.tick = b_tick;
    b_prev.frame = 1;
    b_curr.frame = 2;
    b_prev.count = b_curr.count = 1;
}
int main(void)
{
    void* p = mmap(0, 65536, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_32BIT, -1, 0);
    HOST_CHECK(p != MAP_FAILED);
    lo = (uintptr_t)p;
    reset();
    b_ordinary_camera_group(2);
    HOST_CHECK(!b_cam_scope.active && !refreshes);
    b_ordinary_camera_group(4);
    HOST_CHECK(b_cam_scope.active && refreshes == 1 && light_x == -1.5f && at(b_camera + 0x10)[12] == -1.5f &&
           B_U8(A(0x842)) == 1);
    b_ordinary_camera_group(11);
    HOST_CHECK(b_cam_scope.active && refreshes == 1);
    b_ordinary_camera_end(0);
    HOST_CHECK(!b_cam_scope.active && refreshes == 2 && light_x == -1 && at(b_camera + 0x10)[12] == -1 && !b_failed &&
           b_ord_camera_ok == 1);
    reset();
    b_ordinary_camera_group(4);
    b_ordinary_camera_end(1);
    HOST_CHECK(!b_cam_scope.active && refreshes == 2 && b_ord_camera_interrupted == 1 && !b_failed);
    at(PSU_B_VIEW_GLOBAL)[12] = 42;
    b_ordinary_camera_group(4);
    HOST_CHECK(!b_cam_scope.active && refreshes == 2 && at(PSU_B_VIEW_GLOBAL)[12] == 42);
    reset();
    b_ordinary_camera_group(4);
    B_U32(PSU_B_CAMERA_INDEX) = 1;
    b_ordinary_camera_end(1);
    HOST_CHECK(!b_failed && at(b_camera + 0x10)[12] == -1 && light_x == -1);
    reset();
    b_ordinary_camera_group(4);
    at(PSU_B_CAM_PROJ_GLOBAL)[0] = 2;
    b_ordinary_camera_group(11);
    HOST_CHECK(!b_cam_scope.active && !b_failed && at(PSU_B_CAM_PROJ_GLOBAL)[0] == 2 && light_x == -1);
    reset();
    b_ordinary_camera_group(4);
    at(PSU_B_VIEW_GLOBAL)[12] = 42;
    b_ordinary_camera_group(11);
    HOST_CHECK(b_failed && !b_cam_scope.active && at(PSU_B_VIEW_GLOBAL)[12] == 42 && at(b_camera + 0x10)[12] == -1 &&
           refreshes == 1);
    reset();
    b_ordinary_camera_group(4);
    render_generation = 2;
    b_ordinary_camera_end(0);
    HOST_CHECK(b_failed && !b_cam_scope.active && at(b_camera + 0x10)[12] == -1 && at(PSU_B_VIEW_GLOBAL)[12] == -1 &&
           refreshes == 1);
    reset();
    phase = 0;
    b_ordinary_camera_group(4);
    HOST_CHECK(!refreshes && !b_cam_scope.active && !b_camera_attempted);
    phase = .5;
    b_ordinary_camera_group(4);
    HOST_CHECK(b_cam_scope.active);
    b_ordinary_camera_end(0);
    reset();
    b_active = 1;
    b_ordinary_camera_group(4);
    HOST_CHECK(!refreshes && !b_cam_scope.active);
    reset();
    B_U32(PSU_B_CAM_PROJ_MODE) = 1;
    b_ordinary_camera_group(4);
    HOST_CHECK(!refreshes && !b_cam_scope.active);
    reset();
    B_U32(PSU_B_CAM_DIRTY_PTR) = 0xffffffc0;
    b_ordinary_camera_group(4);
    HOST_CHECK(!refreshes && !b_cam_scope.active);
    reset();
    B_U32(PSU_B_CAM_LIGHT_DEVICE) = 0;
    b_ordinary_camera_group(4);
    HOST_CHECK(!refreshes && !b_cam_scope.active);
    munmap(p, 65536);
    puts("ordinary camera lifecycle, nested owner, projection change, reset and fallback PASS");
}
