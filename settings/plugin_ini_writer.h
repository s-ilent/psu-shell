#pragma once
#include "plugin_ini.h"
#include <algorithm>
#include <stdexcept>
namespace psuset
{
struct IniEdit
{
    std::string section, key;
    Value value;
};
// Use inih's line-number events to locate changes. Do not parse a second
// INI dialect or reserialize untouched text.
class PluginIniWriter
{
    using Key = PluginIni::Key;
    struct Line
    {
        size_t begin, end, after;
    };
    struct Entry
    {
        size_t line;
        bool duplicate;
    };
    std::string original;
    std::vector<Line> lines;
    std::map<Key, Entry> entries;
    std::map<std::string, size_t> section_end;
    std::string current;
    std::exception_ptr callback_error;
    size_t bom = 0;
    static bool space(char c)
    {
        return native_parser::psu_ini_space((unsigned char)c) != 0;
    }
    static int event(void* user, const char* section, const char* key, const char*, int lineno)
    {
        auto& w = *static_cast<PluginIniWriter*>(user);
        try
        {
            const size_t line = size_t(lineno - 1);
            if (!key)
            {
                w.section_end[w.current] = line;
                w.current = PluginIni::fold(section);
            }
            else
            {
                auto result =
                    w.entries.try_emplace(Key{PluginIni::fold(section), PluginIni::fold(key)}, Entry{line, false});
                if (!result.second)
                    result.first->second.duplicate = true;
            }
            return 1;
        }
        catch (...)
        {
            w.callback_error = std::current_exception();
            return 0;
        }
    }
    static bool safe_token(std::string_view s, bool section)
    {
        if (s.empty() || space(s.front()) || space(s.back()) || s.front() == ';' || s.front() == '#')
            return false;
        for (char c : s)
            if ((unsigned char)c < 32 || c == '=' || c == '[' || c == ']' || (!section && c == ':'))
                return false;
        return true;
    }
    static bool safe_value(const Value& v)
    {
        if (!v)
            return true;
        if (!v->empty() && (space(v->front()) || space(v->back())))
            return false;
        return v->find_first_of("\r\n") == v->npos && v->find('\0') == v->npos;
    }

  public:
    explicit PluginIniWriter(std::string_view text) : original(text)
    {
        if (text.size() > PSU_INI_CAP)
            throw std::runtime_error("Plugin rejected configuration: size limit");
        if (text.substr(0, 3) == "\xef\xbb\xbf")
            bom = 3;
        // Keep the BOM outside the first editable line, even on deletion.
        for (size_t pos = bom; pos < text.size();)
        {
            auto lf = text.find('\n', pos);
            size_t after = lf == text.npos ? text.size() : lf + 1, end = lf == text.npos ? after : lf;
            if (end > pos && text[end - 1] == '\r')
                --end;
            lines.push_back({pos, end, after});
            pos = after;
        }
        const int error = native_parser::psu_ini_parse_located(text.data(), unsigned(text.size()), event, this,
                                                               PluginIni::allocate, PluginIni::release);
        if (callback_error)
            std::rethrow_exception(callback_error);
        if (error)
            throw std::runtime_error("Plugin rejected configuration: INI syntax or allocation failure");
        section_end[current] = lines.size();
    }
    std::string apply(const std::vector<IniEdit>& edits) const
    {
        const std::string_view source(original);
        std::map<Key, bool> seen;
        std::map<size_t, Value> changes;
        std::map<size_t, std::vector<const IniEdit*>> additions;
        std::map<std::string, std::vector<const IniEdit*>> new_sections;
        std::vector<std::string> new_order;
        for (const auto& e : edits)
        {
            if (!safe_token(e.section, true) || !safe_token(e.key, false) || !safe_value(e.value))
                throw std::runtime_error("Invalid INI edit");
            Key key{PluginIni::fold(e.section), PluginIni::fold(e.key)};
            if (!seen.emplace(key, true).second)
                throw std::runtime_error("Duplicate INI edit");
            auto it = entries.find(key);
            if (it != entries.end())
            {
                if (it->second.duplicate)
                    throw std::runtime_error("Plugin rejected configuration: duplicate edited key");
                changes.emplace(it->second.line, e.value);
                continue;
            }
            if (!e.value)
                continue;
            auto section = section_end.find(key.first);
            if (section != section_end.end())
                additions[section->second].push_back(&e);
            else
            {
                auto result = new_sections.try_emplace(key.first);
                if (result.second)
                    new_order.push_back(key.first);
                result.first->second.push_back(&e);
            }
        }
        std::string output(source.substr(0, bom));
        std::string_view default_eol = "\r\n";
        for (const auto& line : lines)
            if (line.end < line.after)
            {
                default_eol = source.substr(line.end, line.after - line.end);
                break;
            }
        if (default_eol != "\r\n" && default_eol != "\n")
            default_eol = "\r\n";
        auto bounded = [&]
        {
            if (output.size() > PSU_INI_CAP)
                throw std::runtime_error("Plugin INI exceeds its startup size limit.");
        };
        auto newline = [&](std::string_view eol)
        {
            if (output.size() > bom && output.back() != '\n')
                output += eol;
        };
        auto append_key = [&](const IniEdit& e, std::string_view eol)
        {
            newline(eol);
            output += e.key;
            output += '=';
            output += *e.value;
            output += eol;
            bounded();
        };
        for (size_t i = 0; i <= lines.size(); ++i)
        {
            auto pending = additions.find(i);
            if (pending != additions.end())
            {
                auto eol = default_eol;
                if (i && lines[i - 1].end < lines[i - 1].after)
                {
                    const auto previous = source.substr(lines[i - 1].end, lines[i - 1].after - lines[i - 1].end);
                    if (previous == "\n" || previous == "\r\n")
                        eol = previous;
                }
                for (const auto* e : pending->second)
                    append_key(*e, eol);
            }
            if (i == lines.size())
                break;
            const auto& line = lines[i];
            auto change = changes.find(i);
            if (change == changes.end())
            {
                output += source.substr(line.begin, line.after - line.begin);
                continue;
            }
            if (!change->second)
                continue; // delete only this assignment line
            // '=' and line boundaries are already verified by inih. Keep
            // indentation, key spelling, delimiter whitespace and line ending.
            size_t left = source.find('=', line.begin) + 1, right = line.end;
            while (left < right && space(source[left]))
                ++left;
            while (right > left && space(source[right - 1]))
                --right;
            output += source.substr(line.begin, left - line.begin);
            output += *change->second;
            output += source.substr(right, line.after - right);
            bounded();
        }
        for (const auto& section : new_order)
        {
            const auto& group = new_sections.at(section);
            newline(default_eol);
            output += '[';
            output += group.front()->section;
            output += ']';
            output += default_eol;
            for (const auto* e : group)
                append_key(*e, default_eol);
        }
        bounded();
        return output;
    }
};
} // namespace psuset
