#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <tlhelp32.h>
#include <filesystem>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <system_error>
#include <vector>
#include "../third_party/shaderwall-ui/ui_document.h"
#include "schema.h"
#include "graphics_options.h"
#include "win32_text.h"
#include "stream_bytes.h"

namespace fs = std::filesystem;
namespace native_parser
{
using u32 = unsigned int;
using u8 = unsigned char;
#define HOST_TEST
#include "../core/config.inc"
#undef HOST_TEST
} // namespace native_parser
#include "controller_profile_model.h"
#include "plugin_ini_writer.h"
#include "config_snapshot.h"
using Values = std::vector<psuset::Value>;
using Bytes = std::optional<std::string>;
static Bytes bytes(const fs::path& p)
{
    if (!fs::exists(p))
        return {};
    std::ifstream f(p, std::ios::binary);
    if (!f)
        throw std::runtime_error("Cannot read configuration");
    return psuset::read_stream_bytes(f);
}
static psuset::Value read_field(const fs::path& p, const psuset::Field& f)
{
    constexpr wchar_t missing[] = L"{PSU-SETTING-NOT-PRESENT-16A9}";
    wchar_t buf[4096]{};
    auto n = GetPrivateProfileStringW(wide(f.section).c_str(), wide(f.key).c_str(), missing, buf, 4096, p.c_str());
    if (n >= 4095)
        throw std::runtime_error("Value too long");
    if (std::wstring(buf, n) == missing)
        return {};
    return utf8(std::wstring(buf, n));
}
static bool game_running()
{
    HANDLE h = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (h == INVALID_HANDLE_VALUE)
        throw std::runtime_error("Cannot check running game processes");
    PROCESSENTRY32W e{};
    e.dwSize = sizeof(e);
    if (!Process32FirstW(h, &e))
    {
        CloseHandle(h);
        throw std::runtime_error("Cannot enumerate processes");
    }
    bool found = false;
    do
    {
        if (_wcsnicmp(e.szExeFile, L"PsuIlluminus", 12) == 0 || _wcsicmp(e.szExeFile, L"option.exe") == 0 ||
            _wcsicmp(e.szExeFile, L"online.exe") == 0)
        {
            found = true;
            break;
        }
    } while (Process32NextW(h, &e));
    const DWORD error = GetLastError();
    CloseHandle(h);
    if (!found && error != ERROR_NO_MORE_FILES)
        throw std::runtime_error("Process enumeration failed");
    return found;
}
static bool equal(const Values& a, const Values& b)
{
    return a == b;
}
struct Config
{
    fs::path path;
    std::vector<psuset::Field> fields;
    swui::Document<Values> doc;
    bool plugin = false;
    // Production always uses game_running. Tests may supply a deterministic
    // process probe only for newly created temporary fixtures.
    using BusyProbe = bool (*)();
    bool dirty() const
    {
        return doc.dirty(equal);
    }
    void publish(psuset::ConfigSnapshot next)
    {
        fields = std::move(next.fields);
        doc = std::move(next.doc);
    }
    void load()
    {
        const auto before = bytes(path);
        auto read = [&](const psuset::Field& f) { return read_field(path, f); };
        auto next = plugin ? psuset::make_plugin_snapshot(before, psuset::PluginIni(before.value_or("")), read)
                           : psuset::make_config_snapshot(fields, before, read);
        if (before != bytes(path))
            throw std::runtime_error("File changed while reading; reload");
        publish(std::move(next));
    }
    void validate_draft(BusyProbe busy = game_running)
    {
        if (!dirty())
            return;
        if (busy())
            throw std::runtime_error("Close PSU, its launcher and its original options utility first.");
        if (bytes(path) != doc.original)
            throw std::runtime_error("File changed on disk; reload before saving.");
        for (size_t i = 0; i < fields.size(); ++i)
            if (doc.base[i] != doc.draft[i] && !psuset::allowed(fields[i], doc.draft[i]))
                throw std::runtime_error("Invalid setting: " + fields[i].label);
        if (!plugin)
        {
            bool changed = false;
            for (size_t i = 0; i < fields.size(); ++i)
                if (fields[i].page == "Gamepad")
                    changed |= doc.draft[i] != doc.base[i];
            if (changed)
                psuset::validate_gamepad(fields, doc.draft);
        }
        if (plugin)
        {
            psuset::Value width, height;
            for (size_t i = 0; i < fields.size(); ++i)
                if (psuset::display_dimension(fields[i]))
                {
                    if (fields[i].key == "Width")
                        width = doc.draft[i];
                    else
                        height = doc.draft[i];
                }
            if (!psuset::valid_display_pair(width, height))
                throw std::runtime_error("Use a valid resolution override, or disable it.");
        }
    }
    struct Prepared
    {
        fs::path target, temp;
        Bytes original, candidate;
        Values draft;
        std::optional<psuset::ConfigSnapshot> plugin_snapshot;
        ~Prepared()
        {
            std::error_code ec;
            fs::remove(temp, ec);
        }
        Prepared() = default;
        Prepared(const Prepared&) = delete;
        Prepared& operator=(const Prepared&) = delete;
    };
    std::unique_ptr<Prepared> prepare(BusyProbe busy = game_running)
    {
        if (!dirty())
            return {};
        validate_draft(busy);
        auto staged = std::make_unique<Prepared>();
        staged->target = path;
        staged->original = doc.original;
        staged->draft = doc.draft;
        fs::create_directories(path.parent_path());
        wchar_t name[MAX_PATH]{};
        if (!GetTempFileNameW(path.parent_path().c_str(), L"psu", 0, name))
            throw std::runtime_error("Cannot create temporary configuration");
        staged->temp = name;
        const auto& temp = staged->temp;
        if (plugin)
        {
            std::vector<psuset::IniEdit> edits;
            for (size_t i = 0; i < fields.size(); ++i)
                if (doc.base[i] != doc.draft[i])
                    edits.push_back({fields[i].section, fields[i].key, doc.draft[i]});
            auto candidate = psuset::PluginIniWriter(doc.original.value_or("")).apply(edits);
            std::ofstream out(temp, std::ios::binary | std::ios::trunc);
            out.write(candidate.data(), std::streamsize(candidate.size()));
            out.close();
            if (!out)
                throw std::runtime_error("Cannot write plugin configuration");
        }
        else
        {
            if (doc.original)
                fs::copy_file(path, temp, fs::copy_options::overwrite_existing);
            for (size_t i = 0; i < fields.size(); ++i)
                if (doc.base[i] != doc.draft[i])
                {
                    const auto& f = fields[i];
                    const auto& v = doc.draft[i];
                    auto value = v ? wide(*v) : std::wstring();
                    if (!WritePrivateProfileStringW(wide(f.section).c_str(), wide(f.key).c_str(),
                                                    v ? value.c_str() : nullptr, temp.c_str()))
                        throw std::runtime_error("Cannot write " + f.key);
                }
            WritePrivateProfileStringW(nullptr, nullptr, nullptr, temp.c_str());
        }
        const auto next = bytes(temp);
        if (!next)
            throw std::runtime_error("Temporary file disappeared");
        std::optional<psuset::PluginIni> parsed;
        if (plugin)
        {
            unsigned flags = 0;
            if (next->size() > FEATURE_CONFIG_CAP)
                throw std::runtime_error("Plugin INI exceeds its startup size limit.");
            if (!native_parser::parse_config(next->data(), unsigned(next->size()), &flags))
                throw std::runtime_error("Plugin rejected configuration. Check display dimensions and values.");
            parsed.emplace(*next);
            if (parsed->error)
                throw std::runtime_error("Plugin INI readback failed.");
        }
        for (size_t i = 0; i < fields.size(); ++i)
        {
            const auto& f = fields[i];
            if ((parsed ? parsed->get(f.section, f.key) : read_field(temp, f)) != doc.draft[i])
                throw std::runtime_error("Readback mismatch: " + f.key);
        }
        // Plugin candidates have already passed the real parser and all known
        // field readbacks. Build the exact post-save document before replacing
        // either file, including rebuilt profile identities and presentation.
        if (parsed)
            staged->plugin_snapshot.emplace(psuset::make_plugin_snapshot(next, *parsed, [&](const psuset::Field& f)
                                                                         { return read_field(temp, f); }));
        staged->candidate = next;
        return staged;
    }
    void check(const Prepared& staged, BusyProbe busy = game_running) const
    {
        if (path != staged.target || doc.original != staged.original || doc.draft != staged.draft ||
            bytes(path) != staged.original || bytes(staged.temp) != staged.candidate || busy())
            throw std::runtime_error("File or game state changed while saving; original preserved.");
    }
    void commit(Prepared& staged, BusyProbe busy = game_running)
    {
        if (plugin && !staged.plugin_snapshot)
            throw std::runtime_error("Missing prepared plugin state.");
        check(staged, busy);
        const auto& temp = staged.temp;
        if (doc.original)
        {
            // Replace atomically without creating a persistent backup file.
            if (!ReplaceFileW(path.c_str(), temp.c_str(), nullptr, 0, nullptr, nullptr))
                throw std::runtime_error("Cannot replace configuration; check file access.");
        }
        else if (!MoveFileW(temp.c_str(), path.c_str()))
            throw std::runtime_error("Cannot create configuration.");
        if (plugin)
        {
            psuset::require_committed_bytes(bytes(path), staged.candidate);
            publish(std::move(*staged.plugin_snapshot));
            staged.plugin_snapshot.reset();
        }
        else
        {
            // Keep native target-path Win32 profile readback; the temporary
            // file's lexical bytes cannot replace Windows profile semantics.
            WritePrivateProfileStringW(nullptr, nullptr, nullptr, path.c_str());
            load();
        }
    }
    void save(BusyProbe busy = game_running)
    {
        if (auto staged = prepare(busy))
            commit(*staged, busy);
    }
};
// Both candidates must pass actual profile round-trip and parser validation
// before either file is replaced. Each replacement is independently atomic;
// a later I/O failure can still leave the first replacement committed.
static void save_pair(Config& first, Config& second, Config::BusyProbe busy = game_running)
{
    if (first.path == second.path)
        throw std::runtime_error("Settings paths must be distinct.");
    auto a = first.prepare(busy), b = second.prepare(busy);
    if (a)
        first.check(*a, busy);
    if (b)
        second.check(*b, busy);
    if (a)
        first.commit(*a, busy);
    if (b)
        second.commit(*b, busy);
}
