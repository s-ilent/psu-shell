#pragma once
/* Engine window: live plugin overview plus documented AOTI-offline engine
   state read through SafeMemory. Sources are tracked per field; every read is
   re-validated per call (no cached last-good values). */
#include "../debug_contract.h"
#include "../engine_anchors.h"
#include "provider_util.h"
#include <cstdio>

namespace psu_debug
{
namespace engine_detail
{
inline const EngineAnchors* anchors(const Runtime& r)
{
    return r.memory ? engine_anchors(r.executable) : nullptr;
}
inline bool u8(const Runtime& r, uint32_t addr, uint8_t& out)
{
    return r.memory && r.memory->read(addr, &out, 1) == MemStatus::Ok;
}
inline bool u32(const Runtime& r, uint32_t addr, uint32_t& out)
{
    return r.memory && r.memory->read(addr, &out, 4) == MemStatus::Ok;
}
inline bool i32(const Runtime& r, uint32_t addr, int32_t& out)
{
    return r.memory && r.memory->read(addr, &out, 4) == MemStatus::Ok;
}
inline bool f32(const Runtime& r, uint32_t addr, float& out)
{
    return r.memory && r.memory->read(addr, &out, 4) == MemStatus::Ok;
}
inline bool read_u32(const Runtime& r, uint32_t addr, Value& v)
{
    uint32_t x = 0;
    if (!u32(r, addr, x))
        return false;
    v = Value::of(x);
    return true;
}
inline bool read_i32(const Runtime& r, uint32_t addr, Value& v)
{
    int32_t x = 0;
    if (!i32(r, addr, x))
        return false;
    v = Value::of((int)x);
    return true;
}
inline bool read_f32(const Runtime& r, uint32_t addr, Value& v)
{
    float x = 0;
    if (!f32(r, addr, x))
        return false;
    v = Value::of(x);
    return true;
}
inline bool read_bool_ptr(const Runtime& r, uint32_t addr, Value& v)
{
    uint32_t x = 0;
    if (!u32(r, addr, x))
        return false;
    v = Value::of(x != 0);
    return true;
}
inline uint32_t camera_core(const Runtime& r)
{
    const EngineAnchors* a = anchors(r);
    uint32_t index = 0, entry = 0, camera = 0;
    if (!a || !u32(r, a->camera_index, index) || index >= 10 || !u32(r, a->camera_table + index * 4u, entry) ||
        !entry || !u32(r, entry + 4u, camera))
        return 0;
    return camera;
}
inline bool camera_ready(const Runtime& r)
{
    return anchors(r) && camera_core(r) != 0;
}
inline uint32_t light_cursor(const EngineAnchors* a, unsigned i)
{
    return a->light_records + i * a->light_stride;
}
inline uint32_t audio_owner(const Runtime& r, const EngineAnchors* a, uint32_t anchor)
{
    uint32_t owner = 0;
    if (!u32(r, anchor, owner))
        return 0;
    return owner;
}
struct Names
{
    char id[64][64];
    char label[64][64];
};
inline Names& names()
{
    static Names n;
    return n;
}
inline void name(char* out, size_t size, const char* prefix, unsigned index)
{
    std::snprintf(out, size, "%s%u", prefix, index);
}
// Field ids for repeated structures are generated once; catalogs keep the
// pointers, so the storage must outlive every registration call.
inline const char* kId(const char* prefix, unsigned index)
{
    static char pool[512][64];
    static unsigned used;
    char key[48];
    std::snprintf(key, sizeof(key), "%s%u", prefix, index);
    for (unsigned i = 0; i < used; ++i)
        if (std::strcmp(pool[i], key) == 0)
            return pool[i];
    if (used >= 512)
        return "overflow";
    std::snprintf(pool[used], 64, "%s", key);
    return pool[used++];
}
} // namespace engine_detail

inline void register_engine_fields(DebugCatalog& c)
{
    using namespace engine_detail;
    c.add_window("engine", "PSU Debug - Engine", "System", true);
    c.add_section("engine", "overview", "Info");
    c.add_section("engine", "display", "Display");
    c.add_section("engine", "timing", "Clock");
    c.add_section("engine", "camera", "Camera");
    c.add_section("engine", "input", "Input");

    auto snap_available = [](const Runtime& r, uintptr_t) -> bool { return r.snapshot != nullptr; };
    add_uint(c, "engine.overview.features", "Feature mask", "engine", "overview", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ(r.snapshot->features), nullptr, snap_available, 0, "core/config.inc");
    add_uint(c, "engine.overview.patches", "Installed writes", "engine", "overview", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ(r.snapshot->patches), nullptr, snap_available, 0, "core/patch_plan.inc");
    add_uint(c, "engine.overview.signatures", "Verified signatures", "engine", "overview", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ(r.snapshot->signatures), nullptr, snap_available, 0, "core/patch_plan.inc");
    add_uint(c, "engine.overview.generation", "Render generation", "engine", "overview", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ(r.snapshot->generation), nullptr, snap_available, 0, "core/render_lifecycle.inc");
    add_bool(c, "engine.overview.device_ready", "Device ready", "engine", "overview", F_READ_ONLY,
             PSU_DEBUG_READ(r.snapshot->ready != 0), nullptr, snap_available, 0, "core/render_lifecycle.inc");
    add_bool(c, "engine.overview.scene_open", "Scene open", "engine", "overview", F_READ_ONLY,
             PSU_DEBUG_READ(r.snapshot->scene_open != 0), nullptr, snap_available, 0, "core/render_lifecycle.inc");
    add_uint(c, "engine.overview.executable", "Executable id", "engine", "overview", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ(r.snapshot->executable), nullptr, snap_available, 0, "profiles/executable_identity.h");
    add_u64(c, "engine.overview.scenes", "Scenes begun", "engine", "overview", F_READ_ONLY, UINT64_MAX,
            PSU_DEBUG_READ(r.snapshot->scenes), snap_available, 0, "core/debug_monitor.inc");
    add_u64(c, "engine.overview.presents", "Presents", "engine", "overview", F_READ_ONLY, UINT64_MAX,
            PSU_DEBUG_READ(r.snapshot->presents), snap_available, 0, "core/debug_monitor.inc");

    /* Socket status; unavailable until the socket server reports a record. */
    auto socket_avail = [](const Runtime& r, uintptr_t) -> bool { return r.socket != nullptr; };
    add_bool(c, "engine.overview.socket_listening", "Socket listening", "engine", "overview", F_READ_ONLY,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 if (!r.socket)
                     return false;
                 v = Value::of(r.socket->listening);
                 return true;
             },
             nullptr, socket_avail, 0, "debug/debug_socket.cpp");
    add_uint(c, "engine.overview.socket_port", "Socket port", "engine", "overview", F_READ_ONLY, UINT32_MAX,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 if (!r.socket)
                     return false;
                 v = Value::of(r.socket->port);
                 return true;
             },
             nullptr, socket_avail, 0, "debug/debug_socket.cpp");
    add_uint(c, "engine.overview.socket_clients", "Socket clients", "engine", "overview", F_READ_ONLY, UINT32_MAX,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 if (!r.socket)
                     return false;
                 v = Value::of(r.socket->clients);
                 return true;
             },
             nullptr, socket_avail, 0, "debug/debug_socket.cpp");
    add_uint(c, "engine.overview.socket_requests", "Socket requests", "engine", "overview", F_READ_ONLY, UINT32_MAX,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 if (!r.socket)
                     return false;
                 v = Value::of(r.socket->requests);
                 return true;
             },
             nullptr, socket_avail, 0, "debug/debug_socket.cpp");
    add_uint(c, "engine.overview.socket_errors", "Socket errors", "engine", "overview", F_READ_ONLY, UINT32_MAX,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 if (!r.socket)
                     return false;
                 v = Value::of(r.socket->errors);
                 return true;
             },
             nullptr, socket_avail, 0, "debug/debug_socket.cpp");

    auto anchor_avail = [](const Runtime& r, uintptr_t) -> bool { return anchors(r) != nullptr; };

    /* Display/device fields. */
    add_uint(c, "engine.display.width", "Screen width", "engine", "display", F_READ_ONLY, UINT32_MAX,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 const EngineAnchors* a = anchors(r);
                 return a && read_u32(r, a->screen_width, v);
             },
             nullptr, anchor_avail, 0, "INV:docs/research/aoti-offline.md ScreenWidth A6C750");
    add_uint(c, "engine.display.height", "Screen height", "engine", "display", F_READ_ONLY, UINT32_MAX,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 const EngineAnchors* a = anchors(r);
                 return a && read_u32(r, a->screen_height, v);
             },
             nullptr, anchor_avail, 0, "INV:docs/research/aoti-offline.md ScreenHeight A6C754");
    add_uint(c, "engine.display.native_mode", "Native display mode", "engine", "display", F_READ_ONLY, UINT32_MAX,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 const EngineAnchors* a = anchors(r);
                 return a && read_u32(r, a->display_mode, v);
             },
             nullptr, anchor_avail, 0, "INV:research/aoti-offline/DISPLAY-MODE-CONSUMERS.md 93FE90");
    add_bool(c, "engine.display.device_present", "Final device pointer present", "engine", "display", F_READ_ONLY,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 const EngineAnchors* a = anchors(r);
                 return a && read_bool_ptr(r, a->device_ptr, v);
             },
             nullptr, anchor_avail, 0, "INV:docs/research/aoti-offline.md A6C760");
    add_bool(c, "engine.display.hwnd_present", "Game window present", "engine", "display", F_READ_ONLY,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 const EngineAnchors* a = anchors(r);
                 return a && read_bool_ptr(r, a->hwnd, v);
             },
             nullptr, anchor_avail, 0, "INV:docs/research/aoti-offline.md A6C76C");
    add_uint(c, "engine.display.renderer_pointer", "Renderer object", "engine", "display", F_READ_ONLY, UINT32_MAX,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 const EngineAnchors* a = anchors(r);
                 return a && read_u32(r, a->renderer_ptr, v);
             },
             nullptr, anchor_avail, 0, "INV:research/aoti-offline/TIMING.md D5D9E0");
    add_bool(c, "engine.display.renderer_dirty", "Renderer camera/light dirty", "engine", "display", F_READ_ONLY,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 const EngineAnchors* a = anchors(r);
                 uint32_t ptr = 0;
                 uint8_t dirty = 0;
                 if (!a || !u32(r, a->renderer_ptr, ptr) || !ptr || !u8(r, ptr + a->renderer_dirty_off, dirty))
                     return false;
                 v = Value::of(dirty != 0);
                 return true;
             },
             nullptr, anchor_avail, 0, "INV:research/aoti-offline/TIMING.md [D5D9E0]+0x42");
    add_uint(c, "engine.display.rate_tier", "Native detail tier (RATE)", "engine", "display", F_READ_ONLY,
             UINT32_MAX,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 const EngineAnchors* a = anchors(r);
                 return a && read_u32(r, a->rate_tier, v);
             },
             nullptr, anchor_avail, 0, "INV:docs/research/aoti-offline.md 9A3AF8");
    add_bool(c, "engine.display.posteffect_disable", "Native post-effect disable byte", "engine", "display",
             F_READ_ONLY,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 const EngineAnchors* a = anchors(r);
                 uint8_t x = 0;
                 if (!a || !u8(r, a->posteffect_disable, x))
                     return false;
                 v = Value::of(x != 0);
                 return true;
             },
             nullptr, anchor_avail, 0, "INV:docs/research/aoti-offline.md 9A3AEF");

    /* Timing / scheduler fields. */
    add_uint(c, "engine.timing.frame_tick", "Native frame tick", "engine", "timing", F_READ_ONLY, UINT32_MAX,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 const EngineAnchors* a = anchors(r);
                 return a && read_u32(r, a->frame_tick, v);
             },
             nullptr, anchor_avail, 0, "INV:research/aoti-offline/TIMING.md 9A3824");
    add_uint(c, "engine.timing.frame_rate", "Native rate setting", "engine", "timing", F_READ_ONLY, UINT32_MAX,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 const EngineAnchors* a = anchors(r);
                 return a && read_u32(r, a->frame_rate, v);
             },
             nullptr, anchor_avail, 0, "INV:docs/research/aoti-offline.md 9A3830");
    add_uint(c, "engine.timing.field_state", "Native field state", "engine", "timing", F_READ_ONLY, UINT32_MAX,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 const EngineAnchors* a = anchors(r);
                 return a && read_u32(r, a->field_state, v);
             },
             nullptr, anchor_avail, 0, "INV:docs/research/aoti-offline.md D532F8");
    add_uint(c, "engine.timing.field_root", "Native field root", "engine", "timing", F_READ_ONLY, UINT32_MAX,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 const EngineAnchors* a = anchors(r);
                 return a && read_u32(r, a->field_root, v);
             },
             nullptr, anchor_avail, 0, "INV:docs/research/aoti-offline.md D61C60");
    add_uint(c, "engine.timing.field_transition", "Native transition state", "engine", "timing", F_READ_ONLY,
             UINT32_MAX,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 const EngineAnchors* a = anchors(r);
                 return a && read_u32(r, a->field_transition, v);
             },
             nullptr, anchor_avail, 0, "INV:docs/research/aoti-offline.md D53320");
    add_u64(c, "engine.timing.pacing_calls", "Pacing calls", "engine", "timing", F_READ_ONLY, UINT64_MAX,
            PSU_DEBUG_READ(r.snapshot->pacing_calls), snap_available, 0, "core/timing.inc");
    add_u64(c, "engine.timing.native_interval", "Native interval (QPC)", "engine", "timing", F_READ_ONLY, UINT64_MAX,
            PSU_DEBUG_READ(r.snapshot->native_interval), snap_available, 0, "core/timing.inc");
    add_u64(c, "engine.timing.selected_interval", "Selected interval (QPC)", "engine", "timing", F_READ_ONLY,
            UINT64_MAX, PSU_DEBUG_READ(r.snapshot->selected_interval), snap_available, 0, "core/timing.inc");
    add_bool(c, "engine.timing.turbo", "Turbo held", "engine", "timing", F_READ_ONLY,
             PSU_DEBUG_READ(r.snapshot->turbo_requested != 0), nullptr, snap_available, 0, "modules/turbo.inc");

    /* Camera fields: index, table entry/core and live matrices. */
    add_uint(c, "engine.camera.index", "Selected camera index", "engine", "camera", F_READ_ONLY, 10,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 const EngineAnchors* a = anchors(r);
                 return a && read_u32(r, a->camera_index, v);
             },
             nullptr, anchor_avail, 0, "INV:docs/research/aoti-offline.md D5CF5C");
    add_uint(c, "engine.camera.core", "Camera core pointer", "engine", "camera", F_READ_ONLY, UINT32_MAX,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 v = Value::of(camera_core(r));
                 return anchors(r) != nullptr;
             },
             nullptr, anchor_avail, 0, "INV:research/aoti-offline/TIMING.md D50F30/D5CF5C");
    auto camera_avail = [](const Runtime& r, uintptr_t) -> bool { return camera_ready(r); };
    for (unsigned i = 0; i < 16; ++i)
    {
        add_float(c, kId("engine.camera.view", i), kId("View", i), "engine", "camera", F_READ_ONLY, -1e30, 1e30,
                  [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                  {
                      const EngineAnchors* a = anchors(r);
                      uint32_t core = camera_core(r);
                      float x = 0;
                      if (!a || !core || !f32(r, core + a->camera_view_off + (uint32_t)arg * 4u, x))
                          return false;
                      v = Value::of(x);
                      return true;
                  },
                  nullptr, camera_avail, i, "INV:research/aoti-offline/TIMING.md camera+0x10");
        add_float(c, kId("engine.camera.inverse", i), kId("Inverse", i), "engine", "camera", F_READ_ONLY, -1e30, 1e30,
                  [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                  {
                      const EngineAnchors* a = anchors(r);
                      uint32_t core = camera_core(r);
                      float x = 0;
                      if (!a || !core || !f32(r, core + a->camera_inverse_off + (uint32_t)arg * 4u, x))
                          return false;
                      v = Value::of(x);
                      return true;
                  },
                  nullptr, camera_avail, i, "INV:research/aoti-offline/TIMING.md camera+0x50");
        add_float(c, kId("engine.camera.projection", i), kId("Projection", i), "engine", "camera", F_READ_ONLY,
                  -1e30, 1e30,
                  [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                  {
                      const EngineAnchors* a = anchors(r);
                      uint32_t core = camera_core(r);
                      float x = 0;
                      if (!a || !core || !f32(r, core + a->camera_projection_off + (uint32_t)arg * 4u, x))
                          return false;
                      v = Value::of(x);
                      return true;
                  },
                  nullptr, camera_avail, i, "INV:research/aoti-offline/TIMING.md camera+0x90");
        add_float(c, kId("engine.camera.shared_view", i), kId("Shared view", i), "engine", "camera", F_READ_ONLY,
                  -1e30, 1e30,
                  [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                  {
                      const EngineAnchors* a = anchors(r);
                      float x = 0;
                      if (!a || !f32(r, a->shared_view + (uint32_t)arg * 4u, x))
                          return false;
                      v = Value::of(x);
                      return true;
                  },
                  nullptr, anchor_avail, i, "INV:research/aoti-offline/TIMING.md A5DF70");
    }
    for (unsigned i = 0; i < 6; ++i)
    {
        add_float(c, kId("engine.camera.direction", i), kId("Direction", i), "engine", "camera", F_READ_ONLY, -1e30,
                  1e30,
                  [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                  {
                      const EngineAnchors* a = anchors(r);
                      uint32_t core = camera_core(r);
                      float x = 0;
                      if (!a || !core || !f32(r, core + a->camera_direction_off + (uint32_t)arg * 4u, x))
                          return false;
                      v = Value::of(x);
                      return true;
                  },
                  nullptr, camera_avail, i, "INV:research/aoti-offline/TIMING.md camera+0xD0");
    }

    /* Native light records (up to 8, documented 0xC8 stride). */
    add_uint(c, "engine.camera.light_count", "Native light count", "engine", "camera", F_READ_ONLY, UINT32_MAX,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 const EngineAnchors* a = anchors(r);
                 return a && read_u32(r, a->light_count, v);
             },
             nullptr, anchor_avail, 0, "INV:research/aoti-offline/TIMING.md D6D134");
    auto light_avail = [](const Runtime& r, uintptr_t) -> bool { return anchors(r) != nullptr; };
    for (unsigned i = 0; i < LIGHT_CAPACITY; ++i)
    {
        add_bool(c, kId("engine.light.enabled", i), kId("Light enabled", i), "engine", "camera", F_READ_ONLY,
                 [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                 {
                     const EngineAnchors* a = anchors(r);
                     uint32_t x = 0;
                     if (!a || !u32(r, light_cursor(a, (unsigned)arg) - a->light_enabled_back, x))
                         return false;
                     v = Value::of(x == 1);
                     return true;
                 },
                 nullptr, light_avail, i, "INV:research/aoti-offline/TIMING.md light cursor-0x34");
        add_uint(c, kId("engine.light.type", i), kId("Light type", i), "engine", "camera", F_READ_ONLY,
                 UINT32_MAX,
                 [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                 {
                     const EngineAnchors* a = anchors(r);
                     return a && read_u32(r, light_cursor(a, (unsigned)arg) - a->light_type_back, v);
                 },
                 nullptr, light_avail, i, "INV:research/aoti-offline/TIMING.md light cursor-0x30");
        for (unsigned k = 0; k < 3; ++k)
        {
            add_float(c, kId("engine.light.position", i * 3 + k), kId("Light position", i * 3 + k), "engine", "camera",
                      F_READ_ONLY, -1e30, 1e30,
                      [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                      {
                          const EngineAnchors* a = anchors(r);
                          unsigned i = (unsigned)arg / 3u, k = (unsigned)arg % 3u;
                          float x = 0;
                          if (!a || !f32(r, light_cursor(a, i) + a->light_position_off + k * 4u, x))
                              return false;
                          v = Value::of(x);
                          return true;
                      },
                      nullptr, light_avail, i * 3 + k, "INV:research/aoti-offline/TIMING.md light cursor+0x60");
            add_float(c, kId("engine.light.direction", i * 3 + k), kId("Light direction", i * 3 + k), "engine",
                      "camera", F_READ_ONLY, -1e30, 1e30,
                      [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                      {
                          const EngineAnchors* a = anchors(r);
                          unsigned i = (unsigned)arg / 3u, k = (unsigned)arg % 3u;
                          float x = 0;
                          if (!a || !f32(r, light_cursor(a, i) + a->light_direction_off + k * 4u, x))
                              return false;
                          v = Value::of(x);
                          return true;
                      },
                      nullptr, light_avail, i * 3 + k, "INV:research/aoti-offline/TIMING.md light cursor+0x6C");
        }
    }

    /* Native joystick records: raw state, not semantic action names. */
    add_u64(c, "engine.input.reads", "Input reads", "engine", "input", F_READ_ONLY, UINT64_MAX,
            PSU_DEBUG_READ(r.snapshot->input_reads), snap_available, 0, "core/debug_monitor.inc");
    add_u64(c, "engine.input.failures", "Input read failures", "engine", "input", F_READ_ONLY, UINT64_MAX,
            PSU_DEBUG_READ(r.snapshot->input_failures), snap_available, 0, "core/debug_monitor.inc");
    for (unsigned p = 0; p < JOYSTICK_PADS; ++p)
    {
        auto pad_avail = [](const Runtime& r, uintptr_t) -> bool { return anchors(r) != nullptr; };
        add_uint(c, kId("engine.input.pad.action_mask", p), kId("Pad action mask", p), "engine", "input", F_READ_ONLY,
                 UINT32_MAX,
                 [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                 {
                     const EngineAnchors* a = anchors(r);
                     return a && read_u32(r, a->joystick_actions + (uint32_t)arg * 0x24u, v);
                 },
                 nullptr, pad_avail, p, "INV:research/aoti-offline/INPUT.md action state A71400 stride 0x24");
        add_uint(c, kId("engine.input.pad.complement", p), kId("Pad complement mask", p), "engine", "input",
                 F_READ_ONLY, UINT32_MAX,
                 [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                 {
                     const EngineAnchors* a = anchors(r);
                     return a && read_u32(r, a->joystick_actions + (uint32_t)arg * 0x24u + 4u, v);
                 },
                 nullptr, pad_avail, p, "INV:research/aoti-offline/INPUT.md action state +0x04");
        add_uint(c, kId("engine.input.pad.pressed", p), kId("Pad newly pressed", p), "engine", "input", F_READ_ONLY,
                 UINT32_MAX,
                 [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                 {
                     const EngineAnchors* a = anchors(r);
                     return a && read_u32(r, a->joystick_actions + (uint32_t)arg * 0x24u + 8u, v);
                 },
                 nullptr, pad_avail, p, "INV:research/aoti-offline/INPUT.md action state +0x08");
        add_uint(c, kId("engine.input.pad.released", p), kId("Pad newly released", p), "engine", "input",
                 F_READ_ONLY, UINT32_MAX,
                 [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                 {
                     const EngineAnchors* a = anchors(r);
                     return a && read_u32(r, a->joystick_actions + (uint32_t)arg * 0x24u + 12u, v);
                 },
                 nullptr, pad_avail, p, "INV:research/aoti-offline/INPUT.md action state +0x0C");
        for (unsigned k = 0; k < 4; ++k)
        {
            add_float(c, kId("engine.input.pad.axis", p * 4 + k), kId("Pad axis", p * 4 + k), "engine", "input",
                      F_READ_ONLY, -1e30, 1e30,
                      [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                      {
                          const EngineAnchors* a = anchors(r);
                          unsigned p = (unsigned)arg / 4u, k = (unsigned)arg % 4u;
                          float x = 0;
                          if (!a || !f32(r, a->joystick_actions + p * 0x24u + 16u + k * 4u, x))
                              return false;
                          v = Value::of(x);
                          return true;
                      },
                      nullptr, pad_avail, p * 4 + k, "INV:research/aoti-offline/INPUT.md action state +0x10..0x1C");
        }
        add_bool(c, kId("engine.input.pad.enabled", p), kId("Pad enabled", p), "engine", "input", F_READ_ONLY,
                 [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                 {
                     const EngineAnchors* a = anchors(r);
                     uint32_t x = 0;
                     if (!a || !u32(r, a->joystick_actions + (uint32_t)arg * 0x24u + 0x20u, x))
                         return false;
                     v = Value::of((x & 1u) != 0);
                     return true;
                 },
                 nullptr, pad_avail, p, "INV:research/aoti-offline/INPUT.md action state +0x20");
        add_bool(c, kId("engine.input.device.present", p), kId("Pad device present", p), "engine", "input",
                 F_READ_ONLY,
                 [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                 {
                     const EngineAnchors* a = anchors(r);
                     uint32_t ptr = 0;
                     if (!a || !u32(r, a->joystick_devices + (uint32_t)arg * 0x84u + 0x2Cu, ptr))
                         return false;
                     v = Value::of(ptr != 0);
                     return true;
                 },
                 nullptr, pad_avail, p, "INV:docs/research/aoti-offline.md pad record A712F8 stride 0x84 +0x2C");
        add_int(c, kId("engine.input.device.xmin", p), kId("Pad X min", p), "engine", "input", F_READ_ONLY,
                 INT32_MIN, INT32_MAX,
                 [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                 {
                     const EngineAnchors* a = anchors(r);
                     return a && read_i32(r, a->joystick_devices + (uint32_t)arg * 0x84u + 0x6Cu, v);
                 },
                 nullptr, pad_avail, p, "INV:research/aoti-offline/INPUT.md pad record +0x6C");
        add_int(c, kId("engine.input.device.xmax", p), kId("Pad X max", p), "engine", "input", F_READ_ONLY,
                 INT32_MIN, INT32_MAX,
                 [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                 {
                     const EngineAnchors* a = anchors(r);
                     return a && read_i32(r, a->joystick_devices + (uint32_t)arg * 0x84u + 0x70u, v);
                 },
                 nullptr, pad_avail, p, "INV:research/aoti-offline/INPUT.md pad record +0x70");
        add_int(c, kId("engine.input.device.ymin", p), kId("Pad Y min", p), "engine", "input", F_READ_ONLY,
                 INT32_MIN, INT32_MAX,
                 [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                 {
                     const EngineAnchors* a = anchors(r);
                     return a && read_i32(r, a->joystick_devices + (uint32_t)arg * 0x84u + 0x74u, v);
                 },
                 nullptr, pad_avail, p, "INV:research/aoti-offline/INPUT.md pad record +0x74");
        add_int(c, kId("engine.input.device.ymax", p), kId("Pad Y max", p), "engine", "input", F_READ_ONLY,
                 INT32_MIN, INT32_MAX,
                 [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                 {
                     const EngineAnchors* a = anchors(r);
                     return a && read_i32(r, a->joystick_devices + (uint32_t)arg * 0x84u + 0x78u, v);
                 },
                 nullptr, pad_avail, p, "INV:research/aoti-offline/INPUT.md pad record +0x78");
        add_uint(c, kId("engine.input.device.ff_actuators", p), kId("Pad FF actuators", p), "engine", "input",
                 F_READ_ONLY, UINT32_MAX,
                 [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                 {
                     const EngineAnchors* a = anchors(r);
                     return a && read_u32(r, a->joystick_devices + (uint32_t)arg * 0x84u + 0x7Cu, v);
                 },
                 nullptr, pad_avail, p, "INV:research/aoti-offline/INPUT.md pad record +0x7C");
    }
}
} // namespace psu_debug
