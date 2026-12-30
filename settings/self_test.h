#pragma once
// Exercise the GUI's Config code with isolated temporary files only.
#include "install_paths.h"
#include "resolution_selection.h"
#include "settings_transfer_win32.h"
#include "change_review.h"
#include <cstdio>
namespace psuset
{
inline std::vector<Field> embedded_game_fields()
{
    HMODULE module = GetModuleHandleW(nullptr);
    HRSRC resource = FindResourceW(module, MAKEINTRESOURCEW(101), RT_RCDATA);
    HGLOBAL data = resource ? LoadResource(module, resource) : nullptr;
    const auto* raw = data ? static_cast<const char*>(LockResource(data)) : nullptr;
    const DWORD length = resource ? SizeofResource(module, resource) : 0;
    if (!raw || !length)
        throw std::runtime_error("Embedded game settings schema is missing");
    return parse_schema(std::string_view(raw, length));
}
namespace selftest
{
inline void require(bool ok, const char* detail)
{
    if (!ok)
        throw std::runtime_error(detail);
}
struct TempDirectory
{
    fs::path path;
    TempDirectory()
    {
        wchar_t dir[MAX_PATH]{}, name[MAX_PATH]{};
        DWORD n = GetTempPathW(MAX_PATH, dir);
        if (!n || n >= MAX_PATH || !GetTempFileNameW(dir, L"pst", 0, name))
            throw std::runtime_error("Cannot allocate self-test directory");
        if (!DeleteFileW(name) || !CreateDirectoryW(name, nullptr))
            throw std::runtime_error("Cannot create self-test directory");
        path = name;
    }
    ~TempDirectory()
    {
        std::error_code ec;
        fs::remove_all(path, ec);
    }
};
inline void write(const fs::path& path, const std::string& data)
{
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    f.write(data.data(), std::streamsize(data.size()));
    f.close();
    require(bool(f), "Fixture write failed");
    WritePrivateProfileStringW(nullptr, nullptr, nullptr, path.c_str());
}
inline size_t index(const Config& c, const char* key)
{
    for (size_t i = 0; i < c.fields.size(); ++i)
        if (c.fields[i].key == key)
            return i;
    throw std::runtime_error(std::string("Missing test key: ") + key);
}
inline void set(Config& c, const char* key, Value v)
{
    c.doc.draft[index(c, key)] = std::move(v);
}
inline Value get(const Config& c, const char* key)
{
    return c.doc.draft[index(c, key)];
}
inline void require_graphics_presentation(const Config& c)
{
    auto order = [&](const char* key, std::initializer_list<const char*> values)
    {
        const auto& f = c.fields[index(c, key)];
        require(f.choices.size() == values.size(), "Graphics choice count changed");
        size_t i = 0;
        for (const auto* v : values)
            require(f.choices[i++].value == v, "Graphics quality order lost on load");
    };
    order("MSAASamples", {"8", "4", "2"});
    order("AOPhases", {"4", "2", "1"});
    order("Bloom", {"1", "0"});
    require(c.fields[index(c, "Bloom")].note == "Adds a soft glow to bright highlights.", "Graphics help lost on load");
    require(c.fields[index(c, "MSAASamples")].defaults == "8" && c.fields[index(c, "AOPhases")].defaults == "2",
            "Graphics defaults changed");
}
inline bool idle()
{
    return false;
}
inline bool busy()
{
    return true;
}
inline unsigned probes;
inline bool late_busy()
{
    return ++probes > 1;
}
inline void rejected(Config& c, const char* message, Config::BusyProbe probe = idle)
{
    auto before = bytes(c.path);
    bool failed = false;
    try
    {
        c.save(probe);
    }
    catch (const std::exception& e)
    {
        failed = std::string(e.what()).find(message) != std::string::npos;
    }
    require(failed, "Expected save rejection was not observed");
    require(bytes(c.path) == before, "Rejected save changed original bytes");
    require(c.dirty(), "Rejected save lost draft");
}
inline void only_config_files(const fs::path& dir, const fs::path& first, const fs::path& second = {})
{
    size_t count = 0;
    for (const auto& entry : fs::directory_iterator(dir))
    {
        require(entry.is_regular_file() && (entry.path() == first || (!second.empty() && entry.path() == second)),
                "Unexpected backup or temporary file after save");
        ++count;
    }
    require(count == (second.empty() ? 1u : 2u), "Unexpected configuration file count");
}
inline std::string run()
{
    TempDirectory temp;
    Config g;
    g.path = temp.path / L"PsuIlluminus.ini";
    g.fields = embedded_game_fields();
    require(g.fields.size() == 74, "Original schema count");
    g.load();
    require(!g.doc.original && !g.dirty(), "Missing game INI must load without creating it");
    set(g, "RESOLUTION", "5");
    set(g, "PL_MOVE_F", "");
    g.save(idle);
    require(get(g, "RESOLUTION") == Value("5") && get(g, "PL_MOVE_F") == Value("") && !g.dirty(),
            "New file and explicit empty round-trip");
    require(!get(g, "PL_MOVE_B"), "Missing is distinct from empty");
    auto before = bytes(g.path);
    g.save(idle);
    require(bytes(g.path) == before, "No-op save modified file");
    require(WritePrivateProfileStringW(L"future", L"Opaque", L"KeepMe", g.path.c_str()) != 0,
            "Unknown fixture key write");
    WritePrivateProfileStringW(nullptr, nullptr, nullptr, g.path.c_str());
    g.load();
    before = bytes(g.path);
    set(g, "PL_MOVE_F", "W");
    g.save(idle);
    require(get(g, "PL_MOVE_F") == Value("W"), "Save/readback mismatch");
    only_config_files(temp.path, g.path);
    require(read_field(g.path, Field{"", "future", "Opaque", "", "", "", {}}) == Value("KeepMe"), "Unknown key lost");
    set(g, "PL_MOVE_F", {});
    g.save(idle);
    require(!get(g, "PL_MOVE_F"), "Unset did not remove key");
    set(g, "RESOLUTION", "4");
    g.doc.revert(equal);
    require(!g.dirty() && get(g, "RESOLUTION") == Value("5"), "Revert did not restore base");
    set(g, "RESOLUTION", "4");
    rejected(g, "Close PSU", busy);
    probes = 0;
    rejected(g, "File or game state changed", late_busy);
    require(WritePrivateProfileStringW(L"future", L"Opaque", L"External", g.path.c_str()) != 0,
            "External fixture write");
    WritePrivateProfileStringW(nullptr, nullptr, nullptr, g.path.c_str());
    rejected(g, "File changed on disk");
    g.load();
    g.doc.draft = binding_preset(g.fields, g.doc.draft, "Gamepad", 2);
    g.save(idle);
    require(get(g, "BUTTON_A") == Value("2") && get(g, "BUTTON_B") == Value("1"), "Controller preset round-trip");
    set(g, "BUTTON_A", "1");
    rejected(g, "Conflicting gamepad buttons");
    g.doc.revert(equal);
    set(g, "BUTTON_A", "0");
    rejected(g, "Enter and Cancel");
    g.doc.revert(equal);
    const std::wstring unicode = L"\xfeff[screen]\r\nRESOLUTION=5\r\n[future]\r\nOpaque=\u65e5\u672c\r\n";
    write(g.path, std::string(reinterpret_cast<const char*>(unicode.data()), unicode.size() * sizeof(wchar_t)));
    g.load();
    set(g, "RESOLUTION", "4");
    g.save(idle);
    require(read_field(g.path, Field{"", "future", "Opaque", "", "", "", {}}) == Value("\xe6\x97\xa5\xe6\x9c\xac"),
            "UTF-16 unknown value lost");
    Config p;
    p.path = temp.path / L"psu-fix.ini";
    p.plugin = true;
    p.load();
    require_graphics_presentation(p);
    require(!p.dirty() && !p.doc.original, "Presentation must not create plugin INI or draft changes");
    write(p.path, "[Features]\r\nUI=1\r\nFutureKey=opaque\r\n[Display]\r\nWidth=0\r\nHeight=0\r\n");
    p.load();
    require_graphics_presentation(p);
    before = bytes(p.path);
    set(p, "Width", "1600");
    rejected(p, "valid resolution override");
    set(p, "Height", "900");
    set(p, "AOPhases", "4");
    set(p, "RenderRate", "165");
    p.save(idle);
    require(get(p, "Width") == Value("1600") && get(p, "Height") == Value("900"), "Plugin round-trip");
    require_graphics_presentation(p);
    require(get(p, "AOPhases") == Value("4"), "Presentation changed stored value");
    only_config_files(temp.path, g.path, p.path);
    require(read_field(p.path, Field{"", "Features", "FutureKey", "", "", "", {}}) == Value("opaque"),
            "Plugin unknown key lost");
    set(p, "AOPhases", "3");
    rejected(p, "Invalid setting");
    p.doc.revert(equal);
    write(p.path, "[Features]\r\nUI=1\r\nUI=0\r\n");
    p.load();
    set(p, "Bloom", "1");
    rejected(p, "Plugin rejected configuration");
    const std::wstring bad = L"\xfeff[Features]\r\nUI=1\r\n";
    write(p.path, std::string(reinterpret_cast<const char*>(bad.data()), bad.size() * sizeof(wchar_t)));
    p.load();
    set(p, "Bloom", "1");
    rejected(p, "Plugin rejected configuration");
    // A malformed plugin candidate must not commit a valid native edit.
    g.load();
    set(g, "RESOLUTION", "5");
    const auto game_before = bytes(g.path);
    const auto plugin_before = bytes(p.path);
    bool pair_failed = false;
    try
    {
        save_pair(g, p, idle);
    }
    catch (const std::exception& e)
    {
        pair_failed = std::string(e.what()).find("Plugin rejected configuration") != std::string::npos;
    }
    require(pair_failed && bytes(g.path) == game_before && bytes(p.path) == plugin_before && g.dirty() && p.dirty(),
            "Pair preflight changed an original or lost a draft");
    write(p.path, "[Features]\r\nUI=1\r\n");
    p.load();
    set(p, "Bloom", "1");
    save_pair(g, p, idle);
    require(!g.dirty() && !p.dirty() && get(g, "RESOLUTION") == Value("5") && get(p, "Bloom") == Value("1"),
            "Pair commit failed");
    // Exercise the same selection model used by the GUI against actual INIs.
    auto select_size = [&](ResolutionSize size)
    {
        auto next = select_resolution(stock_modes, {get(g, "RESOLUTION"), get(p, "Width"), get(p, "Height")}, size);
        require(bool(next), "Resolution selection rejected a supported size");
        set(g, "RESOLUTION", next->slot);
        set(p, "Width", next->width);
        set(p, "Height", next->height);
        save_pair(g, p, idle);
        only_config_files(temp.path, g.path, p.path);
        require(requested_size(stock_modes, {get(g, "RESOLUTION"), get(p, "Width"), get(p, "Height")}) == size,
                "Selected resolution did not round-trip");
    };
    select_size({3840, 2160});
    require(get(g, "RESOLUTION") == Value("5") && get(p, "Width") == Value("3840") && get(p, "Height") == Value("2160"),
            "Extended resolution did not save all three values");
    select_size({800, 600});
    require(get(g, "RESOLUTION") == Value("1") && !get(p, "Width") && !get(p, "Height"),
            "Native mode did not clear override");
    // Repeated actual paired saves must not accumulate backups or temporary files.
    for (unsigned i = 0; i < 50; ++i)
    {
        set(g, "RESOLUTION", i % 2 ? "5" : "4");
        set(p, "Bloom", i % 2 ? "1" : "0");
        save_pair(g, p, idle);
        require(!g.dirty() && !p.dirty() && get(g, "RESOLUTION") == Value(i % 2 ? "5" : "4") &&
                    get(p, "Bloom") == Value(i % 2 ? "1" : "0"),
                "Repeated save/readback failed");
        only_config_files(temp.path, g.path, p.path);
        require_graphics_presentation(p);
    }
    // Legacy numbered profiles migrate in the draft only; verify actual Windows INI round-trip.
    const std::string guid = "1234567890abcdef1234567890abcdef", model = "Controller." + guid,
                      unit = model + ".serial.4142";
    const std::string legacy =
        "[ControllerProfiles]\r\nProfile1=" + guid +
        ",1,2,3,4,10,11,27,28,8,9,5,7,12,15,13,14,8,12,25,125,1,1,0,45\r\n[future]\r\nOpaque=KeepMe\r\n";
    write(p.path, legacy);
    p.load();
    require(p.dirty() && bytes(p.path) == Bytes(legacy), "Legacy migration must be staged, not written on load");
    auto legacy_index = psupad::profile_field(p.fields, "ControllerProfiles", "Profile1"),
         strength = psupad::profile_field(p.fields, model, "RumbleStrength");
    require(p.doc.base[legacy_index] && !p.doc.draft[legacy_index] && p.doc.draft[strength] == Value("45"),
            "Legacy profile migration draft");
    p.save(idle);
    require(!p.dirty() && !read_field(p.path, Field{"", "ControllerProfiles", "Profile1", "", "", "", {}}) &&
                read_field(p.path, Field{"", model, "RumbleStrength", "", "", "", {}}) == Value("45"),
            "Identity profile migration save");
    require(read_field(p.path, Field{"", "future", "Opaque", "", "", "", {}}) == Value("KeepMe"),
            "Migration must preserve unknown keys");
    psupad::add_fields(p.fields, unit);
    p.doc.base.resize(p.fields.size());
    p.doc.draft.resize(p.fields.size());
    p.doc.draft[psupad::profile_field(p.fields, unit, "Name")] = "Desk pad";
    p.doc.draft[psupad::profile_field(p.fields, unit, "RumbleStrength")] = "15";
    p.save(idle);
    require(!p.dirty() && read_field(p.path, Field{"", unit, "RumbleStrength", "", "", "", {}}) == Value("15") &&
                !read_field(p.path, Field{"", unit, "MoveDeadZone", "", "", "", {}}),
            "Individual override must save sparsely");
    const auto profile_saved = bytes(p.path);
    unsigned profile_flags = 0;
    require(profile_saved &&
                native_parser::parse_config(profile_saved->data(), unsigned(profile_saved->size()), &profile_flags),
            "Migrated profile parser");
    native_parser::CaIdentity identity{};
    native_parser::CaConfig policy;
    require(native_parser::ca_guid_parse(guid.data(), guid.data() + guid.size(), &identity.guid) != 0, "Fixture GUID");
    native_parser::ca_identity_serial(&identity, "AB");
    native_parser::ca_profile_resolve(&native_parser::ca_profiles, &identity, &native_parser::ca_config, &policy);
    require(policy.rumble_strength == 15 && policy.move_dead == 8, "Serial inherits model after actual save");
    const std::string formatted =
        "\xef\xbb\xbf; exact comment\r\n[Features] \r\n  UI = 1 \t\r\n[future]\nOpaque=日本語 # keep\n";
    write(p.path, formatted);
    p.load();
    set(p, "UI", "0");
    p.save(idle);
    const std::string formatted_expected =
        "\xef\xbb\xbf; exact comment\r\n[Features] \r\n  UI = 0 \t\r\n[future]\nOpaque=日本語 # keep\n";
    require(bytes(p.path) == Bytes(formatted_expected), "Plugin writer must preserve all unchanged bytes");
    only_config_files(temp.path, g.path, p.path);
    psupad::add_fields(p.fields, unit);
    p.doc.base.resize(p.fields.size());
    p.doc.draft.resize(p.fields.size());
    const std::string unicode_name = "日本語 🎮 \"pad\" #1";
    p.doc.draft[psupad::profile_field(p.fields, unit, "Name")] = unicode_name;
    p.save(idle);
    require(p.doc.draft[psupad::profile_field(p.fields, unit, "Name")] == Value(unicode_name),
            "UTF-8 profile name round trip");
    only_config_files(temp.path, g.path, p.path);
    write(p.path, "[Features]\r\nUI=1\r\n");
    p.load();
    // Prepared changes are invalidated if the draft changes before commit.
    set(p, "Bloom", "0");
    auto staged = p.prepare(idle);
    set(p, "AOPhases", "4");
    bool stale = false;
    const auto saved = bytes(p.path);
    try
    {
        p.commit(*staged, idle);
    }
    catch (const std::exception&)
    {
        stale = true;
    }
    require(stale && bytes(p.path) == saved && p.dirty(), "Changed draft incorrectly committed");
    // A successful prepared plugin save must publish the same dynamic schema,
    // values and exact byte snapshot as a fresh load, including deleted rows.
    p.doc.revert(equal);
    psupad::add_fields(p.fields, model);
    p.doc.base.resize(p.fields.size());
    p.doc.draft.resize(p.fields.size());
    p.doc.draft[psupad::profile_field(p.fields, model, "Name")] = "Prepared pad";
    p.doc.draft[psupad::profile_field(p.fields, model, "RumbleStrength")] = "15";
    auto prepared = p.prepare(idle);
    require(prepared && prepared->plugin_snapshot.has_value(), "Plugin snapshot was not prepared");
    p.commit(*prepared, idle);
    require(!prepared->plugin_snapshot && !p.dirty(), "Plugin snapshot not consumed or clean");
    Config reloaded = p;
    reloaded.load();
    require(p.doc.original == reloaded.doc.original && p.doc.base == reloaded.doc.base &&
                p.doc.draft == reloaded.doc.draft && p.fields.size() == reloaded.fields.size(),
            "Prepared snapshot differs from fresh load");
    for (size_t i = 0; i < p.fields.size(); ++i)
        require(p.fields[i].section == reloaded.fields[i].section && p.fields[i].key == reloaded.fields[i].key &&
                    p.fields[i].note == reloaded.fields[i].note,
                "Prepared schema differs from fresh load");
    for (size_t i = 0; i < p.fields.size(); ++i)
        if (p.fields[i].section == model)
            p.doc.draft[i].reset();
    p.save(idle);
    reloaded = p;
    reloaded.load();
    require(p.doc.base == reloaded.doc.base && p.doc.draft == reloaded.doc.draft &&
                p.fields.size() == reloaded.fields.size(),
            "Removed profile snapshot mismatch");
    require_graphics_presentation(p);
    // Select a second installation without writing or losing the current draft.
    const auto dir = temp.path / L"Another installation";
    fs::create_directory(dir);
    const auto exe = dir / L"PsuIlluminusOff.exe";
    const auto alt = dir / L"alternate.ini";
    const auto paths = installation(exe, alt);
    require(same_path(launcher_path(paths.executable), dir / L"online.exe"),
            "Original launcher must follow the installation");
    require(named(paths.plugin_ini, L"psu-fix.ini") && same_path(paths.plugin_ini, dir / L"psu-fix.ini"),
            "Adjacent plugin path");
    require(!launch_paths_match(paths, g.path) && launch_paths_match(paths, alt), "Alternate INI launch guard");
    require(!launcher_problem(paths, alt).empty(), "Missing launcher accepted");
    // Harmless fixture files only; never execute either file. The offline
    // executable may be modified, unknown, unreadable by the table reader,
    // or absent. None of these is a reason to disable the original launcher.
    {
        std::ofstream out(launcher_path(exe), std::ios::binary);
        out << "launcher fixture";
        require(bool(out), "Launcher fixture write failed");
    }
    require(launcher_problem(paths, alt).empty(), "Missing game executable blocked launcher");
    {
        std::ofstream out(exe, std::ios::binary);
        out << "modified game fixture";
        require(bool(out), "Game fixture write failed");
    }
    require(launcher_problem(paths, alt).empty(), "Unknown executable fingerprint/size blocked launcher");
    require(!launcher_problem(paths, g.path).empty(), "Alternate INI allowed launcher");
    fs::remove(launcher_path(exe));
    fs::remove(exe);
    require(!launcher_problem(paths, alt).empty(), "Removed launcher accepted");
    const auto parsed = parse_path_args({L"--game-exe", exe.wstring(), L"--game-ini", alt.wstring()}, {exe, g.path});
    require(same_path(parsed.executable, exe) && same_path(parsed.native_ini, alt), "Command line paths");
    auto rejects = [](auto action)
    {
        try
        {
            action();
            return false;
        }
        catch (const std::exception&)
        {
            return true;
        }
    };
    require(rejects([&] { installation(exe, paths.plugin_ini); }), "Aliased INIs accepted");
    require(rejects([&] { installation(dir / L"Option.exe", alt); }), "Unsupported executable name accepted");
    require(rejects([&] { parse_path_args({L"--game-ini"}, {exe, alt}); }), "Missing argument accepted");
    require(rejects([&] { parse_path_args({L"--game-ini", alt.wstring(), L"--game-ini", alt.wstring()}, {exe, alt}); }),
            "Repeated argument accepted");
    const auto old_game = g.path, old_plugin = p.path;
    const auto old_draft = p.doc.draft;
    fs::create_directory(paths.plugin_ini);
    require(rejects([&] { load_installation(g, p, paths); }), "Directory accepted as a config file");
    require(g.path == old_game && p.path == old_plugin && p.doc.draft == old_draft,
            "Failed path switch changed session");
    fs::remove(paths.plugin_ini);
    load_installation(g, p, paths);
    require(same_path(g.path, alt) && same_path(p.path, paths.plugin_ini) && !g.dirty() && !p.dirty(),
            "Path switch did not load both documents");
    require(!fs::exists(alt) && !fs::exists(paths.plugin_ini), "Path switch wrote configuration");
    require_graphics_presentation(p);
    // Portable transfer only stages known values, including sparse profiles.
    // Both live INIs must remain unchanged on success and on rejection.
    write(g.path, "[keyboard]\nPL_MOVE_F=W\n[future]\nKeep=Native\n");
    g.load();
    write(p.path, "[Features]\nBloom=0\n[future]\nKeep=Plugin\n");
    p.load();
    set(g, "PL_MOVE_F", "");
    set(p, "Bloom", "1");
    psupad::add_fields(p.fields, model);
    p.doc.base.resize(p.fields.size());
    p.doc.draft.resize(p.fields.size());
    p.doc.draft[psupad::profile_field(p.fields, model, "Name")] = "Portable pad";
    p.doc.draft[psupad::profile_field(p.fields, model, "RumbleStrength")] = "45";
    validate_transfer(g, p);
    const auto snapshot = encode_portable(portable_entries(g, p));
    const auto file = dir / L"Portable.psusettings";
    write_portable_file(file, snapshot);
    require(read_portable_file(file) == snapshot, "Portable snapshot byte round trip");
    require(rejects([&] { write_portable_file(file, "replacement"); }) && read_portable_file(file) == snapshot,
            "Export overwrote existing file");
    g.load();
    p.load();
    const auto before_native = bytes(g.path), before_plugin = bytes(p.path);
    // Opening and cancelling a preview cannot publish either draft.
    const auto preview_game = g.doc.draft, preview_plugin = p.doc.draft;
    const auto preview_fields = p.fields.size();
    {
        Config candidate_game = g, candidate_plugin = p;
        stage_transfer(candidate_game, candidate_plugin, decode_portable(read_portable_file(file)));
        require(!review_changes(g.doc.draft, candidate_game.doc.draft, p.doc.draft, candidate_plugin.doc.draft).empty(),
                "Import preview missed changed values");
        require(g.doc.draft == preview_game && p.doc.draft == preview_plugin && p.fields.size() == preview_fields,
                "Preview changed the live session");
        require(bytes(g.path) == before_native && bytes(p.path) == before_plugin, "Preview wrote live INIs");
    }
    require(g.doc.draft == preview_game && p.doc.draft == preview_plugin && p.fields.size() == preview_fields,
            "Cancelled preview changed session");
    Config candidate_game = g, candidate_plugin = p;
    stage_transfer(candidate_game, candidate_plugin, decode_portable(read_portable_file(file)));
    g = std::move(candidate_game);
    p = std::move(candidate_plugin);
    require(get(g, "PL_MOVE_F") == Value("") && get(p, "Bloom") == Value("1"), "Imported native/plugin values");
    require(p.doc.draft[psupad::profile_field(p.fields, model, "Name")] == Value("Portable pad") &&
                p.doc.draft[psupad::profile_field(p.fields, model, "RumbleStrength")] == Value("45"),
            "Imported sparse profile");
    require(bytes(g.path) == before_native && bytes(p.path) == before_plugin, "Import committed INIs");
    const auto imported_game = g.doc.draft, imported_plugin = p.doc.draft;
    require(
        rejects(
            [&]
            { stage_transfer(g, p, {{false, "keyboard", "PL_MOVE_F", "W"}, {true, "Graphics", "MSAASamples", "3"}}); }),
        "Invalid transfer field accepted");
    require(rejects(
                [&]
                {
                    stage_transfer(g, p,
                                   {{false, "keyboard", "PL_MOVE_F", "W"},
                                    {true, "Display", "Width", "1920"},
                                    {true, "Display", "Height", "720"}});
                }),
            "Invalid transfer resolution pair accepted");
    require(g.doc.draft == imported_game && p.doc.draft == imported_plugin && bytes(g.path) == before_native &&
                bytes(p.path) == before_plugin,
            "Rejected import changed session or files");
    save_pair(g, p, idle);
    require(!g.dirty() && !p.dirty() &&
                read_field(g.path, Field{"", "future", "Keep", "", "", "", {}}) == Value("Native") &&
                read_field(p.path, Field{"", "future", "Keep", "", "", "", {}}) == Value("Plugin"),
            "Transfer save failed or lost unknown values");
    return "PASS: portable snapshot transfer and rejection, graphics presentation across load/save/switch, embedded "
           "schema, missing/empty/unset, game and plugin saves, 50 paired saves without backup or temporary file "
           "accumulation, unknown keys, UTF-16 game values, process and stale-file guards, controller conflicts, "
           "invalid plugin INI rejection, two-file preflight and prepared draft guard, installation path selection and "
           "failed-switch isolation.\nNo real game settings were accessed.";
}
} // namespace selftest
} // namespace psuset
