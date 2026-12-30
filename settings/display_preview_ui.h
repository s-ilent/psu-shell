#pragma once
#include "display_preview.h"
#include "workspace_theme.h"
#include <string>

namespace psuset
{
inline void draw_display_preview(unsigned w, unsigned h, unsigned percent, bool enabled)
{
    if (!w || !h)
    {
        ImGui::TextDisabled("Preview unavailable for this resolution.");
        return;
    }
    const float avail = ImGui::GetContentRegionAvail().x;
    const auto size = fit_preview(w, h, std::min(avail, swui::dp(480)), swui::dp(180));
    if (size.width < 1 || size.height < 1)
        return;
    const auto start = ImGui::GetCursorScreenPos();
    const ImVec2 a{start.x + (avail - size.width) * .5f, start.y};
    const ImVec2 b{a.x + size.width, a.y + size.height};
    auto* dl = ImGui::GetWindowDrawList();
    const auto border = ImGui::GetColorU32(ImGuiCol_Border);
    const auto accent = ImGui::GetColorU32(swtheme::color(theme::cyan));
    const auto green = ImGui::GetColorU32(swtheme::color(theme::palette.accent));
    dl->AddRectFilled(a, b, ImGui::GetColorU32(ImGuiCol_FrameBg));
    dl->PushClipRect(a, b, true);
    const float s = preview_hud_scale(w, h, percent, enabled) * size.width / w;
    auto rect = [&](float x, float y, float width, float height, ImU32 color)
    {
        const ImVec2 p{a.x + x, a.y + y};
        dl->AddRect(p, {p.x + width, p.y + height}, color);
    };
    // Anchored schematic HUD: status, radar, palette. No game art or claim
    // that these boxes reproduce the actual native widgets pixel-for-pixel.
    rect(16*s, 16*s, 260*s, 62*s, green);
    rect(28*s, 30*s, 205*s, 10*s, green);
    rect(28*s, 49*s, 145*s, 8*s, accent);
    const ImVec2 radar{b.x - 90*s, a.y + 90*s};
    dl->AddCircle(radar, 70*s, accent, 40);
    dl->AddLine({radar.x-55*s, radar.y}, {radar.x+55*s, radar.y}, border);
    dl->AddLine({radar.x, radar.y-55*s}, {radar.x, radar.y+55*s}, border);
    for (int i = 0; i < 4; ++i)
        rect(size.width - (16 + (4-i)*64)*s, size.height - 80*s, 58*s, 64*s, accent);
    dl->PopClipRect();
    dl->AddRect(a, b, border);
    ImGui::Dummy({avail, size.height});
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("Schematic HUD anchors and relative size; not an in-game capture.");
    const auto gcd = std::gcd(w, h);
    ImGui::TextDisabled("%u x %u (%u:%u) - %s", w, h, w/gcd, h/gcd,
                        preview_scale_active(w,h,enabled) ? "UI scaling active" : "Native UI layout");
}
inline void draw_fov_preview(unsigned percent)
{
    const float width = std::max(1.f, ImGui::GetContentRegionAvail().x);
    const float height = swui::dp(76);
    const auto a = ImGui::GetCursorScreenPos();
    const ImVec2 center{a.x + width*.5f, a.y + height - swui::dp(7)};
    const float r = std::min(width*.42f, height-swui::dp(11));
    const float half = example_vertical_fov(percent)*.00872664626f;
    auto point = [&](float angle) { return ImVec2{center.x + std::sin(angle)*r, center.y - std::cos(angle)*r}; };
    auto* dl = ImGui::GetWindowDrawList();
    const auto edge = ImGui::GetColorU32(ImGuiCol_TextDisabled);
    const auto accent = ImGui::GetColorU32(swtheme::color(theme::cyan));
    dl->AddTriangleFilled(center, point(-half), point(half), ImGui::GetColorU32(ImGuiCol_Header));
    dl->AddLine(center, point(-.5235987756f), edge);
    dl->AddLine(center, point(.5235987756f), edge);
    dl->AddLine(center, point(-half), accent);
    dl->AddLine(center, point(half), accent);
    dl->AddCircleFilled(center, swui::dp(3), accent);
    ImGui::Dummy({width,height});
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("Example vertical field of view: %.0f degrees from a 60-degree reference. Actual camera angles vary.", example_vertical_fov(percent));
    ImGui::TextDisabled("Example vertical FOV: %.0f degrees (native example: 60)", example_vertical_fov(percent));
}
} // namespace psuset
