#pragma once
#include <cstddef>
#include <algorithm>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace psuset
{
// Both drafts are indexed by stable schema positions. Profile additions
// append rows; absent tail entries represent unset values, not changes.
struct ReviewChange
{
    bool plugin;
    size_t index;
};
template <class Values> bool review_changed(const Values& before, const Values& after, size_t i)
{
    const bool had = i < before.size() && before[i].has_value();
    const bool has = i < after.size() && after[i].has_value();
    return had != has || (had && before[i] != after[i]);
}
template <class Values>
std::vector<ReviewChange> review_changes(const Values& before_game, const Values& after_game,
                                         const Values& before_plugin, const Values& after_plugin)
{
    std::vector<ReviewChange> out;
    for (bool plugin : {false, true})
    {
        const auto& before = plugin ? before_plugin : before_game;
        const auto& after = plugin ? after_plugin : after_game;
        const size_t count = before.size() > after.size() ? before.size() : after.size();
        for (size_t i = 0; i < count; ++i)
            if (review_changed(before, after, i))
                out.push_back({plugin, i});
    }
    return out;
}
template <class F> std::string_view review_page(const F& f, bool plugin)
{
    if (plugin && (f.section == "ControllerProfiles" || f.section.rfind("Controller.", 0) == 0))
        return "Controller";
    if (!plugin && f.page == "Gamepad")
        return "Controller";
    if (!plugin && f.page == "General")
        return "Advanced";
    return f.page;
}
template <class Values> typename Values::value_type review_value(const Values& values, size_t index)
{
    return index < values.size() ? values[index] : typename Values::value_type{};
}

// Group related persisted values by their actual editing unit. Restoring
// any member restores the entire unit, including unchanged members.
template <class F> std::string review_unit(const F& f, bool plugin)
{
    if ((!plugin && f.section == "screen" && f.key == "RESOLUTION") ||
        (plugin && f.section == "Display" && (f.key == "Width" || f.key == "Height")))
        return "resolution";
    if (plugin && f.section.rfind("Controller.", 0) == 0)
        return "profile/" + f.section;
    if (plugin && f.section == "Controller" && (f.key == "Confirm" || f.key == "Cancel"))
        return "confirm-cancel";
    return std::string(plugin ? "plugin/" : "game/") + f.section + "/" + f.key;
}
template <class Fields, class Values>
std::vector<ReviewChange> review_units(const Fields& game, const Fields& plugin, const Values& before_game,
                                       const Values& after_game, const Values& before_plugin,
                                       const Values& after_plugin)
{
    std::vector<ReviewChange> out;
    std::vector<std::string> seen;
    for (const auto& c : review_changes(before_game, after_game, before_plugin, after_plugin))
    {
        const auto& f = (c.plugin ? plugin : game).at(c.index);
        const auto unit = review_unit(f, c.plugin);
        if (std::find(seen.begin(), seen.end(), unit) == seen.end())
        {
            seen.push_back(unit);
            out.push_back(c);
        }
    }
    return out;
}
template <class Fields, class Values>
void restore_review_unit(const Fields& fields, const Values& base, Values& draft, bool plugin, std::string_view unit)
{
    for (size_t i = 0; i < fields.size(); ++i)
        if (review_unit(fields[i], plugin) == unit)
            draft.at(i) = review_value(base, i);
}
} // namespace psuset
