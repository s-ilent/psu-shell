#pragma once
#include "schema.h"
#include "workspace_theme.h"
#include "default_button.h"
#include "compact_controls.h"
#include <cfloat>
namespace psuset
{
inline std::string value_label(const Field& f, const Value& value)
{
    if (value)
    {
        for (const auto& c : f.choices)
            if (c.value == *value)
                return c.label;
        return value->empty() ? "Existing: (empty)" : "Existing: " + *value;
    }
    // Original controller presets are not the game's missing-key defaults.
    // Prefer independently verified native defaults, without setting a draft.
    const auto native = native_missing_default(f.section, f.key);
    std::string def = native ? std::string(*native) : f.defaults;
    if (!def.empty() || f.page == "Keyboard")
        for (const auto& c : f.choices)
            if (c.value == def)
                return "Default (" + c.label + ")";
    return "Default / not set";
}
inline std::string ascii_fold(std::string_view s)
{
    std::string out(s);
    for (char& c : out)
        if (c >= 'A' && c <= 'Z')
            c = char(c - 'A' + 'a');
    return out;
}
inline std::vector<size_t> matching_choices(const Field& f, std::string_view query)
{
    const auto q = ascii_fold(query);
    std::vector<size_t> matches;
    for (size_t i = 0; i < f.choices.size(); ++i)
    {
        const auto& c = f.choices[i];
        if (q.empty() || ascii_fold(c.label).find(q) != std::string::npos ||
            ascii_fold(c.value).find(q) != std::string::npos)
            matches.push_back(i);
    }
    return matches;
}
// Only exact consecutive numeric choices qualify; never infer a number from
// an enum's stored index or from a missing native default.
struct NumericRange
{
    int low, high;
};
inline std::optional<NumericRange> numeric_range(const Field& f)
{
    if (f.choices.size() < 8 || f.page == "Keyboard" || f.page == "Gamepad" || display_dimension(f))
        return {};
    try
    {
        const int low = integer(f.choices.front().value), high = integer(f.choices.back().value);
        if (static_cast<long long>(high) - low + 1 != static_cast<long long>(f.choices.size()))
            return {};
        for (size_t i = 0; i < f.choices.size(); ++i)
        {
            const auto expected = std::to_string(static_cast<long long>(low) + static_cast<long long>(i));
            if (f.choices[i].value != expected || f.choices[i].label != expected)
                return {};
        }
        return NumericRange{low, high};
    }
    catch (const std::exception&)
    {
        return {};
    }
}
inline std::optional<int> numeric_value(const Field& f, const Value& v)
{
    const auto bounds = numeric_range(f);
    if (!bounds || (!v && f.defaults.empty()))
        return {};
    const auto& s = v ? *v : f.defaults;
    try
    {
        int n = integer(s);
        if (n >= bounds->low && n <= bounds->high && std::to_string(n) == s)
            return n;
    }
    catch (const std::exception&)
    {
    }
    return {};
}
// A small enum is a single-choice group, not a multi-valued setting. Default
// is a separate action: an unset value must never become an explicit choice.
inline bool segmented_field(const Field& f)
{
    return f.choices.size() == 2 || f.choices.size() == 3;
}
inline std::string default_help(const Field& f)
{
    const auto label = value_label(f, {});
    if (f.section.rfind("Controller.", 0) == 0)
        return "Restore inherited value.";
    return "Restore default. " + label + ". Removes the explicit setting when saved.";
}
inline SegmentLayout segment_layout(const Field& f, float width, bool show_reset = true)
{
    float minimum = 0.f;
    for (const auto& c : f.choices)
        minimum = std::max(minimum, swui::button_width(c.label.c_str()));
    return segment_geometry(width, minimum, f.choices.size(), ImGui::GetStyle().ItemSpacing.x, default_button_width(),
                            show_reset);
}
inline void draw_segmented_choices(const Field& f, Value& v, float width, bool show_reset = true)
{
    const auto l = segment_layout(f, width, show_reset);
    const auto active = swtheme::color(theme::selected_bottom);
    const auto active_ink = swtheme::color(theme::palette.text);
    auto push_selected = [&]
    {
        ImGui::PushStyleColor(ImGuiCol_Button, active);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, active);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, active);
        ImGui::PushStyleColor(ImGuiCol_Text, active_ink);
    };
    ImGui::BeginGroup();
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 0.f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.f);
    for (size_t i = 0; i < f.choices.size(); ++i)
    {
        if (i && l.horizontal)
            ImGui::SameLine(0, 0);
        const auto& c = f.choices[i];
        ImGui::PushID(int(i));
        const bool selected = v && *v == c.value;
        if (selected)
            push_selected();
        if (ImGui::Button(c.label.c_str(), ImVec2(l.segment_width, 0)))
            v = c.value;
        if (ImGui::IsItemHovered() &&
            ImGui::CalcTextSize(c.label.c_str()).x + 2 * ImGui::GetStyle().FramePadding.x > l.segment_width)
            ImGui::SetTooltip("%s", c.label.c_str());
        if (selected)
            ImGui::PopStyleColor(4);
        ImGui::PopID();
    }
    ImGui::PopStyleVar(2);
    if (show_reset)
    {
        if (l.reset_beside)
            ImGui::SameLine();
        if (default_button(!v, default_help(f).c_str()))
            v.reset();
    }
    if (v && std::none_of(f.choices.begin(), f.choices.end(), [&](const Choice& c) { return c.value == *v; }))
        swui::caption(value_label(f, v).c_str());
    ImGui::EndGroup();
}
inline void draw_choice_field(const Field& f, Value& v, bool show_reset = true, bool modified = false)
{
    const auto label = value_label(f, v);
    const auto title = f.label + (modified ? " *" : "");
    swui::form(f.key.c_str(),
               {{swui::Label(title.c_str(), f.key.c_str()),
                 [&](float width)
                 {
                     if (segmented_field(f))
                     {
                         draw_segmented_choices(f, v, width, show_reset);
                         return;
                     }
                     const auto bounds = numeric_range(f);
                     const auto number = numeric_value(f, v);
                     if (bounds && number)
                     {
                         int next = *number;
                         const float button = default_button_width();
                         const float gap = ImGui::GetStyle().ItemSpacing.x;
                         const bool beside = show_reset && width > button + gap + swui::dp(120);
                         if (swui::numeric_pair(beside ? width - button - gap : width, ImGuiDataType_S32, next,
                                                bounds->low, bounds->high, "%d"))
                             v = std::to_string(next);
                         if (beside)
                             ImGui::SameLine(0, gap);
                         if (show_reset && default_button(!v, default_help(f).c_str()))
                             v.reset();
                         return;
                     }
                     const float gap = ImGui::GetStyle().ItemSpacing.x, button = default_button_width();
                     const bool beside = show_reset && width >= button + gap + swui::dp(96);
                     ImGui::SetNextItemWidth(beside ? width - button - gap : width);
                     if (ImGui::BeginCombo("##value", label.c_str(), ImGuiComboFlags_HeightLarge))
                     {
                         auto row = [&](size_t n)
                         {
                             const auto& opt = f.choices[n];
                             ImGui::PushID(int(n));
                             if (ImGui::Selectable(opt.label.c_str(), v && *v == opt.value))
                             {
                                 v = opt.value;
                                 ImGui::CloseCurrentPopup();
                             }
                             ImGui::PopID();
                         };
                         if (f.choices.size() > 40)
                         {
                             // There can only be one open field combo in this workspace.
                             static std::string query;
                             if (ImGui::IsWindowAppearing())
                             {
                                 query.clear();
                                 ImGui::SetKeyboardFocusHere();
                             }
                             ImGui::SetNextItemWidth(-FLT_MIN);
                             ImGui::InputTextWithHint("##filter", "Search choices", &query);
                             const auto matches = matching_choices(f, query);
                             if (ImGui::BeginChild("##choices", ImVec2(0, ImGui::GetTextLineHeightWithSpacing() * 7),
                                                   ImGuiChildFlags_None))
                             {
                                 ImGuiListClipper clip;
                                 clip.Begin(int(matches.size()));
                                 while (clip.Step())
                                     for (int n = clip.DisplayStart; n < clip.DisplayEnd; ++n)
                                         row(matches[size_t(n)]);
                                 if (matches.empty())
                                     ImGui::TextDisabled("No matching choices");
                             }
                             ImGui::EndChild();
                         }
                         else
                             for (size_t n = 0; n < f.choices.size(); ++n)
                                 row(n);
                         ImGui::EndCombo();
                     }
                     if (beside)
                         ImGui::SameLine(0, gap);
                     if (show_reset && default_button(!v, default_help(f).c_str()))
                         v.reset();
                 },
                 f.note.empty() ? nullptr : f.note.c_str()}},
               swui::metrics().labelMax);
}
} // namespace psuset
