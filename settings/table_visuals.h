#pragma once
#include "imgui.h"
#include <algorithm>

namespace psuset
{
// Draw semantic markers after the native Selectable, within its cell.
// The text and markers never own input or alter the row's hit rectangle.
inline void binding_marker(ImVec2 center, float size, ImU32 color, bool warning)
{
    auto* dl = ImGui::GetWindowDrawList();
    if (warning)
    {
        const float r = size * .45f, stroke = std::max(1.f, size * .095f);
        dl->AddTriangle({center.x, center.y - r}, {center.x - r, center.y + r}, {center.x + r, center.y + r}, color,
                        stroke);
        dl->AddLine({center.x, center.y - r * .35f}, {center.x, center.y + r * .28f}, color, stroke);
        dl->AddCircleFilled({center.x, center.y + r * .65f}, stroke * .48f, color);
    }
    else
    {
        // Match the existing asterisk used by the modified-field legend.
        const float r = size * .25f, stroke = std::max(1.f, size * .09f);
        dl->AddLine({center.x, center.y - r}, {center.x, center.y + r}, color, stroke);
        dl->AddLine({center.x - r * .866f, center.y - r * .5f}, {center.x + r * .866f, center.y + r * .5f}, color,
                    stroke);
        dl->AddLine({center.x - r * .866f, center.y + r * .5f}, {center.x + r * .866f, center.y - r * .5f}, color,
                    stroke);
    }
}
inline float marker_space(float size, float gap, bool modified, bool conflict)
{
    return float(unsigned(modified) + unsigned(conflict)) * (size + gap);
}
inline bool review_category_start(size_t index, bool same_as_previous)
{
    return index == 0 || !same_as_previous;
}
} // namespace psuset
