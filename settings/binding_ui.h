#pragma once
#include "field_ui.h"
#include "binding_conflicts.h"
#include "table_visuals.h"

namespace psuset
{
// Both controller backends and keyboard use the same table and editor.
inline std::vector<size_t> binding_indices(const std::vector<Field>& fields, std::string_view source, bool modern)
{
    std::vector<size_t> rows;
    for (size_t i = 0; i < fields.size(); ++i)
        if (modern ? fields[i].section == "Controller" : fields[i].page == source)
            rows.push_back(i);
    return rows;
}
// Runtime action order, excluding analogue tuning and per-device profile rows.
inline std::vector<size_t> modern_action_indices(const std::vector<Field>& fields)
{
    std::vector<size_t> rows;
    for (unsigned a = 0; a < CA_ACTIONS; ++a)
    {
        for (size_t i = 0; i < fields.size(); ++i)
            if (fields[i].section == "Controller" && fields[i].key == profile_schema::ca_profile_keys[a])
            {
                rows.push_back(i);
                break;
            }
    }
    return rows;
}
// Double-click starts listening; a single click selects for manual editing.
// Reset is isolated in its own column and cannot arm a listener.
inline bool draw_binding_editor(const std::vector<Field>& fields, std::vector<Value>& values,
                                const std::vector<size_t>& rows, int& selection, int listening = -1, int jump = -1,
                                const std::vector<Value>* saved = nullptr, const std::vector<bool>* modified = nullptr)
{
    if (rows.empty())
        return false;
    bool activated = false;
    const auto conflicts = binding_conflicts(fields, values, rows);
    auto changed = [&](size_t i)
    { return modified ? (*modified)[i] : saved && i < saved->size() && (*saved)[i] != values[i]; };
    if (jump >= 0 && std::find(rows.begin(), rows.end(), size_t(jump)) != rows.end())
        selection = jump;
    if (selection < 0 || std::find(rows.begin(), rows.end(), size_t(selection)) == rows.end())
        selection = int(rows.front());
    if (ImGui::BeginTable("##bindings", 3,
                          ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY |
                              ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_BordersOuter,
                          ImVec2(0, swui::dp(320))))
    {
        ImGui::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthStretch, 2);
        ImGui::TableSetupColumn("Binding", ImGuiTableColumnFlags_WidthStretch, 1);
        ImGui::TableSetupColumn("##reset", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoResize,
                                default_button_width());
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableHeadersRow();
        for (size_t i : rows)
        {
            const auto& f = fields[i];
            const auto label = listening == int(i) ? "Listening..." : value_label(f, values[i]);
            ImGui::PushID(int(i));
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            if (selection == int(i))
                ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg1, ImGui::GetColorU32(ImGuiCol_Header));
            auto cell = [&](const char* text, const char* id, bool modified, bool conflict, bool capture)
            {
                ImGui::PushID(id);
                const auto origin = ImGui::GetCursorScreenPos();
                const float width = std::max(1.f, ImGui::GetContentRegionAvail().x);
                const float height = default_button_width(), size = swui::dp(13), gap = swui::dp(4);
                if (ImGui::Selectable("##cell", selection == int(i), ImGuiSelectableFlags_AllowDoubleClick,
                                      ImVec2(0, height)))
                {
                    selection = int(i);
                    if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                        activated = true;
                }
                const auto color =
                    ImGui::GetColorU32(capture ? swtheme::color(theme::cyan) : ImGui::GetStyleColorVec4(ImGuiCol_Text));
                const float reserve = marker_space(size, gap, modified, conflict);
                const bool clipped =
                    swui::clipped_text({origin.x, origin.y + (height - ImGui::GetTextLineHeight()) * .5f},
                                       std::max(0.f, width - reserve), color, text);
                auto* dl = ImGui::GetWindowDrawList();
                dl->PushClipRect(origin, {origin.x + width, origin.y + height}, true);
                float x = origin.x + width - gap - size * .5f;
                if (conflict)
                {
                    binding_marker({x, origin.y + height * .5f}, size,
                                   ImGui::GetColorU32(swtheme::color(theme::palette.warning)), true);
                    x -= size + gap;
                }
                if (modified)
                    binding_marker({x, origin.y + height * .5f}, size,
                                   ImGui::GetColorU32(swtheme::color(theme::yellow)), false);
                dl->PopClipRect();
                if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal) && (clipped || modified || conflict))
                {
                    ImGui::BeginTooltip();
                    ImGui::TextUnformatted(text);
                    if (modified)
                        ImGui::TextUnformatted("Changed since last save.");
                    if (conflict)
                        ImGui::TextWrapped("Also assigned to: %s. Shared bindings may be intentional.",
                                           conflicts[i].c_str());
                    ImGui::EndTooltip();
                }
                ImGui::PopID();
            };
            cell(f.label.c_str(), "action", changed(i), !conflicts[i].empty(), false);
            if (jump == int(i))
                ImGui::SetScrollHereY(.4f);
            ImGui::TableSetColumnIndex(1);
            cell(label.c_str(), "binding", false, false, listening == int(i));
            ImGui::TableSetColumnIndex(2);
            if (default_button(!values[i], default_help(f).c_str()))
                values[i].reset();
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    if (jump >= 0 && selection == jump)
        ImGui::SetScrollHereY(.4f);
    ImGui::PushID("selected-binding");
    draw_choice_field(fields[size_t(selection)], values[size_t(selection)], false, changed(size_t(selection)));
    ImGui::PopID();
    if (!conflicts[size_t(selection)].empty())
        ImGui::TextWrapped("Also assigned to: %s. Shared bindings may be intentional.",
                           conflicts[size_t(selection)].c_str());
    return activated;
}
} // namespace psuset
