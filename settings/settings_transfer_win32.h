#pragma once
// Included after Config and install_paths.h. File transfer is independent of
// the installation paths and never commits either game configuration.
#include "portable_settings.h"

namespace psuset
{
inline std::vector<PortableEntry> portable_entries(const Config& game, const Config& plugin)
{
    std::vector<PortableEntry> out;
    for (const auto* c : {&game, &plugin})
        for (size_t i = 0; i < c->fields.size(); ++i)
        {
            const auto& f = c->fields[i];
            const auto& v = c->doc.draft[i];
            if (!portable_field(f.section, f.key))
                continue;
            if (c->plugin && f.section.rfind("Controller.", 0) == 0 &&
                !psupad::active(c->fields, c->doc.draft, f.section))
                continue;
            if (!allowed(f, v))
                throw std::runtime_error("Unsupported value in " + f.label + "; correct it before exporting.");
            out.push_back({c->plugin, f.section, f.key, v});
        }
    return out;
}
inline void validate_transfer(const Config& game, const Config& plugin)
{
    bool pad_changed = false;
    for (size_t i = 0; i < game.fields.size(); ++i)
        if (game.fields[i].page == "Gamepad")
            pad_changed |= game.doc.base[i] != game.doc.draft[i];
    if (pad_changed)
        validate_gamepad(game.fields, game.doc.draft);
    std::vector<IniEdit> edits;
    for (size_t i = 0; i < plugin.fields.size(); ++i)
        if (plugin.doc.base[i] != plugin.doc.draft[i])
        {
            const auto& f = plugin.fields[i];
            edits.push_back({f.section, f.key, plugin.doc.draft[i]});
        }
    const auto candidate = PluginIniWriter(plugin.doc.original.value_or("")).apply(edits);
    unsigned flags = 0;
    if (!native_parser::parse_config(candidate.data(), unsigned(candidate.size()), &flags))
        throw std::runtime_error("Imported settings fail the game configuration checks.");
    const PluginIni parsed(candidate);
    if (parsed.error)
        throw std::runtime_error("Imported plugin INI readback failed.");
    for (const auto& e : edits)
        if (parsed.get(e.section, e.key) != e.value)
            throw std::runtime_error("Imported value cannot round-trip: " + e.key);
}
inline void stage_transfer(Config& game, Config& plugin, const std::vector<PortableEntry>& entries)
{
    Config next_game = game, next_plugin = plugin;
    for (const auto& e : entries)
    {
        if (!portable_field(e.section, e.key))
            throw std::runtime_error("Unsupported transfer setting: " + e.key);
        auto& c = e.plugin ? next_plugin : next_game;
        if (e.plugin && e.section.rfind("Controller.", 0) == 0)
        {
            native_parser::CaIdentity id{};
            if (!psupad::identity(e.section, id) || psupad::section_name(id) != e.section)
                throw std::runtime_error("Invalid controller profile identity.");
            psupad::add_fields(c.fields, e.section);
            c.doc.base.resize(c.fields.size());
            c.doc.draft.resize(c.fields.size());
        }
        const auto i = psupad::profile_field(c.fields, e.section, e.key);
        if (i == c.fields.size() || !allowed(c.fields[i], e.value))
            throw std::runtime_error("Unsupported setting or value: " + e.section + "/" + e.key);
        c.doc.draft[i] = e.value;
    }
    validate_transfer(next_game, next_plugin);
    game = std::move(next_game);
    plugin = std::move(next_plugin);
}
inline std::string read_portable_file(const fs::path& path)
{
    const auto size = fs::file_size(path);
    if (size > portable_cap)
        throw std::runtime_error("Settings import exceeds size limit.");
    std::ifstream in(path, std::ios::binary);
    if (!in)
        throw std::runtime_error("Cannot open settings import.");
    try
    {
        return read_exact_bytes(in, size_t(size));
    }
    catch (const std::exception&)
    {
        throw std::runtime_error("Settings snapshot changed or could not be read.");
    }
}
inline void write_portable_file(const fs::path& path, const std::string& text)
{
    // Explicit export creates one new file, never overwrites an existing
    // configuration or follows an existing hard link/reparse point.
    if (fs::exists(path))
        throw std::runtime_error("Choose a new export filename; existing files are not overwritten.");
    if (path.parent_path().native().size() > MAX_PATH - 14)
        throw std::runtime_error("Export directory path is too long.");
    wchar_t name[MAX_PATH]{};
    if (!GetTempFileNameW(path.parent_path().c_str(), L"psu", 0, name))
        throw std::runtime_error("Cannot create export.");
    const fs::path temp(name);
    struct Cleanup
    {
        fs::path path;
        ~Cleanup()
        {
            std::error_code ec;
            fs::remove(path, ec);
        }
    } cleanup{temp};
    std::ofstream out(temp, std::ios::binary | std::ios::trunc);
    out.write(text.data(), std::streamsize(text.size()));
    out.close();
    if (!out || bytes(temp) != Bytes(text))
        throw std::runtime_error("Export write verification failed.");
    if (!MoveFileW(temp.c_str(), path.c_str()))
        throw std::runtime_error("Could not create export; choose a new filename.");
}
} // namespace psuset
