#pragma once
/* Developer Workspace appearance preferences. The plugin preference file is
   psu-fix.ini beside the proxy; values live in [Workspace] as
   BackgroundOpacity (percent), FontSize (px) and UIScale (percent). */
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace psu_prefs
{
inline constexpr int kBackgroundOpacityMin = 40;
inline constexpr int kBackgroundOpacityMax = 100;
inline constexpr int kBackgroundOpacityDefault = 94;
inline constexpr int kFontSizeMin = 12;
inline constexpr int kFontSizeMax = 24;
inline constexpr int kFontSizeDefault = 14;
inline constexpr int kUiScaleMin = 75;
inline constexpr int kUiScaleMax = 150;
inline constexpr int kUiScaleDefault = 100;
inline constexpr const char* kIniSection = "Workspace";
inline constexpr const char* kIniBackgroundOpacity = "BackgroundOpacity";
inline constexpr const char* kIniFontSize = "FontSize";
inline constexpr const char* kIniUiScale = "UIScale";

struct WorkspaceAppearance
{
    int background_opacity = kBackgroundOpacityDefault;
    int font_size = kFontSizeDefault;
    int ui_scale = kUiScaleDefault;
};
inline bool operator==(const WorkspaceAppearance& a, const WorkspaceAppearance& b)
{
    return a.background_opacity == b.background_opacity && a.font_size == b.font_size && a.ui_scale == b.ui_scale;
}
inline bool operator!=(const WorkspaceAppearance& a, const WorkspaceAppearance& b) { return !(a == b); }
inline int clamp_int(int value, int low, int high) { return value < low ? low : value > high ? high : value; }
inline WorkspaceAppearance clamp_appearance(const WorkspaceAppearance& value)
{
    WorkspaceAppearance out = value;
    out.background_opacity =
        clamp_int(out.background_opacity, kBackgroundOpacityMin, kBackgroundOpacityMax);
    out.font_size = clamp_int(out.font_size, kFontSizeMin, kFontSizeMax);
    out.ui_scale = clamp_int(out.ui_scale, kUiScaleMin, kUiScaleMax);
    return out;
}
inline WorkspaceAppearance& current_appearance()
{
    static WorkspaceAppearance appearance;
    return appearance;
}
inline void reset_appearance() { current_appearance() = WorkspaceAppearance{}; }
using ChangeHandler = bool (*)(const WorkspaceAppearance&);
inline ChangeHandler& change_handler()
{
    static ChangeHandler handler = nullptr;
    return handler;
}
inline bool set_appearance(const WorkspaceAppearance& value)
{
    const WorkspaceAppearance next = clamp_appearance(value);
    WorkspaceAppearance& current = current_appearance();
    if (current == next)
        return true;
    current = next;
    ChangeHandler handler = change_handler();
    return handler ? handler(current) : true;
}
inline bool set_background_opacity(int percent)
{
    WorkspaceAppearance next = current_appearance();
    next.background_opacity = percent;
    return set_appearance(next);
}
inline bool set_font_size(int pixels)
{
    WorkspaceAppearance next = current_appearance();
    next.font_size = pixels;
    return set_appearance(next);
}
inline bool set_ui_scale(int percent)
{
    WorkspaceAppearance next = current_appearance();
    next.ui_scale = percent;
    return set_appearance(next);
}
inline float effective_scale(float base_scale, const WorkspaceAppearance& value)
{
    return base_scale * float(clamp_appearance(value).ui_scale) / 100.f;
}
inline std::string lower_trim(const std::string& text)
{
    std::size_t begin = 0, end = text.size();
    while (begin < end && std::isspace((unsigned char)text[begin]))
        ++begin;
    while (end > begin && std::isspace((unsigned char)text[end - 1]))
        --end;
    std::string out;
    out.reserve(end - begin);
    for (std::size_t i = begin; i < end; ++i)
        out.push_back((char)std::tolower((unsigned char)text[i]));
    return out;
}
inline bool parse_int_value(const std::string& text, int& out)
{
    std::string value = lower_trim(text);
    if (value.empty())
        return false;
    char* end = nullptr;
    const long parsed = std::strtol(value.c_str(), &end, 10);
    if (!end || *end != 0 || parsed < -2147483647L || parsed > 2147483647L)
        return false;
    out = (int)parsed;
    return true;
}
/* Parse [Workspace] values, clamping out-of-range numbers and keeping defaults
   for missing or malformed values. Unknown sections and keys are ignored. */
inline void parse_ini_text(const std::string& text, WorkspaceAppearance& out)
{
    out = WorkspaceAppearance{};
    std::size_t pos = 0;
    bool in_workspace = false;
    while (pos <= text.size())
    {
        std::size_t end = text.find('\n', pos);
        std::string line = end == std::string::npos ? text.substr(pos) : text.substr(pos, end - pos);
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        std::string trimmed = lower_trim(line);
        if (!trimmed.empty() && trimmed[0] != ';' && trimmed[0] != '#')
        {
            if (trimmed.front() == '[' && trimmed.back() == ']')
                in_workspace = lower_trim(trimmed.substr(1, trimmed.size() - 2)) == lower_trim(kIniSection);
            else if (in_workspace)
            {
                const std::size_t eq = line.find('=');
                if (eq != std::string::npos)
                {
                    const std::string key = lower_trim(line.substr(0, eq));
                    const std::string value = lower_trim(line.substr(eq + 1));
                    int number = 0;
                    if (parse_int_value(value, number))
                    {
                        if (key == lower_trim(kIniBackgroundOpacity))
                            out.background_opacity = number;
                        else if (key == lower_trim(kIniFontSize))
                            out.font_size = number;
                        else if (key == lower_trim(kIniUiScale))
                            out.ui_scale = number;
                    }
                }
            }
        }
        if (end == std::string::npos)
            break;
        pos = end + 1;
    }
    out = clamp_appearance(out);
}
struct IniLine
{
    std::string content;
    std::string ending;
};
inline std::string line_ending_for(const std::string& text)
{
    return text.find("\r\n") != std::string::npos ? "\r\n" : "\n";
}
inline std::vector<IniLine> split_ini_lines(const std::string& text)
{
    std::vector<IniLine> lines;
    std::size_t pos = 0;
    while (pos < text.size())
    {
        std::size_t end = text.find('\n', pos);
        if (end == std::string::npos)
        {
            lines.push_back({text.substr(pos), std::string()});
            break;
        }
        std::string content = text.substr(pos, end - pos);
        std::string ending = "\n";
        if (!content.empty() && content.back() == '\r')
        {
            content.pop_back();
            ending = "\r\n";
        }
        lines.push_back({content, ending});
        pos = end + 1;
    }
    return lines;
}
inline std::string format_setting(const char* key, int value)
{
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%s=%d", key, value);
    return buffer;
}
/* Update only the three [Workspace] values, preserving all other lines,
   duplicate/unknown sections, comments and the file's line-ending style. */
inline std::string update_ini_text(const std::string& text, const WorkspaceAppearance& value)
{
    const WorkspaceAppearance clamped = clamp_appearance(value);
    const std::string eol = line_ending_for(text);
    std::vector<IniLine> lines = split_ini_lines(text);
    std::vector<IniLine> out;
    out.reserve(lines.size() + 8);
    bool in_workspace = false, has_workspace = false;
    bool seen_bg = false, seen_font = false, seen_ui = false;
    auto append_missing = [&]()
    {
        if (!out.empty() && out.back().ending.empty())
            out.back().ending = eol;
        if (!seen_bg)
        {
            out.push_back({format_setting(kIniBackgroundOpacity, clamped.background_opacity), eol});
            seen_bg = true;
        }
        if (!seen_font)
        {
            out.push_back({format_setting(kIniFontSize, clamped.font_size), eol});
            seen_font = true;
        }
        if (!seen_ui)
        {
            out.push_back({format_setting(kIniUiScale, clamped.ui_scale), eol});
            seen_ui = true;
        }
    };
    for (const IniLine& line : lines)
    {
        const std::string trimmed = lower_trim(line.content);
        if (!trimmed.empty() && trimmed.front() == '[' && trimmed.back() == ']')
        {
            if (in_workspace)
                append_missing();
            in_workspace = lower_trim(trimmed.substr(1, trimmed.size() - 2)) == lower_trim(kIniSection);
            if (in_workspace)
                has_workspace = true;
            out.push_back(line);
            continue;
        }
        if (in_workspace && !trimmed.empty() && trimmed[0] != ';' && trimmed[0] != '#')
        {
            const std::size_t eq = line.content.find('=');
            if (eq != std::string::npos)
            {
                const std::string key = lower_trim(line.content.substr(0, eq));
                if (key == lower_trim(kIniBackgroundOpacity))
                {
                    out.push_back({format_setting(kIniBackgroundOpacity, clamped.background_opacity), line.ending});
                    seen_bg = true;
                    continue;
                }
                if (key == lower_trim(kIniFontSize))
                {
                    out.push_back({format_setting(kIniFontSize, clamped.font_size), line.ending});
                    seen_font = true;
                    continue;
                }
                if (key == lower_trim(kIniUiScale))
                {
                    out.push_back({format_setting(kIniUiScale, clamped.ui_scale), line.ending});
                    seen_ui = true;
                    continue;
                }
            }
        }
        out.push_back(line);
    }
    if (in_workspace)
        append_missing();
    if (!has_workspace)
    {
        if (!out.empty() && out.back().ending.empty())
            out.back().ending = eol;
        if (!out.empty())
            out.push_back({std::string(), eol});
        out.push_back({std::string("[") + kIniSection + "]", eol});
        append_missing();
    }
    else
    {
        /* Ensure appended lines end in a newline when the source had none. */
        if (!out.empty() && out.back().ending.empty())
            out.back().ending = eol;
    }
    std::string result;
    for (const IniLine& line : out)
    {
        result += line.content;
        result += line.ending;
    }
    return result;
}
inline bool read_ini_file(const char* path, std::string& text)
{
    if (!path || !*path)
        return false;
    std::ifstream file(path, std::ios::binary);
    if (!file)
        return false;
    std::ostringstream buffer;
    buffer << file.rdbuf();
    if (!file.good() && !file.eof())
        return false;
    text = buffer.str();
    return true;
}
inline bool load_ini_file(const char* path, WorkspaceAppearance& out)
{
    std::string text;
    if (!read_ini_file(path, text))
    {
        out = WorkspaceAppearance{};
        return false;
    }
    parse_ini_text(text, out);
    return true;
}
inline bool save_ini_file(const char* path, const WorkspaceAppearance& value)
{
    if (!path || !*path)
        return false;
    std::string text;
    read_ini_file(path, text);
    const std::string updated = update_ini_text(text, value);
    const std::string temp = std::string(path) + ".tmp";
    {
        std::ofstream file(temp, std::ios::binary | std::ios::trunc);
        if (!file)
            return false;
        file.write(updated.data(), (std::streamsize)updated.size());
        file.flush();
        if (!file)
        {
            file.close();
            std::remove(temp.c_str());
            return false;
        }
    }
    std::remove(path);
    if (std::rename(temp.c_str(), path) != 0)
    {
        std::remove(temp.c_str());
        return false;
    }
    return true;
}
} // namespace psu_prefs
