#pragma once
#include "imgui.h"
#include "misc/cpp/imgui_stdlib.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace psuset
{
struct SegmentLayout
{
    bool horizontal, reset_beside;
    float segment_width;
};
// Fill the available value column. Only reserve space for an actual reset.
inline SegmentLayout segment_geometry(float width, float minimum, size_t count, float gap, float reset, bool show_reset)
{
    width = std::max(1.f, width);
    const float n = float(std::max<size_t>(1, count));
    const bool beside = show_reset && width >= minimum * n + gap + reset;
    const float group = beside ? width - gap - reset : width;
    const bool horizontal = group >= minimum * n;
    return {horizontal, beside, horizontal ? std::max(1.f, std::floor(group / n)) : width};
}
struct SearchLayout
{
    float input;
    bool inline_filter, inline_clear;
};
inline SearchLayout search_geometry(float width, float clear, float filter, float gap, float minimum)
{
    width = std::max(1.f, width);
    if (width >= minimum + clear + filter + 2 * gap)
        return {width - clear - filter - 2 * gap, true, true};
    if (width >= minimum + clear + gap)
        return {width - clear - gap, false, true};
    return {width, false, false};
}
// Return true for any user edit, including Clear and filter changes.
inline bool draw_search_controls(std::string& query, bool& modified_only, bool focus = false)
{
    const auto& st = ImGui::GetStyle();
    const float scale = st.FontScaleMain * st.FontScaleDpi;
    const float clear = ImGui::CalcTextSize("Clear").x + 2 * st.FramePadding.x;
    const float filter = ImGui::GetFrameHeight() + st.ItemInnerSpacing.x + ImGui::CalcTextSize("Changed only").x;
    const auto l = search_geometry(ImGui::GetContentRegionAvail().x, clear, filter, st.ItemSpacing.x, 140.f * scale);
    if (focus)
        ImGui::SetKeyboardFocusHere();
    ImGui::SetNextItemWidth(l.input);
    bool changed = ImGui::InputTextWithHint("##search-settings", "Search settings (Ctrl+F)", &query);
    if (l.inline_clear)
        ImGui::SameLine();
    if (ImGui::Button("Clear"))
    {
        changed |= !query.empty() || modified_only;
        query.clear();
        modified_only = false;
    }
    if (l.inline_filter)
        ImGui::SameLine();
    else if (!l.inline_clear && ImGui::GetContentRegionAvail().x >= clear + filter + st.ItemSpacing.x)
        ImGui::SameLine();
    changed = ImGui::Checkbox("Changed only", &modified_only) || changed;
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal))
        ImGui::SetTooltip("Show only settings changed since the last save.");
    return changed;
}
} // namespace psuset
