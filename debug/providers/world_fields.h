#pragma once
/* World window: documented native CSD canvas/icon/audio data and plugin UI
   state. Native objects without a verified static root are deliberately not
   guessed; their fields report unavailable on non-AOTI-offline profiles. */
#include "engine_fields.h"

namespace psu_debug
{
inline void register_world_fields(DebugCatalog& c)
{
    using namespace engine_detail;
    c.add_window("world", "PSU Debug - World", "System", false);
    c.add_section("world", "csd", "CSD");
    c.add_section("world", "windows", "UI");
    c.add_section("world", "radar", "Radar");
    c.add_section("world", "audio", "Audio");
    c.add_section("world", "config", "Config");

    auto snap_available = [](const Runtime& r, uintptr_t) -> bool { return r.snapshot != nullptr; };
    auto anchor_avail = [](const Runtime& r, uintptr_t) -> bool { return anchors(r) != nullptr; };

    /* CSD canvas records documented in CSD-CAST-COORDINATES.md. */
    for (unsigned canvas = 0; canvas < 2; ++canvas)
    {
        const char* fields[7] = {"width", "height", "inv_width", "inv_height", "origin_x", "origin_y", "aspect"};
        const char* labels[7] = {"Canvas width", "Canvas height", "Canvas inverse width", "Canvas inverse height",
                                 "Canvas origin X", "Canvas origin Y", "Canvas aspect"};
        for (unsigned f = 0; f < 7; ++f)
        {
            add_float(c, kId("world.csd.canvas.", canvas * 7 + f), kId(labels[f], canvas), "world", "csd",
                      F_READ_ONLY, -1e30, 1e30,
                      [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                      {
                          const EngineAnchors* a = anchors(r);
                          unsigned canvas = (unsigned)arg / 7u, f = (unsigned)arg % 7u;
                          uint32_t offsets[7] = {a ? a->canvas_width_off : 0, a ? a->canvas_height_off : 0,
                                                 a ? a->canvas_inv_width_off : 0, a ? a->canvas_inv_height_off : 0,
                                                 a ? a->canvas_origin_x_off : 0, a ? a->canvas_origin_y_off : 0,
                                                 a ? a->canvas_aspect_off : 0};
                          float x = 0;
                          if (!a)
                              return false;
                          const uint32_t base = canvas == 0 ? a->csd_canvas0 : a->csd_canvas1;
                          if (!f32(r, base + offsets[f], x))
                              return false;
                          v = Value::of(x);
                          return true;
                      },
                      nullptr, [](const Runtime& r, uintptr_t) -> bool
                      {
                          return anchors(r) != nullptr;
                      },
                      canvas * 7 + f, "INV:research/aoti-offline/CSD-CAST-COORDINATES.md A715FC/A71618");
            (void)fields;
        }
    }

    /* Plugin UI state. */
    add_uint(c, "world.windows.ui_scale_percent", "UI scale percent", "world", "windows", F_READ_ONLY, 100,
             PSU_DEBUG_READ(r.snapshot->ui_scale_percent), nullptr, snap_available, 0, "core/ui_scale.h");
    add_bool(c, "world.windows.ui_feature", "UI feature enabled", "world", "windows", F_READ_ONLY,
             PSU_DEBUG_READ((r.snapshot->features & (1u << 1)) != 0), nullptr, snap_available, 0,
             "core/feature_ids.h");
    add_bool(c, "world.windows.live_ui_available", "Live UI scale available", "world", "windows", F_READ_ONLY,
             PSU_DEBUG_READ((r.snapshot->live_available & PSU_TEST_UI_SCALE) != 0), nullptr, snap_available, 0,
             "modules/debug_overlay.inc");
    add_uint(c, "world.windows.screen_width", "Engine width", "world", "windows", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ(r.snapshot->width), nullptr, snap_available, 0, "modules/debug_overlay.inc");
    add_uint(c, "world.windows.screen_height", "Engine height", "world", "windows", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ(r.snapshot->height), nullptr, snap_available, 0, "modules/debug_overlay.inc");

    /* Icon queue: pointer global D5E8B8, object +0x24 count / +0x28 buffer. */
    add_bool(c, "world.radar.icon_queue_present", "Icon queue present", "world", "radar", F_READ_ONLY,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 const EngineAnchors* a = anchors(r);
                 uint32_t ptr = 0;
                 if (!a || !u32(r, a->icon_queue_ptr, ptr))
                     return false;
                 v = Value::of(ptr != 0);
                 return true;
             },
             nullptr, anchor_avail, 0, "INV:research/aoti-offline/fields.tsv D5E8B8");
    add_uint(c, "world.radar.icon_queue_count", "Icon queue count", "world", "radar", F_READ_ONLY, UINT32_MAX,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 const EngineAnchors* a = anchors(r);
                 uint32_t ptr = 0;
                 if (!a || !u32(r, a->icon_queue_ptr, ptr) || !ptr)
                     return false;
                 return read_u32(r, ptr + a->icon_queue_count_off, v);
             },
             nullptr, anchor_avail, 0, "INV:research/aoti-offline/fields.tsv IconQueue +0x24");
    add_uint(c, "world.radar.icon_queue_buffer", "Icon queue buffer", "world", "radar", F_READ_ONLY, UINT32_MAX,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 const EngineAnchors* a = anchors(r);
                 uint32_t ptr = 0;
                 if (!a || !u32(r, a->icon_queue_ptr, ptr) || !ptr)
                     return false;
                 return read_u32(r, ptr + a->icon_queue_buffer_off, v);
             },
             nullptr, anchor_avail, 0, "INV:research/aoti-offline/fields.tsv IconQueue +0x28");

    /* Audio owners: SE and BGM pointers are static globals in the AOTI
       offline profile; record layout from AUDIO-TOPOLOGY.md. */
    auto audio_avail = [](const Runtime& r, uintptr_t) -> bool
    {
        const EngineAnchors* a = anchors(r);
        uint32_t owner = 0;
        return a && u32(r, a->audio_se_owner_ptr, owner) && owner != 0;
    };
    add_uint(c, "world.audio.se_active_count", "SE active records", "world", "audio", F_READ_ONLY, UINT32_MAX,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 const EngineAnchors* a = anchors(r);
                 if (!a)
                     return false;
                 uint32_t owner = audio_owner(r, a, a->audio_se_owner_ptr);
                 return owner && read_u32(r, owner + a->se_active_count_off, v);
             },
             nullptr, audio_avail, 0, "INV:research/aoti-offline/AUDIO-TOPOLOGY.md owner+0x5CC");
    for (unsigned k = 0; k < 3; ++k)
    {
        add_float(c, kId("world.audio.se_listener_origin", k), kId("Listener origin", k), "world", "audio",
                  F_READ_ONLY, -1e30, 1e30,
                  [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                  {
                      const EngineAnchors* a = anchors(r);
                      if (!a)
                          return false;
                      uint32_t owner = audio_owner(r, a, a->audio_se_owner_ptr);
                      float x = 0;
                      if (!owner || !f32(r, owner + a->se_listener_origin_off + (uint32_t)arg * 4u, x))
                          return false;
                      v = Value::of(x);
                      return true;
                  },
                  nullptr, audio_avail, k, "INV:research/aoti-offline/AUDIO-TOPOLOGY.md owner+0x594");
        add_float(c, kId("world.audio.se_listener_look", k), kId("Listener look", k), "world", "audio", F_READ_ONLY,
                  -1e30, 1e30,
                  [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                  {
                      const EngineAnchors* a = anchors(r);
                      if (!a)
                          return false;
                      uint32_t owner = audio_owner(r, a, a->audio_se_owner_ptr);
                      float x = 0;
                      if (!owner || !f32(r, owner + a->se_listener_look_off + (uint32_t)arg * 4u, x))
                          return false;
                      v = Value::of(x);
                      return true;
                  },
                  nullptr, audio_avail, k, "INV:research/aoti-offline/AUDIO-TOPOLOGY.md owner+0x5A0");
    }
    add_float(c, "world.audio.se_gain", "SE gain scalar", "world", "audio", F_READ_ONLY, -1e30, 1e30,
              [](const Runtime& r, uintptr_t, Value& v) -> bool
              {
                  const EngineAnchors* a = anchors(r);
                  if (!a)
                      return false;
                  uint32_t owner = audio_owner(r, a, a->audio_se_owner_ptr);
                  float x = 0;
                  if (!owner || !f32(r, owner + a->se_gain_off, x))
                      return false;
                  v = Value::of(x);
                  return true;
              },
              nullptr, audio_avail, 0, "INV:research/aoti-offline/AUDIO-GAIN.md owner+0x5AC");
    add_bool(c, "world.audio.se_focus_ready", "SE focus ready bit", "world", "audio", F_READ_ONLY,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 const EngineAnchors* a = anchors(r);
                 if (!a)
                     return false;
                 uint32_t owner = audio_owner(r, a, a->audio_se_owner_ptr);
                 uint32_t x = 0;
                 if (!owner || !u32(r, owner + a->se_focus_off, x))
                     return false;
                 v = Value::of((x & 1u) != 0);
                 return true;
             },
             nullptr, audio_avail, 0, "INV:research/aoti-offline/AUDIO-TOPOLOGY.md owner+0x5D8");
    for (unsigned i = 0; i < 4; ++i)
    {
        add_uint(c, kId("world.audio.se_record.state", i), kId("SE record state", i), "world", "audio", F_READ_ONLY,
                 UINT32_MAX,
                 [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                 {
                     const EngineAnchors* a = anchors(r);
                     if (!a)
                         return false;
                     uint32_t owner = audio_owner(r, a, a->audio_se_owner_ptr);
                     if (!owner)
                         return false;
                     return read_u32(r, owner + a->se_records_off + (uint32_t)arg * a->se_record_stride, v);
                 },
                 nullptr, audio_avail, i, "INV:research/aoti-offline/AUDIO-TOPOLOGY.md SE record +0");
        add_uint(c, kId("world.audio.se_record.identity", i), kId("SE record identity", i), "world", "audio",
                 F_READ_ONLY, UINT32_MAX,
                 [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                 {
                     const EngineAnchors* a = anchors(r);
                     if (!a)
                         return false;
                     uint32_t owner = audio_owner(r, a, a->audio_se_owner_ptr);
                     if (!owner)
                         return false;
                     return read_u32(r, owner + a->se_records_off + (uint32_t)arg * a->se_record_stride + 4u, v);
                 },
                 nullptr, audio_avail, i, "INV:research/aoti-offline/AUDIO-TOPOLOGY.md SE record +4");
        add_uint(c, kId("world.audio.se_record.handle", i), kId("SE record handle", i), "world", "audio",
                 F_READ_ONLY, UINT32_MAX,
                 [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                 {
                     const EngineAnchors* a = anchors(r);
                     if (!a)
                         return false;
                     uint32_t owner = audio_owner(r, a, a->audio_se_owner_ptr);
                     if (!owner)
                         return false;
                     return read_u32(r, owner + a->se_records_off + (uint32_t)arg * a->se_record_stride + 8u, v);
                 },
                 nullptr, audio_avail, i, "INV:research/aoti-offline/AUDIO-TOPOLOGY.md SE record +8");
        add_uint(c, kId("world.audio.se_record.timer", i), kId("SE record timer", i), "world", "audio", F_READ_ONLY,
                 UINT32_MAX,
                 [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                 {
                     const EngineAnchors* a = anchors(r);
                     if (!a)
                         return false;
                     uint32_t owner = audio_owner(r, a, a->audio_se_owner_ptr);
                     if (!owner)
                         return false;
                     return read_u32(r, owner + a->se_records_off + (uint32_t)arg * a->se_record_stride + 0x10u, v);
                 },
                 nullptr, audio_avail, i, "INV:research/aoti-offline/AUDIO-TOPOLOGY.md SE record +0x10");
    }
    add_bool(c, "world.audio.bgm_present", "BGM owner present", "world", "audio", F_READ_ONLY,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 const EngineAnchors* a = anchors(r);
                 uint32_t owner = 0;
                 if (!a || !u32(r, a->audio_bgm_owner_ptr, owner))
                     return false;
                 v = Value::of(owner != 0);
                 return true;
             },
             nullptr, anchor_avail, 0, "INV:research/aoti-offline/AUDIO-GAIN.md A6AA80");
    add_uint(c, "world.audio.bgm_readiness", "BGM owner scalar", "world", "audio", F_READ_ONLY, UINT32_MAX,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 const EngineAnchors* a = anchors(r);
                 if (!a)
                     return false;
                 uint32_t owner = audio_owner(r, a, a->audio_bgm_owner_ptr);
                 return owner && read_u32(r, owner + 4u, v);
             },
             nullptr, anchor_avail, 0, "INV:research/aoti-offline/AUDIO-GAIN.md BGM owner+4");
    add_uint(c, "world.audio.bgm_stream0", "BGM stream selector 0", "world", "audio", F_READ_ONLY, UINT32_MAX,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 const EngineAnchors* a = anchors(r);
                 if (!a)
                     return false;
                 uint32_t owner = audio_owner(r, a, a->audio_bgm_owner_ptr);
                 return owner && read_u32(r, owner + 8u, v);
             },
             nullptr, anchor_avail, 0, "INV:research/aoti-offline/AUDIO-GAIN.md BGM owner+8");
    add_uint(c, "world.audio.bgm_stream1", "BGM stream selector 1", "world", "audio", F_READ_ONLY, UINT32_MAX,
             [](const Runtime& r, uintptr_t, Value& v) -> bool
             {
                 const EngineAnchors* a = anchors(r);
                 if (!a)
                     return false;
                 uint32_t owner = audio_owner(r, a, a->audio_bgm_owner_ptr);
                 return owner && read_u32(r, owner + 0x0cu, v);
             },
             nullptr, anchor_avail, 0, "INV:research/aoti-offline/AUDIO-GAIN.md BGM owner+C");

    /* Config/effective plugin values already consumed by the runtime. */
    add_uint(c, "world.config.live_available", "Live control availability mask", "world", "config", F_READ_ONLY,
             UINT32_MAX, PSU_DEBUG_READ(r.snapshot->live_available), nullptr, snap_available, 0,
             "modules/debug_overlay.inc");
    add_uint(c, "world.config.live_pending", "Live pending mask", "world", "config", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ(r.snapshot->live_pending), nullptr, snap_available, 0, "modules/debug_overlay.inc");
    add_uint(c, "world.config.af_limit", "AF limit", "world", "config", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ(r.snapshot->af_limit), nullptr, snap_available, 0, "modules/mesh_filter.inc");
    add_bool(c, "world.config.af_available", "AF available", "world", "config", F_READ_ONLY,
             PSU_DEBUG_READ((r.snapshot->live_available & PSU_TEST_AF) != 0), nullptr, snap_available, 0,
             "modules/debug_overlay.inc");
    add_uint(c, "world.config.replay_good", "Replay extra slots good", "world", "config", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ(r.snapshot->replay_good), nullptr, snap_available, 0, "modules/highfps.inc");
    add_uint(c, "world.config.replay_late", "Replay extra slots late", "world", "config", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ(r.snapshot->replay_late), nullptr, snap_available, 0, "modules/highfps.inc");
    add_uint(c, "world.config.replay_guard", "Replay guard skips", "world", "config", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ(r.snapshot->replay_guard), nullptr, snap_available, 0, "modules/highfps.inc");
    add_bool(c, "world.config.replay_failed", "Replay failed", "world", "config", F_READ_ONLY,
             PSU_DEBUG_READ(r.snapshot->replay_failed != 0), nullptr, snap_available, 0, "modules/highfps.inc");
}
} // namespace psu_debug
