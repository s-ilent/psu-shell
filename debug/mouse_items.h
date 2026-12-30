#pragma once
#include "imgui.h"
#include "imgui_internal.h"
#include "../core/debug_pointer.h"
// The panel records only real, visible, enabled controls and tabs here.
// Window chrome, empty window space and menu chrome are recorded explicitly
// by the panel; WantCaptureMouse alone includes empty window space.
inline PsuHitMap* psu_debug_hit_sink = nullptr;
inline void psu_debug_record_rect(ImRect r, ImRect clip)
{
    if (!psu_debug_hit_sink)
        return;
    r.ClipWith(clip);
    psu_hit_add(psu_debug_hit_sink, {r.Min.x, r.Min.y, r.Max.x, r.Max.y});
}
inline bool psu_debug_item(bool result, bool frame_only = false)
{
    if (psu_debug_hit_sink && ImGui::GetItemID() && ImGui::IsItemVisible() &&
        !(ImGui::GetItemFlags() & ImGuiItemFlags_Disabled))
    {
        const auto& item = ImGui::GetCurrentContext()->LastItemData;
        psu_debug_record_rect(frame_only ? item.NavRect : item.Rect, ImGui::GetCurrentWindowRead()->ClipRect);
    }
    return result;
}
inline void psu_debug_scrollbars()
{
    auto* w = ImGui::GetCurrentWindowRead();
    if (w->ScrollbarY)
        psu_debug_record_rect(ImGui::GetWindowScrollbarRect(w, ImGuiAxis_Y), w->OuterRectClipped);
    if (w->ScrollbarX)
        psu_debug_record_rect(ImGui::GetWindowScrollbarRect(w, ImGuiAxis_X), w->OuterRectClipped);
}
namespace psu_mouse_widget
{
template <class... A> bool RadioButton(A... a)
{
    return psu_debug_item(ImGui::RadioButton(a...));
}
template <class... A> bool Checkbox(A... a)
{
    return psu_debug_item(ImGui::Checkbox(a...));
}
template <class... A> bool Button(A... a)
{
    return psu_debug_item(ImGui::Button(a...));
}
template <class... A> bool SliderInt(A... a)
{
    return psu_debug_item(ImGui::SliderInt(a...), true);
}
template <class... A> bool SliderFloat(A... a)
{
    return psu_debug_item(ImGui::SliderFloat(a...), true);
}
template <class... A> bool Combo(A... a)
{
    return psu_debug_item(ImGui::Combo(a...));
}
template <class... A> bool CollapsingHeader(A... a)
{
    return psu_debug_item(ImGui::CollapsingHeader(a...));
}
inline bool MenuItem(const char* label, const char* shortcut = nullptr, bool* selected = nullptr,
                     bool enabled = true)
{
    return psu_debug_item(ImGui::MenuItem(label, shortcut, selected, enabled));
}
inline bool BeginTabItem(const char* label, bool* p_open = nullptr, ImGuiTabItemFlags flags = 0)
{
    bool selected = ImGui::BeginTabItem(label, p_open, flags);
    psu_debug_item(selected);
#ifdef IMGUI_ENABLE_TEST_ENGINE
    if (ImGui::GetCurrentContext()->TestEngineHookItems)
        ImGuiTestEngineHook_ItemInfo(ImGui::GetCurrentContext(), ImGui::GetItemID(), label, 0);
#endif
    return selected;
}
} // namespace psu_mouse_widget
