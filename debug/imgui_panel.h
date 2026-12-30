#pragma once
/* Debug frontend: one shared element contract rendered as translucent,
   tabbed windows. Controls and live readouts are separated for scanability;
   every field and control comes from DebugCatalog and the socket service
   consumes the same descriptors. */
#include "imgui.h"
#include "mouse_items.h"
#include "debug_api.h"
#include "debug_contract.h"
#include "debug_catalog.h"
#include "workspace.h"
#include "workspace_preferences.h"
#include "ui_system.h"
#include "../third_party/shaderwall-ui/theme_imgui.h"
#include <cstdio>
#include <cstring>

// Independent of game UI scale. Normal is 1.5x at 4K, not 3x.
inline float psu_debug_scale(unsigned height, unsigned index)
{
    const float multipliers[] = {0.8f, 1.f, 1.25f, 1.5f};
    float base = float(height) / 1440.f;
    if (base < 1.f)
        base = 1.f;
    if (base > 1.5f)
        base = 1.5f;
    return base * multipliers[index < PSU_DEBUG_SIZES ? index : 1];
}
inline float psu_debug_page_scale(unsigned height, unsigned index, unsigned page)
{
    float scale = psu_debug_scale(height, index);
    /* Keep every window, tab and footer on-screen on small displays even at
       the largest size setting; 4K and 1440p keep the full multiplier. */
    if (scale > float(height) / 700.f)
        scale = float(height) / 700.f;
    if (page == PSU_DEBUG_TEST_PAGE && scale > float(height) / 600.f)
        scale = float(height) / 600.f;
    if ((page == PSU_DEBUG_GRAPHICS_PAGE || page == PSU_DEBUG_TUNING_PAGE) && scale > float(height) / 720.f)
        scale = float(height) / 720.f;
    return scale;
}
inline constexpr float PSU_DEBUG_WINDOW_ALPHA = 0.94f;
inline void psu_debug_apply_style(float scale, const psu_prefs::WorkspaceAppearance& appearance)
{
    const psu_prefs::WorkspaceAppearance current = psu_prefs::clamp_appearance(appearance);
    swtheme::apply({swtheme::presets[0].palette, true, scale, 1.f}, 1.f);
    ImGuiStyle& st = ImGui::GetStyle();
    st.FontSizeBase = float(current.font_size);
    st.WindowPadding = ImVec2(10.f * scale, 8.f * scale);
    st.FramePadding = ImVec2(6.f * scale, 4.f * scale);
    st.ItemSpacing = ImVec2(7.f * scale, 5.f * scale);
    st.ItemInnerSpacing = ImVec2(5.f * scale, 4.f * scale);
    st.ScrollbarSize = 14.f * scale;
    st.GrabMinSize = 11.f * scale;
    st.WindowRounding = 5.f * scale;
    st.FrameRounding = 3.f * scale;
    st.GrabRounding = 3.f * scale;
    st.TabRounding = 4.f * scale;
    st.WindowBorderSize = 1.f * scale;
    st.FrameBorderSize = 1.f * scale;
    /* High-contrast dark surface: readable over bright gameplay without being
       fully opaque, with clear distinction between active, disabled and
       informational text. */
    auto col = [](float r, float g, float b, float a = 1.f) { return ImVec4(r, g, b, a); };
    const float background_alpha = float(current.background_opacity) / 100.f;
    st.Colors[ImGuiCol_Text] = col(0.95f, 0.97f, 1.00f);
    st.Colors[ImGuiCol_TextDisabled] = col(0.72f, 0.76f, 0.83f);
    st.Colors[ImGuiCol_WindowBg] = col(0.055f, 0.070f, 0.095f, background_alpha);
    st.Colors[ImGuiCol_ChildBg] = col(0.075f, 0.095f, 0.125f, background_alpha);
    st.Colors[ImGuiCol_PopupBg] = col(0.075f, 0.095f, 0.125f, 0.98f);
    st.Colors[ImGuiCol_Border] = col(0.30f, 0.40f, 0.54f, 0.95f);
    st.Colors[ImGuiCol_FrameBg] = col(0.13f, 0.17f, 0.23f);
    st.Colors[ImGuiCol_FrameBgHovered] = col(0.19f, 0.26f, 0.35f);
    st.Colors[ImGuiCol_FrameBgActive] = col(0.23f, 0.33f, 0.45f);
    st.Colors[ImGuiCol_TitleBg] = col(0.070f, 0.090f, 0.120f, 0.96f);
    st.Colors[ImGuiCol_TitleBgActive] = col(0.110f, 0.180f, 0.270f, 0.98f);
    st.Colors[ImGuiCol_TitleBgCollapsed] = col(0.070f, 0.090f, 0.120f, 0.96f);
    st.Colors[ImGuiCol_ScrollbarBg] = col(0.060f, 0.080f, 0.105f, 0.85f);
    st.Colors[ImGuiCol_ScrollbarGrab] = col(0.33f, 0.42f, 0.55f);
    st.Colors[ImGuiCol_ScrollbarGrabHovered] = col(0.42f, 0.54f, 0.70f);
    st.Colors[ImGuiCol_ScrollbarGrabActive] = col(0.48f, 0.64f, 0.84f);
    st.Colors[ImGuiCol_CheckMark] = col(0.35f, 0.88f, 0.66f);
    st.Colors[ImGuiCol_SliderGrab] = col(0.36f, 0.72f, 1.00f);
    st.Colors[ImGuiCol_SliderGrabActive] = col(0.55f, 0.82f, 1.00f);
    st.Colors[ImGuiCol_Button] = col(0.16f, 0.23f, 0.32f);
    st.Colors[ImGuiCol_ButtonHovered] = col(0.23f, 0.35f, 0.49f);
    st.Colors[ImGuiCol_ButtonActive] = col(0.27f, 0.50f, 0.72f);
    st.Colors[ImGuiCol_Header] = col(0.15f, 0.22f, 0.31f);
    st.Colors[ImGuiCol_HeaderHovered] = col(0.22f, 0.34f, 0.48f);
    st.Colors[ImGuiCol_HeaderActive] = col(0.26f, 0.46f, 0.66f);
    st.Colors[ImGuiCol_Separator] = col(0.32f, 0.42f, 0.55f);
    st.Colors[ImGuiCol_Tab] = col(0.11f, 0.15f, 0.21f);
    st.Colors[ImGuiCol_TabHovered] = col(0.24f, 0.34f, 0.47f);
    st.Colors[ImGuiCol_TabSelected] = col(0.16f, 0.38f, 0.58f);
    st.Colors[ImGuiCol_TabDimmed] = col(0.090f, 0.120f, 0.165f);
    st.Colors[ImGuiCol_TabDimmedSelected] = col(0.15f, 0.25f, 0.36f);
    st.Colors[ImGuiCol_TextSelectedBg] = col(0.22f, 0.44f, 0.68f, 0.70f);
    st.Colors[ImGuiCol_TableRowBg] = col(0.f, 0.f, 0.f, 0.f);
    st.Colors[ImGuiCol_TableRowBgAlt] = col(0.12f, 0.15f, 0.20f, 0.32f);
}
inline void psu_debug_apply_style(float scale)
{
    psu_debug_apply_style(scale, psu_prefs::current_appearance());
}

namespace psu_debug_panel_detail
{
inline const ImVec4 kAmber(1.00f, 0.78f, 0.36f, 1.f);
inline const ImVec4 kGreen(0.36f, 0.90f, 0.67f, 1.f);
inline const ImVec4 kMuted(0.72f, 0.76f, 0.83f, 1.f);
inline const ImVec4 kValue(0.95f, 0.97f, 1.00f, 1.f);

inline bool matches_section(const psu_debug::FieldDef& f, const char* window, const char* section)
{
    return std::strcmp(f.window, window) == 0 && std::strcmp(f.section, section) == 0;
}
inline const char* window_hint(const char* id)
{
    if (std::strcmp(id, "engine") == 0)
        return "Engine and plugin state (read-only).";
    if (std::strcmp(id, "world") == 0)
        return "Native scene, UI, radar and audio state (read-only).";
    if (std::strcmp(id, "graphics") == 0)
        return "Rendering controls; changes apply on the next frame.";
    if (std::strcmp(id, "pacing") == 0)
        return "Frame rate, motion and animation (session-only).";
    if (std::strcmp(id, "gameplay") == 0)
        return "UI scale, scene camera and gallery (session-only).";
    if (std::strcmp(id, "appearance") == 0)
        return "Workspace appearance; changes apply live and save to psu-fix.ini [Workspace].";
    return "";
}
inline bool is_control(const psu_debug::FieldDef& f)
{
    return f.kind == psu_debug::Kind::Action ||
           (f.kind != psu_debug::Kind::Text && (f.flags & psu_debug::F_READ_ONLY) == 0 && f.write != nullptr);
}
inline bool read_field(const psu_debug::FieldDef& f, const psu_debug::Runtime& rt, psu_debug::Value& v)
{
    return f.read && f.read(rt, f.arg, v);
}
inline bool format_value(const psu_debug::Value& v, char* out, std::size_t size)
{
    switch (v.kind)
    {
    case psu_debug::Kind::Bool:
        std::snprintf(out, size, "%s", v.b ? "On" : "Off");
        return true;
    case psu_debug::Kind::Int:
        std::snprintf(out, size, "%lld", (long long)v.i);
        return true;
    case psu_debug::Kind::UInt:
        std::snprintf(out, size, "%u", (unsigned)v.u);
        return true;
    case psu_debug::Kind::UInt64:
        std::snprintf(out, size, "%llu", (unsigned long long)v.u);
        return true;
    case psu_debug::Kind::Float:
        std::snprintf(out, size, "%.4f", v.f);
        return true;
    case psu_debug::Kind::Text:
        std::snprintf(out, size, "%s", v.text);
        return true;
    default:
        return false;
    }
}
inline void add_reason(const char* reasons[], unsigned& count, const char* reason)
{
    if (!reason || !*reason || !reasons)
        return;
    if (count >= 4)
        return;
    for (unsigned i = 0; i < count; ++i)
        if (std::strcmp(reasons[i], reason) == 0)
            return;
    reasons[count++] = reason;
}
inline void render_control(const psu_debug::DebugCatalog& catalog, const psu_debug::FieldDef& f,
                           psu_debug::Runtime& rt, float scale)
{
    using namespace psu_debug;
    ImGui::PushID(f.id);
    const bool available = field_available(f, rt);
    const bool enabled = rt.writable && available;
    ImGui::BeginDisabled(!enabled);
    if (f.kind == Kind::Action)
    {
        if (psu_mouse_widget::Button(f.label, ImVec2(ImGui::GetContentRegionAvail().x, 0.f)))
            set_field(catalog, f.id, Value::of(true), rt);
        ImGui::EndDisabled();
        ImGui::PopID();
        return;
    }
    Value value;
    if (!read_field(f, rt, value))
    {
        ImGui::TextColored(kAmber, "%s: unreadable", f.label);
        ImGui::EndDisabled();
        ImGui::PopID();
        return;
    }
    switch (f.kind)
    {
    case Kind::Bool:
    {
        bool checked = value.b;
        if (psu_mouse_widget::Checkbox(f.label, &checked))
            set_field(catalog, f.id, Value::of(checked), rt);
        break;
    }
    case Kind::Int:
    {
        int x = (int)value.i;
        if (psu_ui::slider_field(f.id, f.label, x, (int)f.min_i, (int)f.max_i, scale))
            set_field(catalog, f.id, Value::of((int)x), rt);
        break;
    }
    case Kind::UInt:
    {
        if (f.choices && f.choice_count)
        {
            psu_ui::field_heading(f.label);
            ImGui::Indent(6.f * scale);
            for (unsigned i = 0; i < f.choice_count; ++i)
            {
                if (i && (i % 4) != 0)
                    ImGui::SameLine();
                if (psu_mouse_widget::RadioButton(f.choices[i].label, (int64_t)value.u == f.choices[i].value) &&
                    (int64_t)value.u != f.choices[i].value)
                    set_field(catalog, f.id, Value::of((unsigned)f.choices[i].value), rt);
            }
            ImGui::Unindent(6.f * scale);
        }
        else
        {
            int x = (int)value.u;
            int hi = (int)(f.max_u > (uint64_t)INT32_MAX ? (uint64_t)INT32_MAX : f.max_u);
            if (psu_ui::slider_field(f.id, f.label, x, (int)f.min_i, hi, scale))
                set_field(catalog, f.id, Value::of((unsigned)x), rt);
        }
        break;
    }
    case Kind::Float:
    {
        float x = (float)value.f;
        if (psu_ui::slider_field(f.id, f.label, x, (float)f.min_f, (float)f.max_f, scale))
            set_field(catalog, f.id, Value::of((double)x), rt);
        break;
    }
    default:
        ImGui::TextColored(kAmber, "%s: unsupported control type", f.label);
        break;
    }
    ImGui::EndDisabled();
    ImGui::PopID();
}
inline void render_readout_row(const psu_debug::FieldDef& f, const psu_debug::Runtime& rt)
{
    using namespace psu_debug;
    ImGui::PushID(f.id);
    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::TextUnformatted(f.label);
    ImGui::TableNextColumn();
    const char* unavailable = field_unavailable_reason(f, rt);
    if (unavailable)
    {
        ImGui::PushStyleColor(ImGuiCol_Text, kAmber);
        ImGui::TextWrapped("%s", unavailable);
        ImGui::PopStyleColor();
        ImGui::PopID();
        return;
    }
    Value value;
    if (!read_field(f, rt, value))
    {
        ImGui::PushStyleColor(ImGuiCol_Text, kAmber);
        ImGui::TextUnformatted("unreadable");
        ImGui::PopStyleColor();
        ImGui::PopID();
        return;
    }
    if (f.kind == Kind::Bool)
    {
        ImGui::TextColored(value.b ? kGreen : kMuted, "%s", value.b ? "On" : "Off");
    }
    else if (f.kind == Kind::Text)
    {
        ImGui::PushStyleColor(ImGuiCol_Text, kValue);
        ImGui::TextWrapped("%s", value.text);
        ImGui::PopStyleColor();
    }
    else
    {
        char text[224];
        format_value(value, text, sizeof(text));
        ImGui::PushStyleColor(ImGuiCol_Text, kValue);
        ImGui::TextUnformatted(text);
        ImGui::PopStyleColor();
    }
    ImGui::PopID();
}
inline void render_section(const psu_debug::DebugCatalog& catalog, const psu_debug::WindowDef& window,
                           const psu_debug::SectionDef& section, psu_debug::Runtime& rt, float scale)
{
    /* Unavailable controls keep their state visible but disabled; one clear
       banner per section names the exact flags/capabilities they need. */
    const char* reasons[4] = {nullptr, nullptr, nullptr, nullptr};
    unsigned reason_count = 0;
    bool any_controls = false, any_readouts = false;
    for (std::size_t i = 0; i < catalog.field_count(); ++i)
    {
        const psu_debug::FieldDef* f = catalog.field_at(i);
        if (!f || !matches_section(*f, window.id, section.id))
            continue;
        if (is_control(*f))
        {
            any_controls = true;
            if (!psu_debug::field_available(*f, rt))
                add_reason(reasons, reason_count, psu_debug::field_unavailable_reason(*f, rt));
        }
        else
        {
            any_readouts = true;
        }
    }
    if (reason_count)
    {
        ImGui::PushStyleColor(ImGuiCol_Text, kAmber);
        ImGui::TextUnformatted("Some controls cannot act here:");
        for (unsigned i = 0; i < reason_count; ++i)
            ImGui::BulletText("%s", reasons[i]);
        ImGui::PopStyleColor();
        ImGui::Spacing();
    }
    for (std::size_t i = 0; i < catalog.field_count(); ++i)
    {
        const psu_debug::FieldDef* f = catalog.field_at(i);
        if (f && matches_section(*f, window.id, section.id) && is_control(*f))
            render_control(catalog, *f, rt, scale);
    }
    if (any_readouts)
    {
        if (any_controls)
            ImGui::SeparatorText("State");
        ImGui::PushID("state");
        if (ImGui::BeginTable("##values", 2,
                              ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_RowBg | ImGuiTableFlags_NoSavedSettings))
        {
            ImGui::TableSetupColumn("Field", ImGuiTableColumnFlags_WidthStretch, 0.58f);
            ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 0.42f);
            for (std::size_t i = 0; i < catalog.field_count(); ++i)
            {
                const psu_debug::FieldDef* f = catalog.field_at(i);
                if (f && matches_section(*f, window.id, section.id) && !is_control(*f))
                    render_readout_row(*f, rt);
            }
            ImGui::EndTable();
        }
        ImGui::PopID();
    }
}
} // namespace psu_debug_panel_detail

namespace psu_debug_panel_detail
{
inline void psu_debug_hud(const PsuDebugSnapshot* s, unsigned width, unsigned height, float scale)
{
    const float gap = 8.f * scale;
    const psu_prefs::WorkspaceAppearance appearance = psu_prefs::clamp_appearance(psu_prefs::current_appearance());
    ImGui::SetNextWindowPos(ImVec2(float(width) - 250.f * scale - gap, gap), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.84f * float(appearance.background_opacity) /
                                float(psu_prefs::kBackgroundOpacityDefault));
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs |
                                   ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove |
                                   ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoFocusOnAppearing;
    if (ImGui::Begin("PSU HUD###hud", nullptr, flags))
    {
        char value[96];
        const bool fps_live = psu_ui::fps_summary(s, value, sizeof(value));
        ImGui::TextColored(fps_live ? kGreen : kAmber, "%s", value);
        if (s->frequency && s->native_interval)
        {
            std::snprintf(value, sizeof(value), "Simulation %.2f Hz", double(s->frequency) / double(s->native_interval));
            ImGui::TextUnformatted(value);
        }
        else
        {
            ImGui::TextDisabled("Simulation unavailable");
        }
        std::snprintf(value, sizeof(value), "Resolution %u x %u", width, height);
        ImGui::TextUnformatted(value);
        ImGui::TextUnformatted(s->ready ? "Device ready" : "Device lost");
    }
    ImGui::End();
}
inline const char* const* debug_categories()
{
    static const char* const categories[] = {"System", "Graphics", "Game", "Scene", "UI", "Input", "Audio"};
    return categories;
}
inline bool category_has_tool(const psu_debug::DebugCatalog& catalog, const char* category)
{
    for (std::size_t i = 0; i < catalog.window_count(); ++i)
    {
        const psu_debug::WindowDef* w = catalog.window_at(i);
        if (w && std::strcmp(w->category, category) == 0)
            return true;
    }
    return false;
}
inline void draw_workspace_menu(psu_debug::WorkspaceState& ws, const psu_debug::DebugCatalog& catalog,
                                const PsuDebugSnapshot* s, unsigned width, unsigned height, float scale)
{
    if (!psu_ui::begin_toolbar())
        return;
    if (psu_debug_hit_sink)
    {
        ImGuiWindow* bar = ImGui::GetCurrentWindow();
        if (bar)
        {
            ImRect r(bar->Pos, ImVec2(bar->Pos.x + bar->Size.x, bar->Pos.y + bar->Size.y));
            psu_debug_record_rect(r, ImRect(ImVec2(0.f, 0.f), ImVec2(float(width), float(height))));
        }
    }
    const char* const* categories = debug_categories();
    for (unsigned c = 0; c < 7; ++c)
    {
        if (!category_has_tool(catalog, categories[c]))
            continue;
        if (ImGui::BeginMenu(categories[c]))
        {
            for (std::size_t i = 0; i < catalog.window_count() && i < psu_debug::WorkspaceState::kMax; ++i)
            {
                const psu_debug::WindowDef* w = catalog.window_at(i);
                if (!w || std::strcmp(w->category, categories[c]) != 0)
                    continue;
                bool visible = ws.tools[i].visible;
                if (psu_mouse_widget::MenuItem(w->title, nullptr, &visible))
                {
                    ws.tools[i].visible = visible;
                    ws.dirty = true;
                }
            }
            ImGui::EndMenu();
        }
    }
    if (ImGui::BeginMenu("Tools"))
    {
        bool any_tools = false;
        for (std::size_t i = 0; i < catalog.window_count() && i < psu_debug::WorkspaceState::kMax; ++i)
        {
            const psu_debug::WindowDef* w = catalog.window_at(i);
            if (!w || std::strcmp(w->category, "Tools") != 0)
                continue;
            any_tools = true;
            bool visible = ws.tools[i].visible;
            if (psu_mouse_widget::MenuItem(w->title, nullptr, &visible))
            {
                ws.tools[i].visible = visible;
                ws.dirty = true;
            }
        }
        if (any_tools)
            ImGui::Separator();
        if (psu_mouse_widget::MenuItem("Reset layout"))
            psu_debug::workspace_reset_layout(ws, catalog, float(width), float(height), scale);
        ImGui::Separator();
        if (psu_mouse_widget::MenuItem("Open all tools"))
        {
            for (std::size_t i = 0; i < catalog.window_count() && i < psu_debug::WorkspaceState::kMax; ++i)
                ws.tools[i].visible = true;
            ws.dirty = true;
        }
        if (psu_mouse_widget::MenuItem("Close all tools"))
        {
            for (std::size_t i = 0; i < catalog.window_count() && i < psu_debug::WorkspaceState::kMax; ++i)
                ws.tools[i].visible = false;
            ws.dirty = true;
        }
        ImGui::Separator();
        ImGui::TextDisabled("F10 cycle | F11 HUD | Esc hide");
        ImGui::EndMenu();
    }
    char fps[64];
    const bool fps_live = psu_ui::fps_summary(s, fps, sizeof(fps));
    psu_ui::toolbar_status_right(fps, fps_live ? kGreen : kAmber, 0.f);
    psu_ui::end_toolbar();
}
} // namespace psu_debug_panel_detail

inline bool (*psu_preview_buffer)(const PsuGraphicsBuffer&, unsigned, float, ImVec2) = nullptr;
/* Preview state is shared between the owning tab and its floating window. */
inline bool psu_ao_preview_open = false;
inline bool psu_bloom_preview_open = false;
inline unsigned psu_ao_view = 0;
inline int psu_ao_depth_range = 100;
inline unsigned psu_bloom_view = 0;
inline int psu_bloom_gain = 4;
inline void psu_view_combo(const char* label, unsigned& view, const char* const* items, int count, float scale)
{
    int current = int(view);
    ImGui::SetNextItemWidth(180 * scale);
    if (psu_mouse_widget::Combo(label, &current, items, count))
        view = unsigned(current);
}
/* Fills the available window area, preserving the source aspect ratio, so the
   preview resizes with its floating window. */
inline void psu_buffer_preview_fill(const PsuGraphicsBuffer& b, unsigned mode, float gain)
{
    if (!b.texture || !b.width || !b.height)
    {
        ImGui::TextDisabled("Buffer unavailable this frame");
        return;
    }
    ImGui::TextDisabled("Current frame: %u x %u", b.width, b.height);
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    if (avail.x < 1.f || avail.y < 1.f)
        return;
    float w = avail.x;
    float h = w * float(b.height) / float(b.width);
    if (h > avail.y)
    {
        h = avail.y;
        w = h * float(b.width) / float(b.height);
    }
    if (!psu_preview_buffer || !psu_preview_buffer(b, mode, gain, ImVec2(w, h)))
        ImGui::TextDisabled("Preview shader unavailable");
}
/* BL01d buffer inspection, one self-contained panel per owning tab. */
inline void psu_debug_ao_inspection(const PsuDebugSnapshot* s, float scale, bool writable)
{
    (void)s;
    (void)scale;
    ImGui::SeparatorText("Buffer inspection");
    ImGui::BeginDisabled(!writable);
    if (psu_mouse_widget::Button("Open preview..."))
        psu_ao_preview_open = true;
    ImGui::TextDisabled("AO visibility: white = unoccluded.");
    ImGui::TextDisabled("Geometry is the actual AO / soft particle input.");
    ImGui::EndDisabled();
}
inline void psu_debug_bloom_inspection(const PsuDebugSnapshot* s, float scale, bool writable)
{
    (void)scale;
    const PsuGraphicsLive& g = s->graphics;
    ImGui::SeparatorText("Buffer inspection");
    ImGui::BeginDisabled(!writable);
#if !PSU_BLOOM_OPTICAL
    ImGui::TextDisabled("Glow and bloom buffers require the optical bloom candidate build.");
#endif
    if (psu_mouse_widget::Button("Open preview..."))
        psu_bloom_preview_open = true;
    ImGui::Text("Glow copies %u / uses %u", g.glow_captures, g.glow_uses);
    ImGui::Text("Native bypass %u / %u", g.glow_bypass, g.glow_departures);
    ImGui::EndDisabled();
}
/* Floating, resizable render-target windows opened from the inspection tabs. */
inline void psu_debug_preview_windows(const PsuDebugSnapshot* s, float scale)
{
    const PsuGraphicsLive& g = s->graphics;
    if (psu_ao_preview_open)
    {
        static const char* const views[] = {"Raw AO", "Filtered AO", "View normals", "Eye depth", "Geometry coverage"};
        ImGui::SetNextWindowSize(ImVec2(520 * scale, 400 * scale), ImGuiCond_FirstUseEver);
        const bool open = ImGui::Begin("AO / geometry preview", &psu_ao_preview_open, ImGuiWindowFlags_NoSavedSettings);
        {
            ImGuiWindow* win = ImGui::GetCurrentWindowRead();
            if (psu_debug_hit_sink && win)
                psu_debug_record_rect(ImRect(win->Pos, ImVec2(win->Pos.x + win->Size.x, win->Pos.y + win->Size.y)),
                                      ImRect(ImVec2(0.f, 0.f), ImGui::GetIO().DisplaySize));
        }
        if (open)
        {
            psu_view_combo("Stage", psu_ao_view, views, 5, scale);
            if (psu_ao_view == 3)
            {
                ImGui::SetNextItemWidth(140 * scale);
                psu_mouse_widget::SliderInt("Depth range", &psu_ao_depth_range, 1, 500);
            }
            psu_buffer_preview_fill(
                g.buffers[psu_ao_view == 0 ? DB_AO_RAW : psu_ao_view == 1 ? DB_AO_FILTERED : DB_GEOMETRY],
                psu_ao_view == 0 ? 4 : psu_ao_view == 1 || psu_ao_view == 4 ? 1 : psu_ao_view == 2 ? 2 : 3,
                psu_ao_view == 3 ? float(psu_ao_depth_range) : 1.0f);
        }
        ImGui::End();
    }
    if (psu_bloom_preview_open)
    {
        static const char* const views[] = {"Glow RGB", "Glow alpha", "Glow RGB x alpha", "Shaped level", "Bloom result"};
        ImGui::SetNextWindowSize(ImVec2(520 * scale, 400 * scale), ImGuiCond_FirstUseEver);
        const bool open = ImGui::Begin("Glow / bloom preview", &psu_bloom_preview_open, ImGuiWindowFlags_NoSavedSettings);
        {
            ImGuiWindow* win = ImGui::GetCurrentWindowRead();
            if (psu_debug_hit_sink && win)
                psu_debug_record_rect(ImRect(win->Pos, ImVec2(win->Pos.x + win->Size.x, win->Pos.y + win->Size.y)),
                                      ImRect(ImVec2(0.f, 0.f), ImGui::GetIO().DisplaySize));
        }
        if (open)
        {
            psu_view_combo("Stage", psu_bloom_view, views, 5, scale);
            ImGui::SetNextItemWidth(125 * scale);
            psu_mouse_widget::SliderInt("Preview gain", &psu_bloom_gain, 1, 32);
            psu_buffer_preview_fill(
                g.buffers[psu_bloom_view == 3 ? DB_GLARE : psu_bloom_view == 4 ? DB_BLOOM : DB_GLOW],
                psu_bloom_view == 1 ? 1 : psu_bloom_view == 2 ? 5 : 0, float(psu_bloom_gain));
        }
        ImGui::End();
    }
}

/* Draws the HUD or the interactive developer workspace. In workspace mode
   tools are independent movable/resizable/closable windows selected from the
   menu bar; `hits` receives the full interactive surface for mouse capture. */
inline void psu_debug_panel(const PsuDebugSnapshot* s, unsigned width, unsigned height, unsigned format, float scale,
                            PsuDebugCommand* command = nullptr, bool interactive = false, PsuHitMap* hits = nullptr,
                            psu_debug::SafeMemory* memory = nullptr, const psu_debug::SocketInfo* socket = nullptr,
                            psu_debug::WorkspaceState* workspace = nullptr)
{
    (void)format;
    auto* previous_sink = psu_debug_hit_sink;
    if (hits)
        psu_hit_clear(hits);
    psu_debug_hit_sink = nullptr;
    if (!s || s->debug_mode == 0)
    {
        psu_debug_hit_sink = previous_sink;
        return;
    }
    const psu_debug::DebugCatalog& catalog = psu_debug::default_catalog();
    if (s->debug_mode & PSU_DEBUG_MODE_HUD)
        psu_debug_panel_detail::psu_debug_hud(s, width, height, scale);
    if (!(s->debug_mode & PSU_DEBUG_MODE_WORKSPACE))
    {
        psu_debug_hit_sink = previous_sink;
        return;
    }
    psu_debug::WorkspaceState fallback;
    if (!workspace)
        workspace = &fallback;
    if (!workspace->initialized)
        psu_debug::workspace_reset_layout(*workspace, catalog, float(width), float(height), scale);
    psu_debug::Runtime rt;
    rt.snapshot = s;
    rt.command = command;
    rt.memory = memory;
    rt.socket = socket;
    rt.executable = s->executable;
    rt.writable = interactive && command != nullptr;
    psu_debug_hit_sink = hits;
    if (interactive)
        psu_debug_panel_detail::draw_workspace_menu(*workspace, catalog, s, width, height, scale);
    const float gap = 6.f * scale;
    for (std::size_t w = 0; w < catalog.window_count() && w < psu_debug::WorkspaceState::kMax; ++w)
    {
        const psu_debug::WindowDef* window = catalog.window_at(w);
        psu_debug::WorkspaceToolState& ts = workspace->tools[w];
        if (!window || !ts.visible)
            continue;
        const float old_x = ts.x, old_y = ts.y, old_w = ts.w, old_h = ts.h;
        const bool old_collapsed = ts.collapsed;
        psu_debug::workspace_clamp(*workspace, (unsigned)w, float(width), float(height), scale);
        const bool clamped = ts.x != old_x || ts.y != old_y || ts.w != old_w || ts.h != old_h;
        if (clamped)
            workspace->dirty = true;
        char name[160];
        std::snprintf(name, sizeof(name), "%s###%s", window->title, window->id);
        if (!ts.applied || clamped)
        {
            ImGui::SetNextWindowPos(ImVec2(ts.x, ts.y), ImGuiCond_Always);
            ImGui::SetNextWindowSize(ImVec2(ts.w, ts.h), ImGuiCond_Always);
            ImGui::SetNextWindowCollapsed(ts.collapsed, ImGuiCond_Always);
        }
        ImGui::SetNextWindowSizeConstraints(ImVec2(260.f * scale, 140.f * scale),
                                            ImVec2(ImMax(260.f * scale, float(width) - 2.f * gap),
                                                   ImMax(140.f * scale, float(height) - 2.f * gap)));
        const ImGuiWindowFlags flags = psu_ui::tool_window_flags(interactive);
        bool open = ts.visible;
        ImGui::PushID(window->id);
        const bool expanded = ImGui::Begin(name, &open, flags);
        ImGuiWindow* win = ImGui::GetCurrentWindowRead();
        if (psu_debug_hit_sink && win)
        {
            /* Cover the whole visible window, including title bar, resize
               grip and empty body space, so pointer capture owns it. */
            ImRect full(win->Pos, ImVec2(win->Pos.x + win->Size.x, win->Pos.y + win->Size.y));
            psu_debug_record_rect(full, ImRect(ImVec2(0.f, 0.f), ImVec2(float(width), float(height))));
        }
        ts.applied = true;
        if (win)
        {
            const ImVec2 pos = win->Pos;
            /* SizeFull keeps the expanded size across collapse so restoring
               a saved layout does not shrink a collapsed tool. */
            const ImVec2 size = win->SizeFull;
            const bool collapsed = win->Collapsed;
            if (std::fabs(pos.x - ts.x) > 0.5f || std::fabs(pos.y - ts.y) > 0.5f ||
                std::fabs(size.x - ts.w) > 0.5f || std::fabs(size.y - ts.h) > 0.5f || collapsed != old_collapsed)
            {
                ts.x = pos.x;
                ts.y = pos.y;
                ts.w = size.x;
                ts.h = size.y;
                ts.collapsed = collapsed;
                workspace->dirty = true;
            }
        }
        if (expanded)
        {
            psu_debug_scrollbars();
            const float footer_height = psu_ui::tool_footer_height();
            ImGui::PushID("tabs");
            psu_ui::PinnedTabBar tabs("##tabs");
            if (tabs)
            {
                for (std::size_t sec = 0; sec < catalog.section_count(); ++sec)
                {
                    const psu_debug::SectionDef* section = catalog.section_at(sec);
                    if (!section || std::strcmp(section->window, window->id) != 0)
                        continue;
                    ImGui::PushID(section->id);
                    {
                        psu_ui::PinnedTabPage page(section->title, footer_height);
                        if (page)
                        {
                            if (const char* hint = psu_debug_panel_detail::window_hint(window->id); hint && *hint)
                                psu_ui::caption(hint);
                            psu_debug_panel_detail::render_section(catalog, *window, *section, rt, scale);
                            if (std::strcmp(window->id, "graphics") == 0)
                            {
                                if (std::strcmp(section->id, "ao") == 0)
                                    psu_debug_ao_inspection(s, scale, rt.writable);
                                else if (std::strcmp(section->id, "bloom") == 0)
                                    psu_debug_bloom_inspection(s, scale, rt.writable);
                            }
                        }
                    }
                    ImGui::PopID();
                }
            }
            ImGui::PopID();
            char footer[160];
            std::snprintf(footer, sizeof(footer),
                          "Window %u/%u | F10 workspace/HUD | F11 HUD | Esc hide | Shift+F10 size",
                          (unsigned)w + 1u, (unsigned)catalog.window_count());
            psu_ui::tool_footer(footer);
        }
        ImGui::End();
        ImGui::PopID();
        if (!open)
        {
            ts.visible = false;
            workspace->dirty = true;
        }
    }
    psu_debug_preview_windows(s, scale);
    /* ImGui draws combo lists and other menus in separate popup windows.
       Record the open popup so pointer capture covers the list items, not just
       the widget that opened it. */
    if (psu_debug_hit_sink)
    {
        ImGuiContext& ctx = *ImGui::GetCurrentContext();
        if (ctx.OpenPopupStack.Size)
        {
            ImGuiWindow* popup = ctx.OpenPopupStack[ctx.OpenPopupStack.Size - 1].Window;
            if (popup && popup->Active)
                psu_debug_record_rect(ImRect(popup->Pos, ImVec2(popup->Pos.x + popup->Size.x, popup->Pos.y + popup->Size.y)),
                                      popup->OuterRectClipped);
        }
    }
    psu_debug_hit_sink = previous_sink;
}
