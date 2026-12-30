#pragma once
#include "imgui.h"
#include <algorithm>
#include <cmath>

namespace psuset
{
// A compact per-setting reset, not a refresh of external state.
inline float default_button_width()
{
    return ImGui::GetFrameHeight();
}
inline bool default_button(bool unset, const char* help)
{
    const float h = default_button_width();
    if (unset)
    {
        ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_FrameBg));
        ImGui::PushStyleColor(ImGuiCol_Border, ImGui::GetStyleColorVec4(ImGuiCol_CheckMark));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.f);
    }
    const bool clicked = ImGui::Button("##unset", ImVec2(h, h));
    if (unset)
    {
        ImGui::PopStyleVar();
        ImGui::PopStyleColor(2);
    }
    const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    const ImVec2 c((a.x + b.x) * .5f, (a.y + b.y) * .5f);
    const float r = h * .25f;
    const auto color = ImGui::GetColorU32(ImGuiCol_Text);
    auto* dl = ImGui::GetWindowDrawList();
    dl->PathArcTo(c, r, -1.1f, 4.6f, 24);
    dl->PathStroke(color, 0, std::max(1.f, h * .065f));
    const float x = c.x + r * std::cos(4.6f), y = c.y + r * std::sin(4.6f);
    dl->AddTriangleFilled({x + r * .36f, y}, {x - r * .28f, y - r * .29f}, {x - r * .28f, y + r * .35f}, color);
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal))
        ImGui::SetTooltip("%s", help);
    return clicked;
}
} // namespace psuset
