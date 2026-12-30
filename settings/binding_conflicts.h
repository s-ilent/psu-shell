#pragma once
#include <string>
#include <vector>
#include <optional>
#include "native_defaults.h"

namespace psuset
{
// Only compare bindings within the active backend/profile, never across
// keyboard and gamepad or across unrelated native axis slots.
template <class F, class V> std::optional<std::string> effective_binding(const F& f, const V& value)
{
    if (f.page == "Gamepad" && f.key.rfind("BUTTON_", 0) != 0)
        return {};
    std::string v;
    if (value)
        v = *value;
    else if (auto d = native_missing_default(f.section, f.key))
        v = *d;
    else
        v = f.defaults;
    if (v.empty() || (f.page != "Keyboard" && v == "0"))
        return {};
    bool valid = false;
    for (const auto& c : f.choices)
        if (c.value == v)
        {
            valid = true;
            break;
        }
    if (!valid)
        return {};
    return v;
}
template <class Fields, class Values>
std::vector<std::string> binding_conflicts(const Fields& fields, const Values& values, const std::vector<size_t>& rows)
{
    std::vector<std::string> out(fields.size());
    std::vector<std::optional<std::string>> effective;
    for (size_t i : rows)
        effective.push_back(effective_binding(fields[i], values[i]));
    for (size_t a = 0; a < rows.size(); ++a)
    {
        if (!effective[a])
            continue;
        for (size_t b = 0; b < rows.size(); ++b)
        {
            if (a == b || effective[a] != effective[b])
                continue;
            auto& note = out[rows[a]];
            if (!note.empty())
                note += ", ";
            note += fields[rows[b]].label;
        }
    }
    return out;
}
} // namespace psuset
