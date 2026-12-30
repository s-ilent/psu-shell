#pragma once
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

namespace psuset
{
inline constexpr size_t portable_cap = 1024 * 1024;
inline constexpr std::string_view portable_header = "PSUSettings/1";
struct PortableEntry
{
    bool plugin;
    std::string section, key;
    std::optional<std::string> value;
};
inline bool portable_text(std::string_view s)
{
    for (unsigned char c : s)
        if (c < 32 || c == 127)
            return false;
    return s.size() <= 4096;
}
inline bool portable_field(std::string_view section, std::string_view key)
{
    return section != "ControllerProfiles" && key != "RadialMovement";
}
inline std::string encode_portable(const std::vector<PortableEntry>& entries)
{
    std::string out(portable_header);
    out += '\n';
    std::set<std::tuple<bool, std::string, std::string>> seen;
    for (const auto& e : entries)
    {
        if (e.section.empty() || e.key.empty() || !portable_text(e.section) || !portable_text(e.key) ||
            (e.value && !portable_text(*e.value)) || !seen.emplace(e.plugin, e.section, e.key).second)
            throw std::runtime_error("Invalid or duplicate portable setting.");
        out += e.plugin ? "P\t" : "G\t";
        out += e.section;
        out += '\t';
        out += e.key;
        out += '\t';
        if (e.value)
        {
            out += '+';
            out += *e.value;
        }
        else
            out += '-';
        out += '\n';
        if (out.size() > portable_cap || seen.size() > 4096)
            throw std::runtime_error("Settings export exceeds size limit.");
    }
    return out;
}
inline std::vector<PortableEntry> decode_portable(std::string_view bytes)
{
    if (bytes.size() > portable_cap)
        throw std::runtime_error("Settings import exceeds size limit.");
    auto line = [&]()
    {
        const auto end = bytes.find('\n');
        auto row = bytes.substr(0, end);
        bytes = end == bytes.npos ? std::string_view{} : bytes.substr(end + 1);
        if (!row.empty() && row.back() == '\r')
            row.remove_suffix(1);
        return row;
    };
    if (line() != portable_header)
        throw std::runtime_error("Unsupported PSU Settings file or version.");
    std::vector<PortableEntry> entries;
    std::set<std::tuple<bool, std::string, std::string>> seen;
    while (!bytes.empty())
    {
        auto row = line();
        if (row.empty())
            continue;
        if (row.size() < 5 || (row[0] != 'G' && row[0] != 'P') || row[1] != '\t')
            throw std::runtime_error("Invalid settings record.");
        const bool plugin = row[0] == 'P';
        row.remove_prefix(2);
        auto n = row.find('\t');
        if (n == row.npos)
            throw std::runtime_error("Missing settings section.");
        std::string section(row.substr(0, n));
        row.remove_prefix(n + 1);
        n = row.find('\t');
        if (n == row.npos)
            throw std::runtime_error("Missing settings key.");
        std::string key(row.substr(0, n));
        row.remove_prefix(n + 1);
        if (section.empty() || key.empty() || !portable_text(section) || !portable_text(key) || row.empty() ||
            (row != "-" && row.front() != '+') || !portable_text(row.substr(1)) ||
            !seen.emplace(plugin, section, key).second || seen.size() > 4096)
            throw std::runtime_error("Invalid or duplicate settings record.");
        entries.push_back({plugin, std::move(section), std::move(key),
                           row == "-" ? std::nullopt : std::optional<std::string>(row.substr(1))});
    }
    if (entries.empty())
        throw std::runtime_error("No settings to import.");
    return entries;
}
} // namespace psuset
