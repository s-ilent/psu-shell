// Native x86 build only. Workspace mode owns the mouse without any held
// modifier; HUD-only, hidden and replay frames fail closed. The existing input
// owner consults our short capture lease; no Win32 message hook, cursor
// confinement or additional native patches.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d9.h>
#include "imgui.h"
#include "imgui_impl_dx9.h"
#include "debug_api.h"
#include "imgui_panel.h"
#include "../core/debug_controls.h"
#include "../core/input_capture.h"
#include "../core/debug_pointer.h"
#include "debug_socket.h"
#include <cfloat>
#include <cstdio>
#include <cstring>
static ImGuiContext* context;
static IDirect3DDevice9* owner;
#include "graphics_preview.h"
static bool invalidated;
static float previous_scale;
static LARGE_INTEGER previous, frequency;
static bool mouse_active;
static PsuCaptureLease capture_lease;
/* Declared inside the span extracted by tests/test_controller_settings.py:
   psu_debug_capture_requested below must compile with only Win32 and the
   capture/pointer headers. Keep the workspace helpers after input_reset. */
static bool workspace_interactive;
static PsuHitMap capture_hits;
static PsuPointerGate pointer_gate;
static HWND capture_window;
static unsigned capture_width, capture_height;
static bool capture_position(HWND window, unsigned width, unsigned height, float& x, float& y)
{
    POINT pos{};
    RECT rect{};
    if (!window || !width || !height || !GetCursorPos(&pos) || !ScreenToClient(window, &pos) ||
        !GetClientRect(window, &rect) || rect.right <= rect.left || rect.bottom <= rect.top)
        return false;
    x = float(pos.x - rect.left) * float(width) / float(rect.right - rect.left);
    y = float(pos.y - rect.top) * float(height) / float(rect.bottom - rect.top);
    return true;
}
extern "C" int psu_debug_capture_requested(void* window)
{
    const auto hwnd = static_cast<HWND>(window);
    const int active = psu_capture_active(&capture_lease, GetTickCount(),
                                          hwnd && hwnd == capture_window && GetForegroundWindow() == hwnd,
                                          workspace_interactive);
    float x = 0, y = 0;
    if (!active || !capture_position(hwnd, capture_width, capture_height, x, y))
        return psu_pointer_gate(&pointer_gate, 0, 0, 0);
    return psu_pointer_gate(&pointer_gate, 1, psu_hit_test(&capture_hits, x, y),
                            (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0);
}
extern "C" void psu_debug_input_reset(void)
{
    workspace_interactive = false;
    /* Drop a wheel sample accumulated while captured so a released/focus-lost
       workspace cannot scroll on the next interactive frame. */
    (void)psu_debug_take_wheel();
    psu_capture_reset(&capture_lease);
    capture_window = nullptr;
    psu_hit_clear(&capture_hits);
    psu_pointer_gate(&pointer_gate, 0, 0, 0);
    if (!context || !mouse_active)
        return;
    ImGuiContext* old = ImGui::GetCurrentContext();
    ImGui::SetCurrentContext(context);
    auto& io = ImGui::GetIO();
    io.ClearEventsQueue();
    io.ClearInputMouse();
    io.AddMousePosEvent(-FLT_MAX, -FLT_MAX);
    io.ConfigFlags |= ImGuiConfigFlags_NoMouse;
    io.MouseDrawCursor = false;
    ImGui::SetCurrentContext(old);
    mouse_active = false;
}
static void sample_mouse(HWND window, const D3DSURFACE_DESC& desc, bool testing)
{
    float x = 0, y = 0;
    if (!testing || !window || GetForegroundWindow() != window || !workspace_interactive ||
        !capture_position(window, desc.Width, desc.Height, x, y))
    {
        psu_debug_input_reset();
        return;
    }
    auto& io = ImGui::GetIO();
    io.ConfigFlags &= ~ImGuiConfigFlags_NoMouse;
    mouse_active = true;
    io.MouseDrawCursor = true;
    const int owns = psu_debug_capture_requested(window);
    io.AddMousePosEvent(x, y);
    io.AddMouseButtonEvent(0, owns && (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0);
    io.AddMouseButtonEvent(1, owns && (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0);
    io.AddMouseButtonEvent(2, owns && (GetAsyncKeyState(VK_MBUTTON) & 0x8000) != 0);
    const long wheel = psu_debug_take_wheel();
    if (wheel)
        io.AddMouseWheelEvent(0.f, float(wheel) / 120.f);
}

static psu_debug::WorkspaceState workspace_state;
static bool workspace_file_checked;
static DWORD workspace_last_save;
static char workspace_layout_path[340];
static char workspace_layout_temp[348];
static void workspace_paths()
{
    if (workspace_layout_path[0])
        return;
    HMODULE self = GetModuleHandleA("dinput8.dll");
    if (!self)
        self = GetModuleHandleA(nullptr);
    char path[MAX_PATH]{};
    DWORD n = self ? GetModuleFileNameA(self, path, MAX_PATH) : 0;
    if (!n || n >= MAX_PATH)
        std::snprintf(workspace_layout_path, sizeof(workspace_layout_path), "psu-workspace.layout");
    else
    {
        char* slash = std::strrchr(path, '\\');
        if (slash)
            slash[1] = 0;
        else
            path[0] = 0;
        std::snprintf(workspace_layout_path, sizeof(workspace_layout_path), "%spsu-workspace.layout", path);
    }
    std::snprintf(workspace_layout_temp, sizeof(workspace_layout_temp), "%s.tmp", workspace_layout_path);
}
/* Presentation state only (visibility, collapse and window rectangles). A
   failed write keeps dirty set so the debounce retries; the rename is the
   only step that publishes the new file. */
static void workspace_save_now()
{
    if (!workspace_state.initialized || !workspace_state.dirty)
        return;
    workspace_last_save = GetTickCount();
    workspace_paths();
    char text[4096];
    const int length = psu_debug::workspace_format(workspace_state, psu_debug::default_catalog(), text, sizeof(text));
    if (length <= 0)
        return;
    HANDLE file = CreateFileA(workspace_layout_temp, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL,
                              nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return;
    DWORD written = 0;
    bool saved = WriteFile(file, text, (DWORD)length, &written, nullptr) != 0 && written == (DWORD)length;
    if (saved)
        saved = FlushFileBuffers(file) != 0;
    CloseHandle(file);
    if (saved)
        saved = MoveFileExA(workspace_layout_temp, workspace_layout_path,
                            MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
    if (saved)
        workspace_state.dirty = false;
    else
        DeleteFileA(workspace_layout_temp);
}
static void workspace_prime(float width, float height, float scale)
{
    const psu_debug::DebugCatalog& catalog = psu_debug::default_catalog();
    if (!workspace_state.initialized)
        psu_debug::workspace_reset_layout(workspace_state, catalog, width, height, scale);
    if (!workspace_file_checked)
    {
        workspace_file_checked = true;
        workspace_paths();
        HANDLE file = CreateFileA(workspace_layout_path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                                  OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file != INVALID_HANDLE_VALUE)
        {
            char text[4096];
            DWORD read = 0;
            BOOL ok = ReadFile(file, text, sizeof(text) - 1, &read, nullptr);
            CloseHandle(file);
            /* A full buffer may hide a truncated record; keep the defaults. */
            if (ok && read > 0 && read < sizeof(text) - 1)
            {
                text[read] = 0;
                psu_debug::WorkspaceState parsed;
                psu_debug::WorkspaceState defaults = workspace_state;
                if (psu_debug::workspace_parse(defaults, parsed, catalog, text))
                {
                    workspace_state = parsed;
                    workspace_state.dirty = false;
                }
            }
        }
    }
    if (!workspace_last_save)
        workspace_last_save = GetTickCount();
}

static psu_prefs::WorkspaceAppearance previous_appearance;
static bool previous_appearance_valid;
static bool preferences_loaded;
static bool preferences_dirty;
static DWORD preferences_last_save;
static char preferences_path[340];
static char preferences_temp[348];
static void preferences_paths()
{
    if (preferences_path[0])
        return;
    HMODULE self = GetModuleHandleA("dinput8.dll");
    if (!self)
        self = GetModuleHandleA(nullptr);
    char path[MAX_PATH]{};
    DWORD n = self ? GetModuleFileNameA(self, path, MAX_PATH) : 0;
    if (!n || n >= MAX_PATH)
        std::snprintf(preferences_path, sizeof(preferences_path), "psu-fix.ini");
    else
    {
        char* slash = std::strrchr(path, '\\');
        if (slash)
            slash[1] = 0;
        else
            path[0] = 0;
        std::snprintf(preferences_path, sizeof(preferences_path), "%spsu-fix.ini", path);
    }
    std::snprintf(preferences_temp, sizeof(preferences_temp), "%s.tmp", preferences_path);
}
static bool preferences_save_now()
{
    if (!preferences_dirty)
        return true;
    preferences_last_save = GetTickCount();
    preferences_paths();
    std::string text;
    psu_prefs::read_ini_file(preferences_path, text);
    const std::string updated = psu_prefs::update_ini_text(text, psu_prefs::current_appearance());
    HANDLE file = CreateFileA(preferences_temp, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL,
                              nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    DWORD written = 0;
    bool saved = WriteFile(file, updated.data(), (DWORD)updated.size(), &written, nullptr) != 0 &&
                 written == (DWORD)updated.size();
    if (saved)
        saved = FlushFileBuffers(file) != 0;
    CloseHandle(file);
    if (saved)
        saved = MoveFileExA(preferences_temp, preferences_path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
    if (saved)
        preferences_dirty = false;
    else
        DeleteFileA(preferences_temp);
    return saved;
}
static bool preferences_changed(const psu_prefs::WorkspaceAppearance&)
{
    preferences_dirty = true;
    return true;
}
/* Load plugin appearance preferences before the first style application. A
   missing or malformed file keeps the defaults that reproduce the previous
   workspace appearance. */
static void preferences_prime()
{
    if (preferences_loaded)
        return;
    preferences_loaded = true;
    preferences_paths();
    psu_prefs::WorkspaceAppearance appearance;
    if (!psu_prefs::load_ini_file(preferences_path, appearance))
        appearance = psu_prefs::WorkspaceAppearance{};
    psu_prefs::current_appearance() = psu_prefs::clamp_appearance(appearance);
    psu_prefs::change_handler() = &preferences_changed;
}

extern "C" void psu_debug_shutdown(void)
{
    workspace_save_now();
    if (preferences_save_now())
    {
        preferences_loaded = false;
        preferences_dirty = false;
    }
    previous_appearance_valid = false;
    psu_debug_input_reset();
    if (!context)
        return;
    ImGuiContext* old = ImGui::GetCurrentContext();
    ImGui::SetCurrentContext(context);
    preview_release();
    ImGui_ImplDX9_Shutdown();
    ImGui::DestroyContext(context);
    ImGui::SetCurrentContext(old == context ? nullptr : old);
    context = nullptr;
    owner = nullptr;
    previous.QuadPart = 0;
    invalidated = false;
    previous_scale = 0;
}
extern "C" void psu_debug_invalidate(void)
{
    psu_debug_input_reset();
    if (!context || invalidated)
        return;
    ImGuiContext* old = ImGui::GetCurrentContext();
    ImGui::SetCurrentContext(context);
    preview_release();
    ImGui_ImplDX9_InvalidateDeviceObjects();
    ImGui::SetCurrentContext(old);
    invalidated = true;
}
static bool init(IDirect3DDevice9* device)
{
    IMGUI_CHECKVERSION();
    context = ImGui::CreateContext();
    if (!context)
        return false;
    ImGui::SetCurrentContext(context);
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    io.BackendPlatformName = "PSU diagnostic controls";
    io.ConfigFlags |= ImGuiConfigFlags_NoMouse;
    previous_scale = 0;
    previous_appearance_valid = false;
    if (!ImGui_ImplDX9_Init(device))
    {
        ImGui::DestroyContext(context);
        context = nullptr;
        return false;
    }
    owner = device;
    QueryPerformanceFrequency(&frequency);
    return true;
}
static int backbuffer(IDirect3DDevice9* d, D3DSURFACE_DESC& desc)
{
    IDirect3DSurface9 *target = nullptr, *back = nullptr;
    int result = 0;
    if (FAILED(d->GetRenderTarget(0, &target)) || !target)
        result = PSU_DEBUG_TARGET_QUERY_FAILED;
    else if (FAILED(d->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &back)) || !back)
        result = PSU_DEBUG_BACKBUFFER_QUERY_FAILED;
    else if (target != back)
        result = PSU_DEBUG_TARGET_NOT_BACKBUFFER;
    else if (FAILED(back->GetDesc(&desc)) || !desc.Width || !desc.Height)
        result = PSU_DEBUG_DESC_FAILED;
    if (back)
        back->Release();
    if (target)
        target->Release();
    return result;
}
extern "C" int psu_debug_frame(void* opaque, const PsuDebugSnapshot* s, void* window, int sample_input,
                               PsuDebugCommand* command)
{
    auto* d = static_cast<IDirect3DDevice9*>(opaque);
    if (!d || !s || !s->ready || !s->scene_open)
    {
        psu_debug_input_reset();
        return PSU_DEBUG_NOT_READY;
    }
    D3DSURFACE_DESC desc{};
    // Never redirect the game's render target or start a nested scene.
    int target_result = backbuffer(d, desc);
    if (target_result)
    {
        if (target_result != PSU_DEBUG_TARGET_NOT_BACKBUFFER)
            psu_debug_input_reset();
        return target_result;
    }
    if (context && owner != d)
        psu_debug_shutdown();
    ImGuiContext* old = ImGui::GetCurrentContext();
    if (!context && !init(d))
    {
        ImGui::SetCurrentContext(old);
        return PSU_DEBUG_INIT_FAILED;
    }
    ImGui::SetCurrentContext(context);
    if (invalidated)
    {
        if (!ImGui_ImplDX9_CreateDeviceObjects())
        {
            ImGui::SetCurrentContext(old);
            return PSU_DEBUG_RECREATE_FAILED;
        }
        invalidated = false;
    }
    auto& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(float(desc.Width), float(desc.Height));
    LARGE_INTEGER now{};
    QueryPerformanceCounter(&now);
    double dt = previous.QuadPart && frequency.QuadPart > 0
                    ? double(now.QuadPart - previous.QuadPart) / double(frequency.QuadPart)
                    : 1.0 / 60.0;
    io.DeltaTime = float(dt > 0 && dt < 0.25 ? dt : 1.0 / 60.0);
    previous = now;
    preferences_prime();
    const psu_prefs::WorkspaceAppearance appearance = psu_prefs::current_appearance();
    float scale = psu_prefs::effective_scale(psu_debug_page_scale(desc.Height, s->size_index, s->page), appearance);
    if (previous_scale != scale || !previous_appearance_valid || appearance != previous_appearance)
    {
        psu_debug_apply_style(scale, appearance);
        previous_scale = scale;
        previous_appearance = appearance;
        previous_appearance_valid = true;
    }
    workspace_prime(float(desc.Width), float(desc.Height), scale);
    const unsigned debug_mode = s->debug_mode;
    const bool want_workspace = (debug_mode & PSU_DEBUG_MODE_WORKSPACE) != 0;
    const bool ui_interactive = want_workspace && sample_input != 0;
    if (ui_interactive)
    {
        workspace_interactive = true;
        sample_mouse(static_cast<HWND>(window), desc, true);
    }
    else
        psu_debug_input_reset();
    ImGui_ImplDX9_NewFrame();
    ImGui::NewFrame();
    PsuHitMap next_hits{};
    psu_preview_buffer=preview_buffer;
    psu_debug::SocketInfo socket_info{};
    psu_debug::socket_query(&socket_info);
    psu_debug_panel(s, unsigned(desc.Width), unsigned(desc.Height), unsigned(desc.Format), scale, command,
                    workspace_interactive, workspace_interactive ? &next_hits : nullptr,
                    psu_debug::psu_debug_win32_memory(), &socket_info, &workspace_state);
    ImGui::Render();
    auto* data = ImGui::GetDrawData();
    int result = PSU_DEBUG_EMPTY_DRAW_DATA;
    if (data && data->TotalVtxCount > 0 && data->TotalIdxCount > 0)
    {
        preview_restore_failed_frame=false;
        ImGui_ImplDX9_RenderDrawData(data);
        result = PSU_DEBUG_SUBMITTED;
        if (data->Textures)
            for (auto* tex : *data->Textures)
                if (tex->Status == ImTextureStatus_WantCreate || tex->Status == ImTextureStatus_WantUpdates)
                    result = PSU_DEBUG_TEXTURE_PENDING;
        if(preview_restore_failed_frame)result=PSU_DEBUG_PREVIEW_RESTORE_FAILED;
    }
    if (ui_interactive)
    {
        if (result == PSU_DEBUG_SUBMITTED && workspace_interactive && window &&
            GetForegroundWindow() == static_cast<HWND>(window))
        {
            capture_hits = next_hits;
            capture_width = desc.Width;
            capture_height = desc.Height;
            capture_window = static_cast<HWND>(window);
            psu_capture_publish(&capture_lease, GetTickCount());
        }
        else
        {
            psu_capture_reset(&capture_lease);
            capture_window = nullptr;
            psu_pointer_gate(&pointer_gate, 0, 0, 0);
        }
    }
    if (workspace_state.dirty && GetTickCount() - workspace_last_save >= 400)
        workspace_save_now();
    if (preferences_dirty &&
        (!preferences_last_save || GetTickCount() - preferences_last_save >= 250))
        preferences_save_now();
    ImGui::SetCurrentContext(old);
    return result;
}

extern "C" unsigned psu_debug_preview_request(void)
{
    if(preview_restore_fault||!psu_bloom_preview_open)return 0;
    return 1u<<(psu_bloom_view==3?DB_GLARE:psu_bloom_view==4?DB_BLOOM:DB_GLOW);
}
