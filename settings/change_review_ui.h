#pragma once
#include "imgui.h"
#include "table_visuals.h"
#include <string>
#include <optional>
#include <vector>

namespace psuset
{
struct ReviewRow
{
    std::string category, setting, detail, before, after;
    bool can_jump = false;
};
// Review actions are available only in the pending-save dialog.
// Wrap cell text: long binding names/profile names must never be clipped
// or force horizontal scrolling in a narrow settings window.
struct ReviewAction
{
    size_t row;
    bool restore;
};
inline std::optional<ReviewAction> draw_review_table(const std::vector<ReviewRow>& rows, float height,
                                                     bool actions = false)
{
    std::optional<ReviewAction> action;
    if (rows.empty())
    {
        ImGui::TextUnformatted("No changes.");
        return action;
    }
    if (ImGui::BeginTable("##change-review", 3,
                          ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_ScrollY |
                              ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersOuter,
                          ImVec2(0, height)))
    {
        ImGui::TableSetupColumn("Setting", ImGuiTableColumnFlags_WidthStretch, 1.5f);
        ImGui::TableSetupColumn("Before", ImGuiTableColumnFlags_WidthStretch, 1.f);
        ImGui::TableSetupColumn("After", ImGuiTableColumnFlags_WidthStretch, 1.f);
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableHeadersRow();
        for (size_t i = 0; i < rows.size(); ++i)
        {
            const auto& row = rows[i];
            ImGui::PushID(int(i));
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            if (review_category_start(i, i > 0 && row.category == rows[i - 1].category))
            {
                ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                ImGui::TextWrapped("%s", row.category.c_str());
                ImGui::PopStyleColor();
            }
            ImGui::TextWrapped("%s", row.setting.c_str());
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal))
            {
                ImGui::BeginTooltip();
                ImGui::TextUnformatted(row.category.c_str());
                if (!row.detail.empty())
                    ImGui::TextUnformatted(row.detail.c_str());
                ImGui::EndTooltip();
            }
            if (actions)
            {
                const auto& st = ImGui::GetStyle();
                const float available = ImGui::GetContentRegionAvail().x;
                const float restore = ImGui::CalcTextSize("Restore").x + 2 * st.FramePadding.x;
                const float jump = ImGui::CalcTextSize("Go to").x + 2 * st.FramePadding.x;
                if (ImGui::SmallButton("Restore"))
                    action = ReviewAction{i, true};
                if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal))
                    ImGui::SetTooltip("Restore the saved setting or group.");
                if (row.can_jump)
                {
                    if (available >= restore + jump + st.ItemSpacing.x)
                        ImGui::SameLine();
                    if (ImGui::SmallButton("Go to"))
                        action = ReviewAction{i, false};
                    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal))
                        ImGui::SetTooltip("Go to setting");
                }
            }
            ImGui::TableSetColumnIndex(1);
            ImGui::TextWrapped("%s", row.before.c_str());
            ImGui::TableSetColumnIndex(2);
            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_CheckMark));
            ImGui::TextWrapped("%s", row.after.c_str());
            ImGui::PopStyleColor();
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    return action;
}
} // namespace psuset
