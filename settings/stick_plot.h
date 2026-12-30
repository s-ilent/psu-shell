#pragma once
#include "imgui.h"
#include <algorithm>
#include <cmath>

namespace psupad
{
// The game supplies both normalized raw and processed positions. This is
// presentation only: never apply a second dead zone or invert either vector.
struct StickPlot
{
    float raw_x, raw_y, x, y;
    unsigned dead;
    bool radial;
};
inline ImVec2 stick_point(ImVec2 center, float radius, float x, float y)
{
    return {center.x + radius * std::clamp(x, -1.f, 1.f), center.y + radius * std::clamp(y, -1.f, 1.f)};
}
inline void draw_stick_plot(const char* title, const StickPlot& p, float width, float dpi)
{
    ImGui::BeginGroup();
    ImGui::TextUnformatted(title);
    const float side = std::min(width, 160.f * dpi);
    const auto pos = ImGui::GetCursorScreenPos();
    const ImVec2 center{pos.x + side * .5f, pos.y + side * .5f};
    const float radius = std::max(0.f, side * .5f - 8.f * dpi);
    auto* dl = ImGui::GetWindowDrawList();
    const auto edge = ImGui::GetColorU32(ImGuiCol_Border);
    const auto fill = ImGui::GetColorU32(ImGuiCol_FrameBg);
    const auto raw = ImGui::GetColorU32(ImGuiCol_Text);
    const auto processed = ImGui::GetColorU32(ImGuiCol_SliderGrabActive);
    const auto dead_color = ImGui::GetColorU32(ImGuiCol_Header);
    const ImVec2 low = stick_point(center, radius, -1, -1), high = stick_point(center, radius, 1, 1);
    dl->AddRectFilled(low, high, fill);
    dl->AddRect(low, high, edge);
    dl->AddCircle(center, radius, edge, 64);
    const float dead = radius * std::min(p.dead, 100u) * .01f;
    if (dead > 0)
    {
        if (p.radial)
        {
            dl->AddCircleFilled(center, dead, dead_color, 48);
            dl->AddCircle(center, dead, edge, 48);
        }
        else
        {
            const ImVec2 a{center.x - dead, center.y - dead}, b{center.x + dead, center.y + dead};
            dl->AddRectFilled(a, b, dead_color);
            dl->AddRect(a, b, edge);
        }
    }
    dl->AddLine({low.x, center.y}, {high.x, center.y}, edge);
    dl->AddLine({center.x, low.y}, {center.x, high.y}, edge);
    const auto rp = stick_point(center, radius, p.raw_x, p.raw_y), pp = stick_point(center, radius, p.x, p.y);
    dl->AddLine(center, pp, processed, std::max(1.f, 1.5f * dpi));
    dl->AddCircle(rp, 5.f * dpi, raw, 24, std::max(1.f, 1.5f * dpi));
    dl->AddCircleFilled(pp, 3.f * dpi, processed, 24);
    ImGui::Dummy({side, side});
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("Raw: %+.2f, %+.2f\nOutput: %+.2f, %+.2f\nDead zone: %u%%", p.raw_x, p.raw_y, p.x, p.y,
                          p.dead);
    ImGui::Text("Dead zone: %u%%", p.dead);
    ImGui::EndGroup();
}
inline void draw_stick_plots(const StickPlot& move, const StickPlot& camera, float dpi)
{
    const float width = ImGui::GetContentRegionAvail().x, gap = ImGui::GetStyle().ItemSpacing.x;
    const bool beside = width >= 2 * 180.f * dpi + gap;
    const float column = beside ? (width - gap) * .5f : width;
    draw_stick_plot("Movement stick", move, column, dpi);
    if (beside)
        ImGui::SameLine(0, gap + std::max(0.f, column - ImGui::GetItemRectSize().x));
    draw_stick_plot("Camera stick", camera, column, dpi);
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    ImGui::TextWrapped("Ring: input  ·  Dot: output  ·  Shaded: dead zone");
    ImGui::PopStyleColor();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal))
        ImGui::SetTooltip("Hover either plot for exact input and output values.");
}
} // namespace psupad
