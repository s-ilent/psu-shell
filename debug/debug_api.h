#ifndef PSU_DEBUG_API_H
#define PSU_DEBUG_API_H
#include "highfps_debug.h"
#include "../core/graphics_live.h"
/* Fixed-width x86 C/C++ bridge. Snapshots borrowed during frame callback. */
enum
{
    PSU_DEBUG_HISTORY = 96,
    PSU_DEBUG_PAGES = 5,
    PSU_DEBUG_SIZES = 4
};
enum
{
    PSU_DEBUG_ENGINE_PAGE = 0,
    PSU_DEBUG_WORLD_PAGE = 1,
    PSU_DEBUG_GRAPHICS_PAGE = 2,
    PSU_DEBUG_PACING_PAGE = 3,
    PSU_DEBUG_TEST_PAGE = 4,
    PSU_DEBUG_TUNING_PAGE = 2,
    PSU_DEBUG_MODE_WORKSPACE = 1,
    PSU_DEBUG_MODE_HUD = 2,
    PSU_TEST_RATE = 1,
    PSU_TEST_CAMERA = 2,
    PSU_TEST_LOD = 4,
    PSU_TEST_AF = 8,
    PSU_TEST_B_ACTION = 16,
    PSU_TEST_GRAPHICS = 32,
    PSU_TEST_UI_SCALE = 64,
    PSU_TEST_FOV = 128,
    PSU_TEST_GALLERY = 256
};
static inline int psu_debug_interactive_page(unsigned page)
{
    return page < PSU_DEBUG_PAGES;
}
enum { PSU_GALLERY_TYPES=1, PSU_GALLERY_LONG=2, PSU_GALLERY_EDGE=3, PSU_GALLERY_MESSAGE=4, PSU_GALLERY_REWARD=5, PSU_GALLERY_CLOSE=6 };
/* A frame produces a bounded request, never edits the installed patch plan. */
typedef struct PsuDebugCommand
{
    unsigned int mask, rate, camera, lod, af, b_action, graphics_action, graphics_value, ui_scale, fov_percent;
    unsigned int gallery_action;
} PsuDebugCommand;
typedef struct PsuDebugSnapshot
{
    unsigned int features, patches, signatures, generation;
    unsigned int width, height, ready, scene_open;
    unsigned long long scenes, presents, present_failures, resets, reset_failures;
    unsigned long long present_sample_successes, present_sample_elapsed, present_sample_frequency;
    unsigned long long pacing_calls, native_interval, selected_interval, frequency;
    unsigned int turbo_requested;
    unsigned long long input_reads, input_failures;
    unsigned int page, size_index, history_count, history_next;
    float present_ms[PSU_DEBUG_HISTORY];
    unsigned int ui_scale_percent;
    unsigned int live_available, live_rate, live_camera, live_lod, live_af, live_pending;
    unsigned int replay_failed, replay_good, replay_late, replay_guard;
    unsigned int af_limit, af_fault, af_draws, af_samplers;
    unsigned int native_pose_options;
    PsuHighFPSDebug highfps;
    PsuGraphicsLive graphics;
    unsigned int fov_percent, fov_changes, fov_marked, fov_rejected;
    unsigned int gallery_status, gallery_fixture, gallery_pending;
    unsigned int executable;
    unsigned int debug_mode;
} PsuDebugSnapshot;
/* The Zig build combines MSVC-target C and GNU-target C++. Validate the
   complete layout of the sole shared struct on both sides at compile time. */
#if defined(_WIN32) && (defined(_M_IX86) || defined(__i386__))
#if defined(__cplusplus)
#define PSU_ABI_ASSERT(x) static_assert(x, #x)
#else
#define PSU_ABI_ASSERT(x) _Static_assert(x, #x)
#endif
#include <stddef.h>
PSU_ABI_ASSERT(sizeof(void*) == 4);
PSU_ABI_ASSERT(sizeof(PsuDebugSnapshot) == 1208);
PSU_ABI_ASSERT(offsetof(PsuDebugSnapshot, executable) == 1196);
PSU_ABI_ASSERT(offsetof(PsuDebugSnapshot, debug_mode) == 1200);
PSU_ABI_ASSERT(offsetof(PsuDebugSnapshot, scenes) == 32);
PSU_ABI_ASSERT(offsetof(PsuDebugSnapshot, present_sample_successes) == 72);
PSU_ABI_ASSERT(offsetof(PsuDebugSnapshot, pacing_calls) == 96);
PSU_ABI_ASSERT(offsetof(PsuDebugSnapshot, turbo_requested) == 128);
PSU_ABI_ASSERT(offsetof(PsuDebugSnapshot, input_reads) == 136);
PSU_ABI_ASSERT(offsetof(PsuDebugSnapshot, input_failures) == 144);
PSU_ABI_ASSERT(offsetof(PsuDebugSnapshot, page) == 152);
PSU_ABI_ASSERT(offsetof(PsuDebugSnapshot, present_ms) == 168);
PSU_ABI_ASSERT(offsetof(PsuDebugSnapshot, ui_scale_percent) == 552);
PSU_ABI_ASSERT(offsetof(PsuDebugSnapshot, live_available) == 556);
PSU_ABI_ASSERT(offsetof(PsuDebugSnapshot, native_pose_options) == 612);
PSU_ABI_ASSERT(offsetof(PsuDebugSnapshot, highfps) == 616);
PSU_ABI_ASSERT(sizeof(PsuHighFPSDebug) == 248);
PSU_ABI_ASSERT(offsetof(PsuDebugSnapshot, graphics) == 864);
PSU_ABI_ASSERT(sizeof(PsuGraphicsLive) == 304);
PSU_ABI_ASSERT(offsetof(PsuDebugCommand, graphics_action) == 24);
PSU_ABI_ASSERT(offsetof(PsuDebugCommand, ui_scale) == 32);
PSU_ABI_ASSERT(offsetof(PsuDebugSnapshot, fov_percent) == 1168);
PSU_ABI_ASSERT(offsetof(PsuDebugSnapshot, fov_rejected) == 1180);
PSU_ABI_ASSERT(offsetof(PsuDebugCommand, fov_percent) == 36);
PSU_ABI_ASSERT(offsetof(PsuDebugSnapshot, gallery_status) == 1184);
PSU_ABI_ASSERT(offsetof(PsuDebugCommand, gallery_action) == 40);
PSU_ABI_ASSERT(sizeof(PsuDebugCommand) == 44);
#undef PSU_ABI_ASSERT
#endif
#ifdef __cplusplus
extern "C"
{
#endif
    /* Frontend attempt status; submitted means backend called, not verified pixels. */
    enum PsuDebugFrameResult
    {
        PSU_DEBUG_NOT_READY = 1,
        PSU_DEBUG_TARGET_QUERY_FAILED,
        PSU_DEBUG_BACKBUFFER_QUERY_FAILED,
        PSU_DEBUG_TARGET_NOT_BACKBUFFER,
        PSU_DEBUG_DESC_FAILED,
        PSU_DEBUG_INIT_FAILED,
        PSU_DEBUG_RECREATE_FAILED,
        PSU_DEBUG_EMPTY_DRAW_DATA,
        PSU_DEBUG_SUBMITTED,
        PSU_DEBUG_TEXTURE_PENDING,
        PSU_DEBUG_PREVIEW_RESTORE_FAILED
    };
    int psu_debug_frame(void* device, const PsuDebugSnapshot* snapshot, void* window, int sample_input,
                        PsuDebugCommand* command);
    /* Game-thread service for socket requests. Fills command with at most one
       queued mutation; returns non-zero when a mutation was produced. */
    int psu_debug_service(PsuDebugSnapshot* snapshot, PsuDebugCommand* command, unsigned executable);
    /* Mouse only: current pointer intent and last submitted enabled-item geometry. */
    int psu_debug_capture_requested(void* window);
    long psu_debug_take_wheel(void);
    void psu_debug_input_reset(void);
    void psu_debug_invalidate(void);
    void psu_debug_shutdown(void);
    unsigned psu_debug_preview_request(void);
#ifdef __cplusplus
}
#endif
#endif
