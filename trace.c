/* Unity translation unit: x86 hooks require their original ABI and static scope. */
#define OWNER_SCOPE 1
#define ICON_QUEUE_SCOPE 1
#include "profiles/selected.h"
#include "modules/win32_abi.inc"
#ifndef HOST_TEST
#include "core/patch_plan.h"
#else
static u32 plan_failure_address(void);
#endif
#include "modules/platform.inc"
#include "modules/profile_config.inc"
#include "core/log.inc"
#include "core/log_session.inc"
#include "core/ui_scale.h"
#include "modules/screen_trace.inc"
#include "modules/projects.inc"
#include "modules/geometry_policy.inc"
#include "modules/owner_scope.inc"
#include "modules/menu_and_world.inc"
#include "modules/icon_queue.inc"
#include "modules/font_queue.inc"
#include "modules/font_policy.inc"
#include "modules/radar.inc"
#include "modules/world_marker.inc"
#include "modules/render_hooks.inc"
#include "modules/engine_hooks.inc"
#include "modules/dialogue_tail.inc"
#ifdef HOST_TEST
#include "core/input_focus.inc"
#else
#include "core/input_lifecycle.h"
#endif
#include "core/config.inc"
#include "modules/scene_camera.inc"
#include "modules/audio.inc"
#include "audio/spatial/elevation_adapter.c"
#include "modules/audio_diagnostics.inc"
#include "core/timing.inc"
#include "modules/turbo.inc"
/* Native register ABI: ECX value, EDX number object, three stack args,
   callee RET 12. The number renderer subtracts half the measured unscaled
   width from the projected point before drawing animated glyph extents. */
#ifndef HOST_TEST
static float combat_number_active_factor = 1.0f;
/* Only the three verified animation helpers establish this synchronous scope.
   Copy the physical origin rather than retaining the caller's stack pointer. */
typedef struct
{
    void* obj;
    u32 value;
    float x, y;
    int valid;
} NumberRiseScope;
static NumberRiseScope number_rise_scope;
static NumberRiseScope number_rise_begin(const float* pos, void* obj, u32 value)
{
    NumberRiseScope previous = number_rise_scope;
    number_rise_scope.valid = 0;
    if (pos && obj)
    {
        number_rise_scope.obj = obj;
        number_rise_scope.value = value;
        number_rise_scope.x = pos[0];
        number_rise_scope.y = pos[1];
        number_rise_scope.valid = 1;
    }
    return previous;
}
/* ECX original projected XY, EDX object; RET 16 / RET 8 / RET 16. */
static void __fastcall hook_number_rise_a(const float* pos, void* obj, u32 value, float time, float begin, float end)
{
    NumberRiseScope previous = number_rise_begin(pos, obj, value);
    ((void(__fastcall*)(const float*, void*, u32, float, float, float))PSU_NUMBER_RISE_A)(pos, obj, value, time, begin,
                                                                                          end);
    number_rise_scope = previous;
}
static void __fastcall hook_number_rise_b(const float* pos, void* obj, u32 value, float time)
{
    NumberRiseScope previous = number_rise_begin(pos, obj, value);
    ((void(__fastcall*)(const float*, void*, u32, float))PSU_NUMBER_RISE_B)(pos, obj, value, time);
    number_rise_scope = previous;
}
static void __fastcall hook_number_rise_c(const float* pos, void* obj, u32 value, float time, float begin, float end)
{
    NumberRiseScope previous = number_rise_begin(pos, obj, value);
    ((void(__fastcall*)(const float*, void*, u32, float, float, float))PSU_NUMBER_RISE_C)(pos, obj, value, time, begin,
                                                                                          end);
    number_rise_scope = previous;
}
static const float* number_rise_position(u32 value, void* obj, const float* pos, u32 w, u32 h, float factor, float* out)
{
    const NumberRiseScope* s = &number_rise_scope;
    float y;
    if (factor == 1.0f || !s->valid || s->obj != obj || s->value != value || !pos || pos[0] != s->x)
        return pos;
    if (!(s->x >= -(float)w && s->x <= 2.0f * w && s->y >= -(float)h && s->y <= 2.0f * h && pos[1] >= -(float)h &&
          pos[1] <= 2.0f * h))
        return pos;
    y = s->y + (pos[1] - s->y) * factor;
    if (!(y >= -(float)h && y <= 2.0f * h))
        return pos;
    out[0] = pos[0];
    out[1] = y;
    return out;
}
static void __fastcall hook_combat_number(u32 value, void* obj, const float* pos, float alpha, float scale)
{
    u32 w = *(volatile u32*)PSU_SCREEN_WIDTH, h = *(volatile u32*)PSU_SCREEN_HEIGHT;
    float previous = combat_number_active_factor, adjusted[2];
    combat_number_active_factor = combat_number_factor(w, h, scale);
    scale = combat_number_scale(w, h, scale);
    pos = number_rise_position(value, obj, pos, w, h, combat_number_active_factor, adjusted);
    ((void(__fastcall*)(u32, void*, const float*, float, float))PSU_NUMBER_RENDER)(value, obj, pos, alpha, scale);
    combat_number_active_factor = previous;
}
/* Only the first vector multiply inside 5960C0 (native factor .5).
   Do not multiply by the animated size a second time. Keep native cdecl
   stack cleanup and its EAX return (the destination vector). */
static float* __cdecl hook_combat_number_half(float* out, const float* in, float half)
{
    if (half == .5f)
        half *= combat_number_active_factor;
    return ((float*(__cdecl*)(float*, const float*, float))PSU_NUMBER_VEC_SCALE)(out, in, half);
}
#endif
#include "core/render_lifecycle.inc"
#define PSU_PRESENT_PRECISION 1
#include "modules/render_lifecycle.inc"
#include "modules/mesh_filter.inc"
#include "modules/scene_precision.inc"
#ifdef HOST_TEST
#include "core/input_lifecycle.inc"
#include "modules/input_lifecycle.inc"
#endif
#include "modules/input_diagnostics.inc"
#include "modules/highfps.inc"
#include "graphics/modules/graphics_port.inc"
#include "modules/scene_camera_live.inc"
#ifdef HOST_TEST
#include "core/patch_journal.inc"
#include "core/patch_plan.inc"
#endif
#include "features/ui_install.inc"
#include "features/turbo_install.inc"
#include "features/render_install.inc"
#include "graphics/features/graphics_install.inc"
#include "features/input_install.inc"
#include "features/resolution_install.inc"
#include "features/highfps_install.inc"
#include "features/audio_install.inc"
#include "features/spatial_install.inc"
#include "features/audio_diagnostics_install.inc"
#include "core/feature_install.inc"
#include "modules/debug_overlay.inc"
#include "core/system_dinput.inc"
#include "modules/proxy.inc"
