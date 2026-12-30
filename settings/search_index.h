#pragma once
#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

namespace psuset
{
struct SettingLocation
{
    bool plugin = false;
    std::string page, section, key;
    template <class F> bool matches(bool from_plugin, const F& f) const
    {
        return plugin == from_plugin && section == f.section && key == f.key;
    }
};
struct SearchEntry
{
    SettingLocation location;
    std::string label, description, terms;
};
inline std::string search_fold(std::string_view s)
{
    std::string out(s);
    for (char& c : out)
        if (c >= 'A' && c <= 'Z')
            c = char(c - 'A' + 'a');
    return out;
}
inline std::vector<std::string> search_words(std::string_view query)
{
    std::vector<std::string> words;
    while (!query.empty())
    {
        const auto start = query.find_first_not_of(" \t\r\n");
        if (start == query.npos)
            break;
        query.remove_prefix(start);
        const auto end = query.find_first_of(" \t\r\n");
        words.push_back(search_fold(query.substr(0, end)));
        if (end == query.npos)
            break;
        query.remove_prefix(end);
    }
    return words;
}
// Index only the currently reachable settings. The backend selector stays
// visible in both modes; profiles share the controller page's real controls.
template <class Fields, class PageName>
std::vector<SearchEntry> build_search_index(const Fields& game, const Fields& plugin, bool modern, PageName native_page)
{
    std::vector<SearchEntry> out;
    for (bool from_plugin : {false, true})
    {
        const auto& fields = from_plugin ? plugin : game;
        for (const auto& f : fields)
        {
            if (from_plugin)
            {
                if (f.section == "ControllerProfiles" || f.section.rfind("Controller.", 0) == 0)
                    continue;
                if (f.section == "Display" && (f.key == "Width" || f.key == "Height"))
                    continue;
                if (f.section == "Controller" && (!modern || f.key == "RadialMovement"))
                    continue;
            }
            else if (f.page == "Gamepad" && modern)
                continue;
            const std::string page = from_plugin ? f.page : std::string(native_page(f.page));
            SearchEntry e{{from_plugin, page, f.section, f.key}, f.label, f.note, {}};
            e.terms = page + " " + f.label + " " + f.section + " " + f.key + " " + f.note;
            for (const auto& choice : f.choices)
                e.terms += " " + choice.label + " " + choice.value;
            if (!from_plugin && f.section == "screen" && f.key == "RESOLUTION")
                e.terms += " monitor display custom resolution width height refresh rate native preferred";
            e.terms = search_fold(e.terms);
            out.push_back(std::move(e));
        }
    }
    return out;
}
inline std::vector<size_t> search_settings(const std::vector<SearchEntry>& entries, std::string_view query)
{
    const auto words = search_words(query);
    if (words.empty())
        return {};
    struct Match
    {
        size_t index;
        unsigned rank;
    };
    std::vector<Match> matches;
    for (size_t i = 0; i < entries.size(); ++i)
    {
        const auto& e = entries[i];
        if (!std::all_of(words.begin(), words.end(),
                         [&](const auto& w) { return e.terms.find(w) != std::string::npos; }))
            continue;
        const auto label = search_fold(e.label);
        const bool all_label =
            std::all_of(words.begin(), words.end(), [&](const auto& w) { return label.find(w) != std::string::npos; });
        matches.push_back({i, label == search_fold(query) ? 0u : all_label ? 1u : 2u});
    }
    std::stable_sort(matches.begin(), matches.end(), [](const Match& a, const Match& b) { return a.rank < b.rank; });
    std::vector<size_t> out;
    out.reserve(matches.size());
    for (const auto& match : matches)
        out.push_back(match.index);
    return out;
}
} // namespace psuset
