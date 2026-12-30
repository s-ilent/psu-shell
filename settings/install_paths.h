#pragma once
#include "config_win32.h"
#include "resolution.h"

namespace psuset
{
// Windows path identity: resolve existing reparse points, normalize missing
// leaves, compare ordinally without case, and detect existing hard links.
inline fs::path normalized_path(const fs::path& p)
{
    if (p.empty() || !p.is_absolute())
        throw std::runtime_error("Choose an absolute file path.");
    return fs::weakly_canonical(p);
}
inline bool same_path(const fs::path& a, const fs::path& b)
{
    const auto x = normalized_path(a), y = normalized_path(b);
    if (CompareStringOrdinal(x.c_str(), -1, y.c_str(), -1, TRUE) == CSTR_EQUAL)
        return true;
    return fs::exists(x) && fs::exists(y) && fs::equivalent(x, y);
}
inline bool named(const fs::path& p, const wchar_t* name)
{
    return CompareStringOrdinal(p.filename().c_str(), -1, name, -1, TRUE) == CSTR_EQUAL;
}
inline fs::path ini_path(const fs::path& p)
{
    if (CompareStringOrdinal(p.extension().c_str(), -1, L".ini", -1, TRUE) != CSTR_EQUAL)
        throw std::runtime_error("Choose an INI configuration file.");
    const auto result = normalized_path(p);
    if (fs::exists(result) && !fs::is_regular_file(result))
        throw std::runtime_error("Configuration is not a regular file.");
    // GetTempFileNameW requires space for its generated name under MAX_PATH.
    if (result.parent_path().native().size() > MAX_PATH - 14)
        throw std::runtime_error("Configuration directory is too long for the Windows profile save API.");
    return result;
}
inline fs::path launcher_path(const fs::path& executable)
{
    return executable.parent_path() / L"online.exe";
}
struct Installation
{
    fs::path executable, native_ini, plugin_ini;
};
inline Installation installation(const fs::path& executable, const fs::path& native_ini)
{
    if (!named(executable, L"PsuIlluminusOff.exe"))
        throw std::runtime_error("Select PsuIlluminusOff.exe (AOTI offline).");
    const auto exe = normalized_path(executable);
    if (!named(exe, L"PsuIlluminusOff.exe"))
        throw std::runtime_error("The resolved executable must be PsuIlluminusOff.exe.");
    if (fs::exists(exe) && !fs::is_regular_file(exe))
        throw std::runtime_error("Game executable is not a regular file.");
    const auto native = ini_path(native_ini), plugin = ini_path(exe.parent_path() / L"psu-fix.ini");
    if (same_path(native, plugin))
        throw std::runtime_error("The native game and plugin INIs must be distinct files.");
    return {exe, native, plugin};
}
// Load into copies so an error reading either document cannot discard the
// previous session, including any draft the user had elected to discard.
inline void load_installation(Config& game, Config& plugin, const Installation& paths)
{
    const auto checked = installation(paths.executable, paths.native_ini);
    if (!same_path(checked.plugin_ini, paths.plugin_ini))
        throw std::runtime_error("Plugin configuration path does not match the installation.");
    Config next_game = game, next_plugin = plugin;
    next_game.path = checked.native_ini;
    next_plugin.path = checked.plugin_ini;
    next_game.load();
    next_plugin.load();
    game = std::move(next_game);
    plugin = std::move(next_plugin);
}
inline bool launch_paths_match(const Installation& paths, const fs::path& expected_native)
{
    // Use canonical pathname equality, not just hard-link equivalence: a save
    // replaces a directory entry and can split a pair of hard links.
    const auto a = normalized_path(paths.native_ini), b = normalized_path(expected_native);
    const auto c = normalized_path(paths.plugin_ini),
               d = normalized_path(paths.executable.parent_path() / L"psu-fix.ini");
    return CompareStringOrdinal(a.c_str(), -1, b.c_str(), -1, TRUE) == CSTR_EQUAL &&
           CompareStringOrdinal(c.c_str(), -1, d.c_str(), -1, TRUE) == CSTR_EQUAL;
}
// The launcher depends on the selected INI paths and online.exe, not on the
// offline game's executable bytes, size, or resolution-table layout.
inline std::string launcher_problem(const Installation& paths, const fs::path& expected_native)
{
    if (!launch_paths_match(paths, expected_native))
        return "Launch is unavailable while editing a different game INI.";
    if (!fs::is_regular_file(launcher_path(paths.executable)))
        return "online.exe is missing from the selected installation.";
    return {};
}
struct PathArgs
{
    fs::path executable, native_ini;
};
inline PathArgs parse_path_args(const std::vector<std::wstring>& args, PathArgs defaults)
{
    bool exe = false, ini = false;
    for (size_t i = 0; i < args.size(); ++i)
    {
        const auto& flag = args[i];
        if (flag != L"--game-exe" && flag != L"--game-ini")
            throw std::runtime_error("Usage: PSUSettings.exe [--game-exe PATH] [--game-ini PATH]");
        bool& seen = flag == L"--game-exe" ? exe : ini;
        if (seen || i + 1 >= args.size() || args[i + 1].empty() || args[i + 1].rfind(L"--", 0) == 0)
            throw std::runtime_error("Missing or repeated settings path argument.");
        seen = true;
        auto& dest = flag == L"--game-exe" ? defaults.executable : defaults.native_ini;
        dest = fs::absolute(fs::path(args[++i]));
    }
    return defaults;
}
} // namespace psuset
