#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <string>
#include <utility>
#include "monitor_modes.h"

namespace psuset
{
struct MonitorInfo
{
    HMONITOR handle = nullptr;
    std::wstring device, name;
    bool primary = false, loaded = false, mirrored = false;
    MonitorSize desktop, preferred;
    unsigned desktop_hz = 0;
    std::vector<MonitorMode> modes;
};
class MonitorCatalog
{
    bool dirty = true;
    std::wstring chosen;
    std::vector<MonitorInfo> monitors;
    static BOOL CALLBACK collect(HMONITOR handle, HDC, LPRECT, LPARAM arg)
    {
        auto& out = *reinterpret_cast<std::vector<MonitorInfo>*>(arg);
        MONITORINFOEXW info{};
        info.cbSize = sizeof(info);
        if (!GetMonitorInfoW(handle, &info))
            return TRUE;
        try
        {
            MonitorInfo m;
            m.handle = handle;
            m.device = info.szDevice;
            m.name = m.device;
            m.primary = (info.dwFlags & MONITORINFOF_PRIMARY) != 0;
            out.push_back(std::move(m));
            return TRUE;
        }
        catch (...)
        {
            return FALSE;
        }
    }
    // Resolve Windows' preferred target mode, not the registry's last mode.
    // A mirrored logical display may have several physical targets: show
    // a shared preferred size only when all targets agree.
    void preferred_modes()
    {
        for (int attempt = 0; attempt < 3; ++attempt)
        {
            UINT32 paths = 0, modes = 0;
            if (GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, &paths, &modes) != ERROR_SUCCESS || !paths)
                return;
            if (paths > 1024 || modes > 4096)
                return;
            std::vector<DISPLAYCONFIG_PATH_INFO> path(paths);
            std::vector<DISPLAYCONFIG_MODE_INFO> mode(modes);
            const LONG result =
                QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, &paths, path.data(), &modes, mode.data(), nullptr);
            if (result == ERROR_INSUFFICIENT_BUFFER)
                continue;
            if (result != ERROR_SUCCESS)
                return;
            std::vector<unsigned> seen(monitors.size());
            for (UINT32 i = 0; i < paths; ++i)
            {
                const auto& p = path[i];
                DISPLAYCONFIG_SOURCE_DEVICE_NAME source{};
                source.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME;
                source.header.size = sizeof(source);
                source.header.adapterId = p.sourceInfo.adapterId;
                source.header.id = p.sourceInfo.id;
                if (DisplayConfigGetDeviceInfo(&source.header) != ERROR_SUCCESS)
                    continue;
                auto it = std::find_if(monitors.begin(), monitors.end(),
                                       [&](const MonitorInfo& m) { return m.device == source.viewGdiDeviceName; });
                if (it == monitors.end())
                    continue;
                DISPLAYCONFIG_TARGET_PREFERRED_MODE preferred{};
                preferred.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_PREFERRED_MODE;
                preferred.header.size = sizeof(preferred);
                preferred.header.adapterId = p.targetInfo.adapterId;
                preferred.header.id = p.targetInfo.id;
                MonitorSize size{};
                if (DisplayConfigGetDeviceInfo(&preferred.header) == ERROR_SUCCESS)
                    size = {preferred.width, preferred.height};
                const size_t index = size_t(it - monitors.begin());
                if (!seen[index]++)
                {
                    it->preferred = size;
                    DISPLAYCONFIG_TARGET_DEVICE_NAME target{};
                    target.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_NAME;
                    target.header.size = sizeof(target);
                    target.header.adapterId = p.targetInfo.adapterId;
                    target.header.id = p.targetInfo.id;
                    if (DisplayConfigGetDeviceInfo(&target.header) == ERROR_SUCCESS &&
                        target.monitorFriendlyDeviceName[0])
                        it->name = target.monitorFriendlyDeviceName;
                }
                else
                {
                    it->mirrored = true;
                    it->name = it->device;
                    if (!(it->preferred == size))
                        it->preferred = {};
                }
            }
            return;
        }
    }
    static void read_modes(MonitorInfo& m)
    {
        m.loaded = true;
        DEVMODEW dm{};
        dm.dmSize = sizeof(dm);
        if (EnumDisplaySettingsExW(m.device.c_str(), ENUM_CURRENT_SETTINGS, &dm, 0))
        {
            m.desktop = {dm.dmPelsWidth, dm.dmPelsHeight};
            m.desktop_hz = dm.dmDisplayFrequency > 1 ? dm.dmDisplayFrequency : 0;
            record_monitor_mode(m.modes, m.desktop, m.desktop_hz);
        }
        for (DWORD i = 0; i < 16384; ++i)
        {
            dm = {};
            dm.dmSize = sizeof(dm);
            if (!EnumDisplaySettingsExW(m.device.c_str(), i, &dm, 0))
                break;
            if (dm.dmBitsPerPel < 24 || (dm.dmDisplayFlags & DM_INTERLACED))
                continue;
            record_monitor_mode(m.modes, {dm.dmPelsWidth, dm.dmPelsHeight}, dm.dmDisplayFrequency);
        }
        sort_monitor_modes(m.modes);
    }

  public:
    void invalidate()
    {
        dirty = true;
    }
    void refresh()
    {
        if (!dirty)
            return;
        dirty = false;
        monitors.clear();
        if (!EnumDisplayMonitors(nullptr, nullptr, collect, reinterpret_cast<LPARAM>(&monitors)))
        {
            monitors.clear();
            return;
        }
        preferred_modes();
        if (!chosen.empty() &&
            std::none_of(monitors.begin(), monitors.end(), [&](const MonitorInfo& m) { return m.device == chosen; }))
            chosen.clear();
    }
    const std::vector<MonitorInfo>& displays() const
    {
        return monitors;
    }
    const std::wstring& selection() const
    {
        return chosen;
    }
    void choose(const std::wstring& device)
    {
        chosen = device;
    }
    const MonitorInfo* selected(HWND window)
    {
        refresh();
        if (monitors.empty())
            return nullptr;
        const auto nearest = MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST);
        auto it = std::find_if(monitors.begin(), monitors.end(), [&](const MonitorInfo& m)
                               { return chosen.empty() ? m.handle == nearest : m.device == chosen; });
        if (it == monitors.end())
            it = monitors.begin();
        if (!it->loaded)
            read_modes(*it);
        return &*it;
    }
};
} // namespace psuset
