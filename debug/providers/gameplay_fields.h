#pragma once
/* Gameplay window: UI scale, scene-camera FOV and native UI gallery controls,
   all through the shared contract and existing command owners. */
#include "provider_util.h"
#include "../engine_anchors.h"

namespace psu_debug
{
inline const char* ui_scale_reason(const Runtime& r, uintptr_t)
{
    if (!r.snapshot)
        return "waiting for debug state";
    if (!(r.snapshot->features & (1u << FEATURE_UI)))
        return "Requires UI=1";
    return "Requires supported 16:9 resolution and ready render hooks";
}
inline const char* fov_reason(const Runtime& r, uintptr_t)
{
    if (!r.snapshot)
        return "waiting for debug state";
    if (!(r.snapshot->features & (1u << FEATURE_LIVE_GRAPHICS_TEST)))
        return "Requires LiveGraphicsTesting=1 and offline AOTI scene-camera hooks";
    return "Scene-camera hooks unavailable (offline AOTI layout and ready render device required)";
}
inline const char* gallery_reason(const Runtime& r, uintptr_t)
{
    if (!r.snapshot)
        return "waiting for debug state";
    if (r.snapshot->executable != EXEC_AOTI_OFFLINE)
        return "Requires AOTI offline executable";
    if (r.snapshot->gallery_pending)
        return "Gallery action already pending";
    return "Native UI gallery unavailable";
}
inline const char* gallery_close_reason(const Runtime& r, uintptr_t)
{
    if (!r.snapshot)
        return "waiting for debug state";
    if (r.snapshot->executable != EXEC_AOTI_OFFLINE)
        return "Requires AOTI offline executable";
    if (r.snapshot->gallery_pending)
        return "Gallery action already pending";
    if (r.snapshot->gallery_status != 2)
        return "Gallery window is not open";
    return "Close unavailable";
}
inline void register_gameplay_fields(DebugCatalog& c)
{
    c.add_window("gameplay", "PSU Debug - Gameplay", "UI", false);
    c.add_section("gameplay", "uiscale", "Scale");
    c.add_section("gameplay", "scenecamera", "View");
    c.add_section("gameplay", "gallery", "Gallery");
    c.add_section("gameplay", "restart", "Restart");

    auto snap = [](const Runtime& r, uintptr_t) -> bool { return r.snapshot != nullptr; };
    auto avail_ui = [](const Runtime& r, uintptr_t) -> bool
    {
        return r.snapshot && (r.snapshot->live_available & PSU_TEST_UI_SCALE) != 0;
    };
    auto avail_fov = [](const Runtime& r, uintptr_t) -> bool
    {
        return r.snapshot && (r.snapshot->live_available & PSU_TEST_FOV) != 0;
    };
    auto avail_gallery = [](const Runtime& r, uintptr_t) -> bool
    {
        return r.snapshot && (r.snapshot->live_available & PSU_TEST_GALLERY) != 0 && r.snapshot->gallery_pending == 0;
    };
    auto avail_gallery_close = [](const Runtime& r, uintptr_t) -> bool
    {
        return r.snapshot && (r.snapshot->live_available & PSU_TEST_GALLERY) != 0 && r.snapshot->gallery_pending == 0 &&
               r.snapshot->gallery_status == 2;
    };

    add_uint_range(c, "gameplay.uiscale.percent", "UI scale (%)", "gameplay", "uiscale", 0, 50, 100,
                   PSU_DEBUG_READ(r.snapshot->ui_scale_percent),
                   [](Runtime& r, uintptr_t, const Value& v) -> bool { return emit_ui_scale(r, (unsigned)v.u); },
                   avail_ui, 0, "core/ui_scale.h", nullptr, 0, ui_scale_reason);
    add_action(c, "gameplay.uiscale.reset", "100% UI scale", "gameplay", "uiscale", 0,
               [](Runtime& r, uintptr_t, const Value&) -> bool { return emit_ui_scale(r, 100); }, avail_ui, 0,
               "modules/debug_overlay.inc", ui_scale_reason);
    add_uint(c, "gameplay.uiscale.applied_percent", "Applied UI scale", "gameplay", "uiscale", F_READ_ONLY, 100,
             PSU_DEBUG_READ(r.snapshot->ui_scale_percent), nullptr, snap, 0, "modules/debug_overlay.inc");
    add_uint(c, "gameplay.uiscale.pending", "UI scale pending", "gameplay", "uiscale", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ((r.snapshot->live_pending & PSU_TEST_UI_SCALE) != 0), nullptr, snap, 0,
             "modules/debug_overlay.inc");

    add_uint_range(c, "gameplay.scenecamera.fov", "FOV (%)", "gameplay", "scenecamera", 0, 75, 150,
                   PSU_DEBUG_READ(r.snapshot->fov_percent),
                   [](Runtime& r, uintptr_t, const Value& v) -> bool { return emit_fov(r, (unsigned)v.u); }, avail_fov,
                   0, "modules/scene_camera_live.inc", nullptr, 0, fov_reason);
    add_action(c, "gameplay.scenecamera.reset", "100% FOV", "gameplay", "scenecamera", 0,
               [](Runtime& r, uintptr_t, const Value&) -> bool { return emit_fov(r, 100); }, avail_fov, 0,
               "modules/scene_camera_live.inc", fov_reason);
    add_uint(c, "gameplay.scenecamera.changes", "FOV changes", "gameplay", "scenecamera", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ(r.snapshot->fov_changes), nullptr, snap, 0, "modules/scene_camera_live.inc");
    add_uint(c, "gameplay.scenecamera.marked", "FOV marked", "gameplay", "scenecamera", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ(r.snapshot->fov_marked), nullptr, snap, 0, "modules/scene_camera_live.inc");
    add_uint(c, "gameplay.scenecamera.rejected", "FOV rejected", "gameplay", "scenecamera", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ(r.snapshot->fov_rejected), nullptr, snap, 0, "modules/scene_camera_live.inc");
    add_bool(c, "gameplay.scenecamera.available", "Scene camera hooks available", "gameplay", "scenecamera",
             F_READ_ONLY, PSU_DEBUG_READ((r.snapshot->live_available & PSU_TEST_FOV) != 0), nullptr, snap, 0,
             "modules/debug_overlay.inc");

    static const char* const fixtures[] = {"Types selector", "Long text selector", "Lower selector",
                                           "Spawn native message", "Wide reward message"};
    static const char* const fixture_ids[] = {"gameplay.gallery.types", "gameplay.gallery.long", "gameplay.gallery.lower",
                                              "gameplay.gallery.message", "gameplay.gallery.reward"};
    for (unsigned i = 0; i < 5; ++i)
    {
        add_action(c, fixture_ids[i], fixtures[i], "gameplay", "gallery", 0,
                   [](Runtime& r, uintptr_t action, const Value&) -> bool
                   {
                       return emit_gallery(r, (unsigned)action);
                   },
                   avail_gallery, i + 1, "modules/native_ui_gallery.inc", gallery_reason);
    }
    add_action(c, "gameplay.gallery.close", "Close gallery window", "gameplay", "gallery", 0,
               [](Runtime& r, uintptr_t, const Value&) -> bool { return emit_gallery(r, PSU_GALLERY_CLOSE); },
               avail_gallery_close, PSU_GALLERY_CLOSE, "modules/native_ui_gallery.inc", gallery_close_reason);
    add_uint(c, "gameplay.gallery.status", "Gallery status", "gameplay", "gallery", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ(r.snapshot->gallery_status), nullptr, snap, 0, "modules/native_ui_gallery.inc");
    add_uint(c, "gameplay.gallery.fixture", "Gallery fixture", "gameplay", "gallery", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ(r.snapshot->gallery_fixture), nullptr, snap, 0, "modules/native_ui_gallery.inc");
    add_uint(c, "gameplay.gallery.pending_action", "Gallery pending action", "gameplay", "gallery", F_READ_ONLY,
             UINT32_MAX, PSU_DEBUG_READ(r.snapshot->gallery_pending), nullptr, snap, 0,
             "modules/native_ui_gallery.inc");

    add_bool(c, "gameplay.restart.scene_16bit", "Scene 16-bit requested", "gameplay", "restart", F_READ_ONLY,
             PSU_DEBUG_READ((r.snapshot->features & (1u << 12)) != 0), nullptr, snap, 0, "core/feature_ids.h");
    add_bool(c, "gameplay.restart.backbuffer_10bit", "10-bit backbuffer requested", "gameplay", "restart",
             F_READ_ONLY, PSU_DEBUG_READ((r.snapshot->features & (1u << 13)) != 0), nullptr, snap, 0,
             "core/feature_ids.h");
}
} // namespace psu_debug
