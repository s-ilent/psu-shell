#pragma once
#include "plugin_ini.h"
// Uses the existing document's fields and values, including base/draft for rollback.
namespace psupad
{
inline size_t profile_field(const std::vector<psuset::Field>& fields, const std::string& section,
                            const std::string& key)
{
    for (size_t i = 0; i < fields.size(); ++i)
        if (fields[i].section == section && fields[i].key == key)
            return i;
    return fields.size();
}
inline std::string section_name(const native_parser::CaIdentity& id)
{
    char section[CA_SECTION_MAX];
    native_parser::ca_section_format(&id, section);
    return section;
}
inline bool identity(const std::string& section, native_parser::CaIdentity& id)
{
    return native_parser::ca_section_parse(section.data(), section.data() + section.size(), &id) == 1;
}
inline std::string profile_name(std::string name)
{
    std::string out;
    const char *p = name.data(), *end = p + name.size();
    while (p < end)
    {
        auto n = native_parser::ca_name_scalar(p, end);
        if (!n)
        {
            if (out.size() == CA_NAME_MAX)
                break;
            out += '_';
            ++p;
            continue;
        }
        if (out.size() + n > CA_NAME_MAX)
            break;
        out.append(p, n);
        p += n;
    }
    while (!out.empty() && out.front() == ' ')
        out.erase(out.begin());
    while (!out.empty() && out.back() == ' ')
        out.pop_back();
    return out.empty() ? "Controller" : out;
}
inline void add_fields(std::vector<psuset::Field>& fields, const std::string& section)
{
    if (profile_field(fields, section, "Name") != fields.size())
        return;
    std::vector<psuset::Field> extra;
    for (const auto& f : fields)
        if (f.section == "Controller")
        {
            auto copy = f;
            copy.section = section;
            extra.push_back(std::move(copy));
        }
    auto name = psuset::Field{};
    name.section = section;
    name.key = "Name";
    name.label = "Profile name";
    extra.push_back(std::move(name));
    fields.insert(fields.end(), extra.begin(), extra.end());
}
inline std::vector<std::string> discover_sections(const psuset::PluginIni& ini)
{
    std::vector<std::string> sections;
    for (const auto& section : ini.sections)
    {
        native_parser::CaIdentity id{};
        if (identity(section, id))
        {
            auto canonical = section_name(id);
            if (std::find(sections.begin(), sections.end(), canonical) == sections.end())
                sections.push_back(std::move(canonical));
        }
    }
    return sections;
}
inline std::vector<std::string> discover_sections(std::string_view text)
{
    return discover_sections(psuset::PluginIni(text));
}
inline bool active(const std::vector<psuset::Field>& fields, const std::vector<psuset::Value>& values,
                   const std::string& section)
{
    for (size_t i = 0; i < fields.size(); ++i)
        if (fields[i].section == section && values[i])
            return true;
    return false;
}
inline void discover_fields(std::vector<psuset::Field>& fields, const psuset::PluginIni& ini)
{
    for (const auto& section : discover_sections(ini))
        add_fields(fields, section);
    for (unsigned n = 1; n <= 8; ++n)
    {
        psuset::Field f{};
        f.section = "ControllerProfiles";
        f.key = "Profile" + std::to_string(n);
        f.label = "Legacy controller profile";
        fields.push_back(std::move(f));
    }
}
inline void discover_fields(std::vector<psuset::Field>& fields, std::string_view text)
{
    discover_fields(fields, psuset::PluginIni(text));
}
// Convert only unambiguous legacy entries. Existing keyed sections win no
// silent collision: leave the old record intact so native validation rejects.
inline void migrate_profiles(std::vector<psuset::Field>& fields, std::vector<psuset::Value>& base,
                             std::vector<psuset::Value>& draft)
{
    for (unsigned n = 1; n <= 8; ++n)
    {
        auto i = profile_field(fields, "ControllerProfiles", "Profile" + std::to_string(n));
        if (i == fields.size() || !draft[i])
            continue;
        auto value = *draft[i];
        native_parser::CaIdentity id{};
        native_parser::CaConfig config;
        int kind = native_parser::ca_legacy_parse(value.data(), value.data() + value.size(), &id, &config);
        if (kind == 0)
        {
            draft[i].reset();
            continue;
        }
        if (kind < 0)
            continue;
        auto section = section_name(id);
        if (active(fields, draft, section))
            continue;
        add_fields(fields, section);
        base.resize(fields.size());
        draft.resize(fields.size());
        for (unsigned k = 0; k < CA_PROFILE_VALUES; k++)
            draft[profile_field(fields, section, native_parser::ca_profile_keys[k])] =
                std::to_string(native_parser::ca_profile_value(&config, k));
        draft[profile_field(fields, section, "Name")] = "Migrated controller";
        draft[i].reset();
    }
}
} // namespace psupad
