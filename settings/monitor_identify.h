#pragma once
#include "monitor_catalog_win32.h"

namespace psuset
{
// Owned, non-activating labels. All resources are released on timeout,
// display topology changes or owner destruction. No display mode changes.
class MonitorIdentify
{
    std::vector<HWND> windows;
    HFONT font = nullptr;
public:
    static constexpr UINT_PTR timer = 0x505355;
    void clear(HWND owner)
    {
        KillTimer(owner, timer);
        for (auto w : windows)
            DestroyWindow(w);
        windows.clear();
        if (font)
            DeleteObject(font);
        font = nullptr;
    }
    bool show(HWND owner, const std::vector<MonitorInfo>& monitors)
    {
        clear(owner);
        if (monitors.empty())
            return false;
        windows.reserve(monitors.size());
        if (!SetTimer(owner, timer, 3000, nullptr))
            return false;
        font = CreateFontW(-36,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
                           CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        for (const auto& m : monitors)
        {
            MONITORINFO info{};
            info.cbSize = sizeof(info);
            if (!GetMonitorInfoW(m.handle,&info))
                continue;
            const auto& r = info.rcMonitor;
            const int width = std::min<LONG>(360,r.right-r.left), height = std::min<LONG>(100,r.bottom-r.top);
            HWND label = CreateWindowExW(WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_TRANSPARENT,
                L"STATIC",m.device.c_str(),WS_POPUP|WS_BORDER|SS_CENTER|SS_CENTERIMAGE,
                r.left+(r.right-r.left-width)/2,r.top+(r.bottom-r.top-height)/2,width,height,
                owner,nullptr,GetModuleHandleW(nullptr),nullptr);
            if (label)
            {
                windows.push_back(label);
                if (font)
                    SendMessageW(label,WM_SETFONT,reinterpret_cast<WPARAM>(font),FALSE);
                ShowWindow(label,SW_SHOWNOACTIVATE);
            }
        }
        if (windows.empty())
            clear(owner);
        return !windows.empty();
    }
};
} // namespace psuset
