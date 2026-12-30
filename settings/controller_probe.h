#pragma once
#include "controller_capture.h"
#include "controller_devices.h"
#include <cstdio>
#include <windows.h>
#include <filesystem>
#include <fstream>
#include <array>
#include <utility>
namespace psupad
{
namespace fs = std::filesystem;
struct Sample
{
    std::array<unsigned char, 26> buttons{};
    std::array<short, 6> axes{};
};
struct Guid
{
    unsigned char data[16];
};
static_assert(sizeof(Guid) == 16);
inline constexpr wchar_t mapping_file[] = L"psu-controller-mappings.txt";
inline std::string read_mappings(const fs::path& path)
{
    if (!fs::exists(path))
        return {};
    if (fs::file_size(path) > 65536)
        throw std::runtime_error("Mapping database is too large.");
    std::ifstream in(path, std::ios::binary);
    std::string out(65537, '\0');
    in.read(out.data(), out.size());
    if (in.bad() || !in.eof() || in.gcount() > 65536)
        throw std::runtime_error("Cannot read mapping database.");
    out.resize(size_t(in.gcount()));
    return out;
}
inline void save_mappings(const fs::path& path, const std::string& old, const std::string& next)
{
    wchar_t tmp[MAX_PATH]{};
    if (!GetTempFileNameW(path.parent_path().c_str(), L"pad", 0, tmp))
        throw std::runtime_error("Cannot create mapping temporary file.");
    try
    {
        std::ofstream out(fs::path(tmp), std::ios::binary | std::ios::trunc);
        out.write(next.data(), next.size());
        out.close();
        if (!out)
            throw std::runtime_error("Cannot write mapping database.");
        if (read_mappings(path) != old)
            throw std::runtime_error("Mapping database changed on disk; retry.");
        if (!MoveFileExW(tmp, path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            throw std::runtime_error("Cannot replace mapping database.");
    }
    catch (...)
    {
        DeleteFileW(tmp);
        throw;
    }
}
class Probe
{
    bool pulse_active = false;
    HMODULE dll = nullptr;
    void* pad = nullptr;
    void* raw = nullptr;
    bool initialized = false, scanned = false;
    std::uint32_t last_scan = 0;
    bool metadata_dirty = false, first_poll = true;
    std::string device_guid, device_serial;
    RawLayout device_layout{};
    template <class T> void load(T& p, const char* name)
    {
        p = reinterpret_cast<T>(GetProcAddress(dll, name));
        if (!p)
            throw std::runtime_error(std::string("SDL3 missing export: ") + name);
    }
    bool(__cdecl* init)(std::uint32_t) = nullptr;
    void(__cdecl* quit)(std::uint32_t) = nullptr;
    bool(__cdecl* hint)(const char*, const char*) = nullptr;
    void(__cdecl* update)() = nullptr;
    void(__cdecl* events)(bool) = nullptr, (__cdecl * joystick_events)(bool) = nullptr;
    std::uint32_t*(__cdecl* list)(int*) = nullptr;
    void(__cdecl* free_list)(void*) = nullptr;
    const char*(__cdecl* name)(std::uint32_t) = nullptr;
    bool(__cdecl* is_gamepad)(std::uint32_t) = nullptr;
    void*(__cdecl* open_pad)(std::uint32_t) = nullptr;
    void(__cdecl* close_pad)(void*) = nullptr;
    bool(__cdecl* pad_connected)(void*) = nullptr;
    short(__cdecl* axis)(void*, int) = nullptr;
    bool(__cdecl* button)(void*, int) = nullptr;
    void*(__cdecl* open_raw)(std::uint32_t) = nullptr;
    void(__cdecl* close_raw)(void*) = nullptr;
    bool(__cdecl* raw_connected)(void*) = nullptr;
    int(__cdecl* num_buttons)(void*) = nullptr, (__cdecl * num_axes)(void*) = nullptr,
                 (__cdecl * num_hats)(void*) = nullptr;
    bool(__cdecl* raw_button)(void*, int) = nullptr;
    short(__cdecl* raw_axis)(void*, int) = nullptr;
    unsigned char(__cdecl* raw_hat)(void*, int) = nullptr;
    Guid(__cdecl* guid)(std::uint32_t) = nullptr;
    void(__cdecl* guid_string)(Guid, char*, int) = nullptr;
    const char*(__cdecl* serial)(void*) = nullptr;
    bool(__cdecl* rumble)(void*, unsigned short, unsigned short, std::uint32_t) = nullptr;
    int(__cdecl* add_mapping)(const char*) = nullptr, (__cdecl * add_file)(const char*) = nullptr;

  public:
    std::vector<Device> devices;
    std::uint32_t selected = 0;
    Capture capture;
    Sample sample;
    std::string error;
    fs::path database;
    ~Probe()
    {
        close();
    }
    Probe() = default;
    Probe(const Probe&) = delete;
    Probe& operator=(const Probe&) = delete;
    bool ready() const
    {
        return initialized;
    }
    bool mapped() const
    {
        return pad != nullptr;
    }
    bool unmapped() const
    {
        return raw != nullptr;
    }
    void stop_pulse()
    {
        if (pulse_active && pad && rumble)
            rumble(pad, 0, 0, 0);
        pulse_active = false;
    }
    bool test_pulse(unsigned short amplitude)
    {
        stop_pulse();
        if (!amplitude || !pad || !rumble || !pad_connected(pad))
            return false;
        pulse_active = rumble(pad, amplitude, amplitude, 250);
        return pulse_active;
    }
    void select(std::uint32_t id)
    {
        capture.cancel();
        stop_pulse();
        if (pad)
            close_pad(pad);
        if (raw)
            close_raw(raw);
        pad = raw = nullptr;
        selected = 0;
        sample = {};
        device_guid.clear();
        device_serial.clear();
        device_layout = {};
        if (!id || !initialized)
            return;
        if (is_gamepad(id))
            pad = open_pad(id);
        else
            raw = open_raw(id);
        if (pad || raw)
        {
            selected = id;
            char s[33]{};
            guid_string(guid(id), s, 33);
            device_guid = s;
            if (pad && serial)
            {
                const char* value = serial(pad);
                if (value)
                    device_serial = value;
            }
            if (raw)
                device_layout = {unsigned(std::max(0, num_buttons(raw))), unsigned(std::max(0, num_axes(raw))),
                                 unsigned(std::max(0, num_hats(raw)))};
        }
        else
            error = "Cannot open selected controller.";
    }
    void close()
    {
        select(0);
        devices.clear();
        if (initialized)
        {
            quit(0x2000u);
            initialized = false;
        }
        if (dll)
        {
            FreeLibrary(dll);
            dll = nullptr;
        }
        scanned = false;
        metadata_dirty = false;
        first_poll = true;
    }
    bool start(const fs::path& dir)
    {
        close();
        error.clear();
        database = dir / mapping_file;
        const auto started = GetTickCount();
        try
        {
            dll = LoadLibraryW((dir / L"SDL3.dll").c_str());
            if (!dll)
            {
                const auto code = GetLastError();
                throw std::runtime_error("Cannot load x86 SDL3.dll from the game directory (Win32 error " +
                                         std::to_string(code) + ").");
            }
#define PAD_LOAD(field, entry) load(field, entry)
            const auto loaded = GetTickCount();
            PAD_LOAD(init, "SDL_InitSubSystem");
            PAD_LOAD(quit, "SDL_QuitSubSystem");
            PAD_LOAD(hint, "SDL_SetHint");
            PAD_LOAD(update, "SDL_UpdateGamepads");
            PAD_LOAD(events, "SDL_SetGamepadEventsEnabled");
            PAD_LOAD(joystick_events, "SDL_SetJoystickEventsEnabled");
            PAD_LOAD(list, "SDL_GetJoysticks");
            PAD_LOAD(free_list, "SDL_free");
            PAD_LOAD(name, "SDL_GetJoystickNameForID");
            PAD_LOAD(is_gamepad, "SDL_IsGamepad");
            PAD_LOAD(open_pad, "SDL_OpenGamepad");
            PAD_LOAD(close_pad, "SDL_CloseGamepad");
            PAD_LOAD(pad_connected, "SDL_GamepadConnected");
            PAD_LOAD(axis, "SDL_GetGamepadAxis");
            PAD_LOAD(button, "SDL_GetGamepadButton");
            PAD_LOAD(open_raw, "SDL_OpenJoystick");
            PAD_LOAD(close_raw, "SDL_CloseJoystick");
            PAD_LOAD(raw_connected, "SDL_JoystickConnected");
            PAD_LOAD(num_buttons, "SDL_GetNumJoystickButtons");
            PAD_LOAD(num_axes, "SDL_GetNumJoystickAxes");
            PAD_LOAD(num_hats, "SDL_GetNumJoystickHats");
            PAD_LOAD(raw_button, "SDL_GetJoystickButton");
            PAD_LOAD(raw_axis, "SDL_GetJoystickAxis");
            PAD_LOAD(raw_hat, "SDL_GetJoystickHat");
            PAD_LOAD(guid, "SDL_GetJoystickGUIDForID");
            PAD_LOAD(guid_string, "SDL_GUIDToString");
            PAD_LOAD(add_mapping, "SDL_AddGamepadMapping");
            PAD_LOAD(add_file, "SDL_AddGamepadMappingsFromFile");
#undef PAD_LOAD
            serial = reinterpret_cast<decltype(serial)>(GetProcAddress(dll, "SDL_GetGamepadSerial"));
            rumble = reinterpret_cast<decltype(rumble)>(GetProcAddress(dll, "SDL_RumbleGamepad"));
            hint("SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS", "1");
            const auto init_started = GetTickCount();
            if (!init(0x2000u))
                throw std::runtime_error("SDL3 gamepad initialization failed.");
            initialized = true;
            const auto init_finished = GetTickCount();
            events(false);
            joystick_events(false);
            if (fs::exists(database))
            {
                read_mappings(database);
                if (add_file(database.u8string().c_str()) < 0)
                    throw std::runtime_error("Cannot load saved SDL controller mappings.");
            }
            char timing[192]{};
            std::snprintf(timing, sizeof(timing),
                          "PSU Settings SDL3: load %lu ms, exports %lu ms, init %lu ms, mappings/setup %lu ms\n",
                          static_cast<unsigned long>(loaded - started),
                          static_cast<unsigned long>(init_started - loaded),
                          static_cast<unsigned long>(init_finished - init_started),
                          static_cast<unsigned long>(GetTickCount() - init_finished));
            OutputDebugStringA(timing);
            return true;
        }
        catch (const std::exception& e)
        {
            close();
            error = e.what();
            return false;
        }
    }
    void poll(std::uint32_t now, bool focus)
    {
        if (!initialized)
            return;
        if (!focus)
        {
            capture.cancel();
            stop_pulse();
            sample = {};
            return;
        }
        const auto started = GetTickCount();
        update();
        if ((pad && !pad_connected(pad)) || (raw && !raw_connected(raw)))
        {
            select(0);
            scanned = false;
        }
        if (!scanned || now - last_scan >= 250)
        {
            scanned = true;
            last_scan = now;
            int n = 0;
            auto ids = list(&n);
            if (ids)
            {
                try
                {
                    refresh_devices(devices, ids, n, metadata_dirty,
                                    [&](std::uint32_t id)
                                    {
                                        const char* label = name(id);
                                        return Device{id, label ? label : "Unknown controller", is_gamepad(id)};
                                    });
                }
                catch (...)
                {
                    free_list(ids);
                    throw;
                }
                free_list(ids);
                metadata_dirty = false;
                if (selected &&
                    std::none_of(devices.begin(), devices.end(), [&](const Device& d) { return d.id == selected; }))
                    select(0);
                if (!selected && !devices.empty())
                    select(devices.front().id);
            }
        }
        sample = {};
        if (pad)
        {
            for (int i = 0; i < 26; ++i)
                sample.buttons[i] = button(pad, i);
            for (int i = 0; i < 6; ++i)
                sample.axes[i] = axis(pad, i);
        }
        if (first_poll)
        {
            first_poll = false;
            char timing[128]{};
            std::snprintf(timing, sizeof(timing),
                          "PSU Settings SDL3: first update/scan/open/sample %lu ms, %u devices\n",
                          static_cast<unsigned long>(GetTickCount() - started), static_cast<unsigned>(devices.size()));
            OutputDebugStringA(timing);
        }
    }
    RawLayout layout() const
    {
        return device_layout;
    }
    bool raw_down(unsigned n) const
    {
        return raw && raw_button(raw, int(n));
    }
    short raw_value(unsigned n) const
    {
        return raw ? raw_axis(raw, int(n)) : 0;
    }
    unsigned raw_direction(unsigned n) const
    {
        return raw ? raw_hat(raw, int(n)) : 0;
    }
    const std::string& selected_serial() const
    {
        return device_serial;
    }
    const std::string& selected_guid() const
    {
        return device_guid;
    }
    void install(const std::string& line)
    {
        if (!raw || line.substr(0, 32) != selected_guid())
            throw std::runtime_error("Controller changed; remap the selected device.");
        auto old = read_mappings(database);
        auto next = upsert(old, line);
        auto id = selected;
        if (add_mapping(line.c_str()) < 0)
            throw std::runtime_error("SDL rejected the mapping.");
        try
        {
            save_mappings(database, old, next);
        }
        catch (...)
        {
            close();
            throw;
        }
        select(id);
        scanned = false;
        metadata_dirty = true;
    }
};
} // namespace psupad
