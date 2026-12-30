#pragma once
/* Appearance tool: Developer Workspace presentation settings persisted in the
   plugin preference INI. Fields stay in the shared catalog and route through
   psu_ui controls like every other tool. */
#include "provider_util.h"
#include "../workspace_preferences.h"

namespace psu_debug
{
inline void register_workspace_fields(DebugCatalog& c)
{
    c.add_window("appearance", "PSU Debug - Appearance", "Tools", false);
    c.add_section("appearance", "appearance", "Appearance");

    add_uint_range(
        c, "appearance.background_opacity", "Background opacity (%)", "appearance", "appearance", 0,
        (uint64_t)psu_prefs::kBackgroundOpacityMin, (uint64_t)psu_prefs::kBackgroundOpacityMax,
        [](const Runtime&, uintptr_t, Value& v) -> bool
        {
            v = Value::of((unsigned)psu_prefs::current_appearance().background_opacity);
            return true;
        },
        [](Runtime&, uintptr_t, const Value& v) -> bool
        {
            return psu_prefs::set_background_opacity((int)v.u);
        },
        nullptr, 0, "psu-fix.ini [Workspace] BackgroundOpacity");
    add_uint_range(
        c, "appearance.font_size", "Font size (px)", "appearance", "appearance", 0,
        (uint64_t)psu_prefs::kFontSizeMin, (uint64_t)psu_prefs::kFontSizeMax,
        [](const Runtime&, uintptr_t, Value& v) -> bool
        {
            v = Value::of((unsigned)psu_prefs::current_appearance().font_size);
            return true;
        },
        [](Runtime&, uintptr_t, const Value& v) -> bool
        {
            return psu_prefs::set_font_size((int)v.u);
        },
        nullptr, 0, "psu-fix.ini [Workspace] FontSize");
    add_uint_range(
        c, "appearance.ui_scale", "UI scale (%)", "appearance", "appearance", 0,
        (uint64_t)psu_prefs::kUiScaleMin, (uint64_t)psu_prefs::kUiScaleMax,
        [](const Runtime&, uintptr_t, Value& v) -> bool
        {
            v = Value::of((unsigned)psu_prefs::current_appearance().ui_scale);
            return true;
        },
        [](Runtime&, uintptr_t, const Value& v) -> bool
        {
            return psu_prefs::set_ui_scale((int)v.u);
        },
        nullptr, 0, "psu-fix.ini [Workspace] UIScale");
}
} // namespace psu_debug
