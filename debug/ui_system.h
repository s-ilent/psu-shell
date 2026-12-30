#pragma once
/* Shared Developer Workspace UI entry points. Tools, tabs and fields use this
   layer instead of hand-rolling toolbar/tab/field layout. Mirrors the relevant
   ShaderWall patterns (ui_workspace.h page chrome + scrolling content,
   right-aligned version slot, ui_imgui.h stacked field form and caption) while
   staying on the vendored ImGui subset available here. */
#include "imgui.h"
#include "mouse_items.h"
#include "debug_api.h"
#include "../third_party/shaderwall-ui/ui_layout.h"
#include <cstdio>
#include <cstring>
#include <type_traits>

namespace psu_ui
{
/* ShaderWall's form layout owns the label/field split; tool windows are narrow
   floating instruments, so their fields always stack the description above the
   editor. Keep the shared vocabulary so a future width policy changes here
   instead of at every call site. */
inline swui::FormLayout stacked_field_layout(float available, float widest, float scale)
{
    swui::Metrics metrics = swui::metrics();
    swui::FormLayout layout = swui::form_layout(available, widest, scale, metrics);
    layout.stacked = true;
    layout.label = available;
    layout.field = available;
    return layout;
}
inline void caption(const char* text)
{
    if (!text || !*text)
        return;
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    ImGui::TextWrapped("%s", text);
    ImGui::PopStyleColor();
}
inline void field_heading(const char* text)
{
    ImGui::TextWrapped("%s", text && *text ? text : "");
}
#ifdef IMGUI_ENABLE_TEST_ENGINE
/* Host-test observation point for wrapped field descriptions; compiled out of
   production builds. */
inline void (*psu_debug_description_observer)(const char* id, const ImVec2& min, const ImVec2& max,
                                              const ImVec2& window_min, const ImVec2& window_max) = nullptr;
#endif
inline void field_description(const char* id, const char* text, float scale)
{
    const float available = ImGui::GetContentRegionAvail().x;
    const swui::FormLayout layout =
        stacked_field_layout(available, ImGui::CalcTextSize(text, nullptr, false).x, scale);
    const float wrap = layout.label > 1.f ? layout.label : 1.f;
    const ImVec2 window_min = ImGui::GetWindowPos();
    const ImVec2 window_max = ImVec2(window_min.x + ImGui::GetWindowSize().x,
                                     window_min.y + ImGui::GetWindowSize().y);
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 size = ImGui::CalcTextSize(text, nullptr, false, wrap);
    field_heading(text);
#ifdef IMGUI_ENABLE_TEST_ENGINE
    if (psu_debug_description_observer)
        psu_debug_description_observer(id, origin, ImVec2(origin.x + size.x, origin.y + size.y), window_min,
                                       window_max);
#endif
}
template <class T>
inline bool slider_field(const char* id, const char* description, T& value, T low, T high, float scale)
{
    field_description(id, description, scale);
    const swui::FormLayout layout =
        stacked_field_layout(ImGui::GetContentRegionAvail().x, ImGui::GetContentRegionAvail().x, scale);
    char label[96];
    std::snprintf(label, sizeof(label), "##%s", id ? id : "");
    ImGui::SetNextItemWidth(layout.field);
    if constexpr (std::is_same<T, float>::value)
        return psu_mouse_widget::SliderFloat(label, &value, low, high);
    else
        return psu_mouse_widget::SliderInt(label, &value, (int)low, (int)high);
}
/* Toolbar shell and right-aligned status slot, matching ShaderWall's versionX
   placement (ui_workspace.h) on the window content max instead of cursor math
   at each call site. */
inline bool begin_toolbar() { return ImGui::BeginMainMenuBar(); }
inline void end_toolbar() { ImGui::EndMainMenuBar(); }
inline bool fps_summary(const PsuDebugSnapshot* s, char* out, std::size_t capacity)
{
    if (!out || capacity == 0)
        return false;
    if (s && s->present_sample_elapsed && s->present_sample_frequency)
    {
        const double fps = double(s->present_sample_successes) * double(s->present_sample_frequency) /
                           double(s->present_sample_elapsed);
        const double ms = fps > 0.0 ? 1000.0 / fps : 0.0;
        std::snprintf(out, capacity, "%.1f FPS  %.2f ms", fps, ms);
        return true;
    }
    std::snprintf(out, capacity, "FPS --");
    return false;
}
inline void toolbar_status_right(const char* text, const ImVec4& color, float spacing)
{
    if (!text || !*text)
        return;
    const float content_right = ImGui::GetWindowContentRegionMax().x;
    float x = content_right - ImGui::CalcTextSize(text).x;
    const float minimum = ImGui::GetCursorPosX() + ImGui::GetStyle().ItemSpacing.x * 2.f;
    if (x < minimum)
        x = minimum;
    ImGui::SameLine(x + spacing);
    ImGui::TextColored(color, "%s", text);
}
/* Tool windows keep their chrome pinned; only the tab page scrolls. */
inline ImGuiWindowFlags tool_window_flags(bool interactive)
{
    return (interactive ? 0 : ImGuiWindowFlags_NoInputs) | ImGuiWindowFlags_NoSavedSettings |
           ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
}
inline float tool_footer_height()
{
    return ImGui::GetTextLineHeightWithSpacing() + ImGui::GetStyle().ItemSpacing.y * 2.f + 1.f;
}
struct PinnedTabBar
{
    bool open;
    explicit PinnedTabBar(const char* id) : open(ImGui::BeginTabBar(id, ImGuiTabBarFlags_FittingPolicyScroll)) {}
    ~PinnedTabBar()
    {
        if (open)
            ImGui::EndTabBar();
    }
    explicit operator bool() const { return open; }
};
struct PinnedTabPage
{
    bool tab_open;
    bool child_open;
    PinnedTabPage(const char* title, float footer_height)
        : tab_open(psu_mouse_widget::BeginTabItem(title, nullptr, 0)), child_open(false)
    {
        if (!tab_open)
            return;
        float height = ImGui::GetContentRegionAvail().y - footer_height;
        if (height < 1.f)
            height = 1.f;
        child_open = ImGui::BeginChild("##content", ImVec2(0.f, height), false, ImGuiWindowFlags_NoSavedSettings);
    }
    ~PinnedTabPage()
    {
        if (!tab_open)
            return;
        if (child_open)
            ImGui::EndChild();
        ImGui::EndTabItem();
    }
    explicit operator bool() const { return tab_open && child_open; }
};
inline void tool_footer(const char* text)
{
    ImGui::Separator();
    ImGui::TextDisabled("%s", text);
}
} // namespace psu_ui
