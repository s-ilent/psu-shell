"""Real ImGui core and the contract-driven developer workspace panel."""
from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import subprocess, tempfile, hashlib, json, os
root = _REPO_ROOT
vendor = root / 'third_party/imgui'
manifest = json.loads((vendor / 'source-manifest.json').read_text())
for name, digest in manifest['files'].items():
    data = (vendor / name).read_bytes()
    # Git may check the vendored tree out with CRLF on Windows; the manifest
    # hashes cover the LF content of the pinned archive.
    if hashlib.sha256(data).hexdigest() != digest:
        data = data.replace(b'\r\n', b'\n')
    assert hashlib.sha256(data).hexdigest() == digest, name
source = r'''
#include "imgui_panel.h"
#include "imgui_internal.h"
#include "safe_memory.h"
#include <algorithm>
#include <map>
#include <string>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <cassert>
#include <fstream>
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
static std::map<ImGuiID, ImRect> bounds;
static std::map<std::string, ImRect> widgets;
static std::map<std::string, ImRect> descriptions;
static std::map<std::string, ImRect> description_windows;
void ImGuiTestEngineHook_ItemAdd(ImGuiContext*, ImGuiID id, const ImRect& bb, const ImGuiLastItemData*) { bounds[id] = bb; }
void ImGuiTestEngineHook_ItemInfo(ImGuiContext*, ImGuiID id, const char* label, ImGuiItemStatusFlags) { if (bounds.count(id)) widgets[label] = bounds[id]; }
void ImGuiTestEngineHook_Log(ImGuiContext*, const char*, ...) {}
const char* ImGuiTestEngine_FindItemDebugLabel(ImGuiContext*, ImGuiID) { return ""; }
static void mock_textures(ImDrawData* data) {
    if (!data->Textures) return;
    for (ImTextureData* tex : *data->Textures) {
        if (tex->Status == ImTextureStatus_WantCreate) {
            HOST_CHECK(tex->Width > 0 && tex->Height > 0 && tex->GetPixels());
            tex->SetTexID((ImTextureID)(tex->UniqueID + 1));
            tex->SetStatus(ImTextureStatus_OK);
        } else if (tex->Status == ImTextureStatus_WantUpdates) {
            HOST_CHECK(tex->GetPixels());
            tex->SetStatus(ImTextureStatus_OK);
        } else if (tex->Status == ImTextureStatus_WantDestroy) {
            tex->SetTexID(ImTextureID_Invalid);
            tex->SetStatus(ImTextureStatus_Destroyed);
        }
    }
}
struct MockMemory : psu_debug::SafeMemory {
    struct Region { uint32_t base; std::vector<unsigned char> bytes; };
    std::vector<Region> regions;
    Region* find(uint32_t a) { for (auto& r : regions) if (a >= r.base && a < r.base + r.bytes.size()) return &r; return nullptr; }
    psu_debug::MemStatus read_once(uint32_t address, void* out, uint32_t length) override {
        Region* r = find(address);
        if (!r || address - r->base + length > r->bytes.size()) return psu_debug::MemStatus::Unmapped;
        memcpy(out, r->bytes.data() + (address - r->base), length);
        return psu_debug::MemStatus::Ok;
    }
    void write(uint32_t address, const void* src, size_t n) {
        Region* r = find(address);
        if (!r) { regions.push_back({address, std::vector<unsigned char>(n)}); r = &regions.back(); }
        if (address - r->base + n > r->bytes.size()) r->bytes.resize(address - r->base + n);
        memcpy(r->bytes.data() + (address - r->base), src, n);
    }
    void u32(uint32_t a, uint32_t v) { write(a, &v, 4); }
    void f32(uint32_t a, float v) { write(a, &v, 4); }
};
struct ToolSpec { const char* id; const char* title; };
static const ToolSpec tool_windows[] = {
    {"engine", "PSU Debug - Engine"}, {"world", "PSU Debug - World"}, {"graphics", "PSU Debug - Graphics"},
    {"pacing", "PSU Debug - Pacing"}, {"gameplay", "PSU Debug - Gameplay"},
    {"appearance", "PSU Debug - Appearance"}};
static const char* const tabs[] = {
    "Info", "Display", "Clock", "Camera", "Input",
    "CSD", "UI", "Radar", "Audio", "Config",
    "Render", "Light", "AO", "Bloom", "Colour", "Tune",
    "Timing", "Rate", "Motion", "Tests", "Replay",
    "Scale", "View", "Gallery", "Restart", "Appearance"};
static std::string test_prefs_path;
static bool test_save_prefs(const psu_prefs::WorkspaceAppearance& appearance) {
    return psu_prefs::save_ini_file(test_prefs_path.c_str(), appearance);
}
/* Accept both the full stable ImGui name and the displayed title. */
static bool window_has_title(const ImGuiWindow* win, const ToolSpec& spec) {
    char full[160];
    std::snprintf(full, sizeof(full), "%s###%s", spec.title, spec.id);
    return std::strcmp(win->Name, full) == 0 || std::strcmp(win->Name, spec.title) == 0;
}
static ImGuiWindow* find_tool_window(const ToolSpec& spec) {
    for (ImGuiWindow* win : ImGui::GetCurrentContext()->Windows)
        if (win->Active && window_has_title(win, spec)) return win;
    return nullptr;
}
static ImGuiWindow* find_content_child(ImGuiWindow* tool) {
    for (ImGuiWindow* win : ImGui::GetCurrentContext()->Windows) {
        if (!win->Active || win == tool || !std::strstr(win->Name, "content")) continue;
        if (win->Pos.x >= tool->Pos.x - 2.f && win->Pos.y >= tool->Pos.y - 2.f &&
            win->Pos.x + win->Size.x <= tool->Pos.x + tool->Size.x + 2.f &&
            win->Pos.y + win->Size.y <= tool->Pos.y + tool->Size.y + 2.f) return win;
    }
    return nullptr;
}
static int count_tool_windows() {
    int found = 0;
    for (const ToolSpec& spec : tool_windows)
        if (find_tool_window(spec)) found++;
    return found;
}
static bool find_main_menu_bar() {
    for (ImGuiWindow* win : ImGui::GetCurrentContext()->Windows)
        if (win->Active && std::strcmp(win->Name, "##MainMenuBar") == 0) return true;
    return false;
}
static ImGuiWindow* find_hud_window() {
    for (ImGuiWindow* win : ImGui::GetCurrentContext()->Windows)
        if (win->Active && (std::strcmp(win->Name, "PSU HUD###hud") == 0 || std::strcmp(win->Name, "PSU HUD") == 0)) return win;
    return nullptr;
}
static psu_debug::WorkspaceState make_workspace(unsigned w, unsigned h, float scale, bool all_visible) {
    using namespace psu_debug;
    const DebugCatalog& catalog = default_catalog();
    WorkspaceState ws;
    workspace_reset_layout(ws, catalog, float(w), float(h), scale);
    if (all_visible)
        for (std::size_t i = 0; i < catalog.window_count() && i < WorkspaceState::kMax; ++i)
            ws.tools[i].visible = true;
    return ws;
}
/* Read the selected tab names from the pinned ImGui version's tab-bar state. */
static std::vector<std::string> selected_tabs() {
    std::vector<std::string> names;
    ImGuiContext& g = *GImGui;
    for (int n = 0; n < g.TabBars.GetMapSize(); ++n) {
        ImGuiTabBar* bar = g.TabBars.TryGetMapData(n);
        if (!bar || !bar->SelectedTabId) continue;
        for (ImGuiTabItem& tab : bar->Tabs) {
            if (tab.ID != bar->SelectedTabId) continue;
            const char* name = ImGui::TabBarGetTabName(bar, &tab);
            if (name && *name) names.push_back(name);
            break;
        }
    }
    return names;
}
static bool tab_selected(const char* name) {
    for (const std::string& s : selected_tabs())
        if (s == name) return true;
    return false;
}
static unsigned frame_count_contexts = 0;
int main() {
    IMGUI_CHECKVERSION();
    static_assert(IMGUI_VERSION_NUM == 19312);
    HOST_CHECK(psu_debug::default_catalog().window_count() == 6);
    HOST_CHECK(psu_debug::default_catalog().section_count() == 26);
    HOST_CHECK(PSU_DEBUG_WINDOW_ALPHA > 0.f && PSU_DEBUG_WINDOW_ALPHA < 1.f);
    /* Shared default sizing opens the workspace smaller than the old 520 dp
       cells at every supported resolution and scale. */
    {
        const psu_debug::DebugCatalog& catalog = psu_debug::default_catalog();
        const psu_debug::WorkspaceGridMetrics small = psu_debug::workspace_grid_metrics(1.f);
        const psu_debug::WorkspaceGridMetrics large = psu_debug::workspace_grid_metrics(1.5f);
        HOST_CHECK(small.max_w <= 380.f && small.max_h <= 300.f);
        HOST_CHECK(small.max_w < 520.f && small.max_h < 520.f);
        HOST_CHECK(large.max_w <= 570.f + 0.5f && large.max_h <= 450.f + 0.5f);
        psu_debug::WorkspaceState ws;
        psu_debug::workspace_reset_layout(ws, catalog, 1280.f, 720.f, 1.f);
        for (unsigned i = 0; i < catalog.window_count(); ++i)
            HOST_CHECK(ws.tools[i].w <= small.max_w + 0.5f && ws.tools[i].h <= small.max_h + 0.5f &&
                       ws.tools[i].w < 520.f && ws.tools[i].h < 520.f);
        psu_debug::workspace_reset_layout(ws, catalog, 3840.f, 2160.f, 1.5f);
        for (unsigned i = 0; i < catalog.window_count(); ++i)
            HOST_CHECK(ws.tools[i].w <= large.max_w + 0.5f && ws.tools[i].h <= large.max_h + 0.5f);
    }
    PsuDebugSnapshot s{};
    s.features = 0x7e; s.patches = 392; s.signatures = 881; s.generation = 1; s.ready = 1; s.scene_open = 1;
    s.frequency = 10000000; s.native_interval = 166667; s.selected_interval = 41666; s.turbo_requested = 1;
    s.present_sample_successes = 30; s.present_sample_elapsed = 5000000; s.present_sample_frequency = 10000000;
    s.executable = psu_debug::EXEC_AOTI_OFFLINE; s.width = 1280; s.height = 720; s.ui_scale_percent = 100; s.fov_percent = 100;
    s.live_available = PSU_TEST_RATE | PSU_TEST_CAMERA | PSU_TEST_LOD | PSU_TEST_AF | PSU_TEST_B_ACTION |
                       PSU_TEST_GRAPHICS | PSU_TEST_UI_SCALE | PSU_TEST_FOV | PSU_TEST_GALLERY;
    s.live_rate = 120; s.live_camera = 1; s.live_lod = 1; s.live_af = 1;
    s.graphics.available = (1u << GL_COUNT) - 1; s.graphics.ssaa_supported = 1;
    s.graphics.value[GL_MSAA] = 4; s.graphics.value[GL_AO_PHASES] = 2; s.graphics.value[GL_BLOOM_STRENGTH] = 50;
    s.highfps.flags = B_OPT_CAMERA; s.gallery_status = 2; s.gallery_pending = 0;
    s.debug_mode = PSU_DEBUG_MODE_WORKSPACE;
    MockMemory mem;
    mem.u32(0xA6C750, 640); mem.u32(0xA6C754, 360); mem.u32(0x93FE90, 28); mem.u32(0xA6C760, 0x1000); mem.u32(0xA6C76C, 0x2000);
    int cases = 0; long long total_vertices = 0;
    /* Workspace render stress: every tool window open across resolutions, sizes
       and pages. Windows use independent positions and stable ids. */
    for (int cycle = 0; cycle < 2; cycle++) {
        ImGui::CreateContext(); auto& io = ImGui::GetIO();
        io.IniFilename = nullptr; io.LogFilename = nullptr; io.ConfigFlags |= ImGuiConfigFlags_NoMouse;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        ImGui::GetPlatformIO().Renderer_TextureMaxWidth = 4096; ImGui::GetPlatformIO().Renderer_TextureMaxHeight = 4096;
        for (unsigned h : {720u, 1080u, 1440u, 2160u, 2880u, 720u}) for (unsigned size = 0; size < 4; size++) for (unsigned page = 0; page < PSU_DEBUG_PAGES; page++) {
            unsigned w = h * 16 / 9; float scale = psu_debug_page_scale(h, size, page);
            s.page = page; s.size_index = size; s.width = w; s.height = h; s.debug_mode = PSU_DEBUG_MODE_WORKSPACE;
            psu_debug::WorkspaceState ws = make_workspace(w, h, scale, true);
            psu_debug_apply_style(scale);
            io.DisplaySize = ImVec2(float(w), float(h)); io.DeltaTime = 1.f / 60.f;
            bool saw_translucent = false, saw_windows = false, saw_bounds = false;
            for (int frame = 0; frame < 3; frame++) {
                s.history_count = frame ? 96 : 0; s.history_next = 43;
                for (int j = 0; j < 96; j++) s.present_ms[j] = 16.0f + float(j % 9) * 0.2f;
                s.features = frame % 2 ? 0x7e : 0x5e; s.present_sample_elapsed = frame % 2 ? 5000000 : 0;
                ImGui::NewFrame();
                psu_debug_panel(&s, w, h, 21, scale, nullptr, false, nullptr, nullptr, nullptr, &ws);
                if (frame == 2) {
                    int found = 0; bool in_bounds = true;
                    for (const ToolSpec& spec : tool_windows) {
                        ImGuiWindow* win = find_tool_window(spec);
                        if (!win) continue;
                        found++;
                        if (win->Pos.x < -0.5f || win->Pos.y < -0.5f || win->Pos.x + win->Size.x > float(w) + 0.5f ||
                            win->Pos.y + win->Size.y > float(h) + 0.5f)
                            in_bounds = false;
                    }
                    saw_windows = found == 6 && find_hud_window() == nullptr;
                    saw_bounds = in_bounds;
                }
                ImGui::Render();
                auto* data = ImGui::GetDrawData(); HOST_CHECK(data && data->Valid); mock_textures(data);
                if (frame > 0) {
                    HOST_CHECK(data->TotalVtxCount > 0 && data->TotalIdxCount > 0); total_vertices += data->TotalVtxCount;
                    for (int i = 0; i < data->CmdListsCount; i++) for (auto& v : data->CmdLists[i]->VtxBuffer) {
                        HOST_CHECK(std::isfinite(v.pos.x) && std::isfinite(v.pos.y));
                        HOST_CHECK(v.pos.x >= 0 && v.pos.y >= 0 && v.pos.x <= w && v.pos.y <= h);
                        unsigned alpha = (v.col >> IM_COL32_A_SHIFT) & 0xFF;
                        if (alpha > 0 && alpha < 255) saw_translucent = true;
                    }
                    for (int i = 0; i < data->CmdListsCount; i++) {
                        auto* list = data->CmdLists[i];
                        for (auto& cmd : list->CmdBuffer) if (cmd.ElemCount) {
                            HOST_CHECK(cmd.GetTexID() != ImTextureID_Invalid);
                            HOST_CHECK(cmd.IdxOffset + cmd.ElemCount <= unsigned(list->IdxBuffer.Size));
                        }
                    }
                }
                cases++;
            }
            HOST_CHECK(saw_windows);
            HOST_CHECK(saw_bounds);
            HOST_CHECK(saw_translucent);
        }
        ImGui::DestroyContext();
    }
    /* Interactive tab switching, shared-contract commands, menu bar and
       workspace state changes. */
    int clicks = 0;
    for (unsigned h : {720u, 2160u}) {
        ImGui::CreateContext(); auto& io = ImGui::GetIO(); io.IniFilename = nullptr; io.LogFilename = nullptr;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        ImGui::GetPlatformIO().Renderer_TextureMaxWidth = 4096; ImGui::GetPlatformIO().Renderer_TextureMaxHeight = 4096;
        ImGui::GetCurrentContext()->TestEngineHookItems = true;
        unsigned w = h * 16 / 9; float scale = psu_debug_page_scale(h, 1, 0);
        psu_debug_apply_style(scale);
        io.DisplaySize = ImVec2(float(w), float(h)); io.DeltaTime = 1.f / 60.f;
        s.page = 0; s.width = w; s.height = h; s.debug_mode = PSU_DEBUG_MODE_WORKSPACE;
        s.present_sample_successes = 30; s.present_sample_elapsed = 5000000; s.present_sample_frequency = 10000000;
        s.live_rate = 120; s.live_camera = 1; s.live_lod = 1; s.live_af = 1;
        s.ui_scale_percent = 100; s.fov_percent = 100;
        s.live_available = PSU_TEST_RATE | PSU_TEST_CAMERA | PSU_TEST_LOD | PSU_TEST_AF | PSU_TEST_B_ACTION |
                           PSU_TEST_GRAPHICS | PSU_TEST_UI_SCALE | PSU_TEST_FOV | PSU_TEST_GALLERY;
        s.graphics.value[GL_MSAA] = 4; s.graphics.value[GL_LIGHT] = 0; s.graphics.value[GL_NATIVE_SCENE] = 0;
        s.gallery_status = 2; s.gallery_pending = 0;
        psu_debug::SocketInfo sock{}; sock.started = true; sock.listening = true; sock.port = 27099;
        psu_debug::WorkspaceState ws = make_workspace(w, h, scale, true);
        auto frame = [&](bool interactive = true, PsuHitMap* hits = nullptr) {
            PsuDebugCommand cmd{}; bounds.clear(); widgets.clear();
            ImGui::NewFrame();
            psu_debug_panel(&s, w, h, 35, scale, &cmd, interactive, hits, &mem, &sock, &ws);
            ImGui::Render(); mock_textures(ImGui::GetDrawData()); return cmd;
        };
        frame(); frame();
        for (const ToolSpec& spec : tool_windows) HOST_CHECK(find_tool_window(spec) != nullptr);
        HOST_CHECK(find_hud_window() == nullptr);
        HOST_CHECK(find_main_menu_bar());
        /* Live FPS stats come from the shared summary and sit on the right of
           the toolbar, clear of the left-aligned tool menus. */
        {
            char summary[96];
            HOST_CHECK(psu_ui::fps_summary(&s, summary, sizeof(summary)));
            HOST_CHECK(std::strstr(summary, "60.0 FPS") != nullptr);
            HOST_CHECK(std::strstr(summary, "16.67 ms") != nullptr);
            float rightmost = 0.f;
            auto* data = ImGui::GetDrawData();
            for (int i = 0; data && i < data->CmdListsCount; i++)
                for (auto& v : data->CmdLists[i]->VtxBuffer)
                    if (v.pos.y >= 0.f && v.pos.y <= 28.f * scale) rightmost = std::max(rightmost, v.pos.x);
            HOST_CHECK(rightmost > float(w) - 160.f * scale && rightmost <= float(w) + 0.5f);
        }
        for (const char* tab : tabs) { HOST_CHECK(widgets.count(tab)); }
        for (const char* tab : tabs) {
            const ImRect r = widgets.at(tab);
            HOST_CHECK(r.Min.x >= 0 && r.Min.y >= 0 && r.Max.x <= w && r.Max.y <= h && r.Max.x - r.Min.x > 2 && r.Max.y - r.Min.y > 2);
        }
        auto click = [&](const char* label, bool interactive = true, PsuHitMap* hits = nullptr) {
            if (!widgets.count(label)) { fprintf(stderr, "missing widget: %s\n", label); for (auto& kv : widgets) fprintf(stderr, "  have [%s]\n", kv.first.c_str()); }
            HOST_CHECK(widgets.count(label));
            const ImRect r = widgets.at(label);
            auto pos = r.GetCenter();
            io.AddMousePosEvent(pos.x, pos.y); HOST_CHECK(!frame(interactive, hits).mask);
            io.AddMouseButtonEvent(0, true); auto down = frame(interactive, hits);
            io.AddMouseButtonEvent(0, false); auto up = frame(interactive, hits);
            HOST_CHECK(!(down.mask && up.mask)); ++clicks;
            return down.mask ? down : up;
        };
        auto switch_to = [&](const char* tab) {
            bool selected = false;
            for (int attempt = 0; attempt < 4 && !selected; ++attempt) {
                click(tab); frame();
                selected = tab_selected(tab);
            }
            HOST_CHECK(selected);
        };
        /* Every tab is selectable and switching leaves the workspace renderable. */
        for (const char* tab : tabs) switch_to(tab);
        for (const char* tab : tabs) HOST_CHECK(widgets.count(tab));
        PsuHitMap hits{}; frame(true, &hits); HOST_CHECK(hits.count > 0 && !hits.overflow);
        /* Graphics: tab -> MSAA -> command through the shared interface. */
        switch_to("Render");
        auto cmd = click("2x"); HOST_CHECK(cmd.mask == PSU_TEST_GRAPHICS && cmd.graphics_action == GL_MSAA && cmd.graphics_value == 2);
        s.graphics.value[GL_MSAA] = 2; frame();
        switch_to("Light");
        cmd = click("Per-pixel lighting"); HOST_CHECK(cmd.mask == PSU_TEST_GRAPHICS && cmd.graphics_action == GL_LIGHT && cmd.graphics_value == 1);
        s.graphics.value[GL_LIGHT] = 1; frame();
        switch_to("Tune");
        s.graphics.value[GL_NATIVE_SCENE] = 2; frame();
        cmd = click("Near##scene"); HOST_CHECK(cmd.mask == PSU_TEST_GRAPHICS && cmd.graphics_action == GL_NATIVE_SCENE && cmd.graphics_value == 0);
        /* Pacing. */
        switch_to("Rate");
        cmd = click("144"); HOST_CHECK(cmd.mask == PSU_TEST_RATE && cmd.rate == 144); s.live_rate = 144; frame();
        switch_to("Motion");
        cmd = click("Camera smoothing"); HOST_CHECK(cmd.mask == PSU_TEST_CAMERA && cmd.camera == 0); s.live_camera = 0; frame();
        switch_to("Tests");
        cmd = click("Model prediction"); HOST_CHECK(cmd.mask == PSU_TEST_B_ACTION && cmd.b_action == B_CTL_MODEL);
        /* Gameplay. */
        switch_to("Scale");
        cmd = click("100% UI scale"); HOST_CHECK(cmd.mask == PSU_TEST_UI_SCALE && cmd.ui_scale == 100); s.ui_scale_percent = 100; frame();
        switch_to("View");
        cmd = click("100% FOV"); HOST_CHECK(cmd.mask == PSU_TEST_FOV && cmd.fov_percent == 100); s.fov_percent = 100; frame();
        switch_to("Gallery");
        cmd = click("Types selector"); HOST_CHECK(cmd.mask == PSU_TEST_GALLERY && cmd.gallery_action == 1);
        cmd = click("Close gallery window"); HOST_CHECK(cmd.mask == PSU_TEST_GALLERY && cmd.gallery_action == PSU_GALLERY_CLOSE);
        /* Unavailable controls remain visible but disabled; restoring
           availability re-enables them. */
        switch_to("Rate");
        s.live_available = 0; frame();
        HOST_CHECK(widgets.count("180"));
        HOST_CHECK(!click("180").mask);
        s.live_available = PSU_TEST_RATE; frame();
        cmd = click("180"); HOST_CHECK(cmd.mask == PSU_TEST_RATE && cmd.rate == 180);
        /* Non-interactive frames ignore clicks. */
        frame(false); frame(false); HOST_CHECK(!click("90", false).mask);
        ImGui::DestroyContext();
    }
    /* Pinned tab strip, scrolling tab body and Tune slider descriptions. */
    {
        ImGui::CreateContext(); auto& io = ImGui::GetIO(); io.IniFilename = nullptr; io.LogFilename = nullptr;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        ImGui::GetPlatformIO().Renderer_TextureMaxWidth = 4096; ImGui::GetPlatformIO().Renderer_TextureMaxHeight = 4096;
        ImGui::GetCurrentContext()->TestEngineHookItems = true;
        unsigned w = 1280, h = 720; float scale = 1.f;
        psu_debug_apply_style(scale);
        io.DisplaySize = ImVec2(float(w), float(h)); io.DeltaTime = 1.f / 60.f;
        s.page = 0; s.width = w; s.height = h; s.debug_mode = PSU_DEBUG_MODE_WORKSPACE;
        s.live_available = PSU_TEST_RATE | PSU_TEST_CAMERA | PSU_TEST_LOD | PSU_TEST_AF | PSU_TEST_B_ACTION |
                           PSU_TEST_GRAPHICS | PSU_TEST_UI_SCALE | PSU_TEST_FOV | PSU_TEST_GALLERY;
        s.graphics.available = (1u << GL_COUNT) - 1; s.graphics.faults = 0; s.graphics.pending = 0;
        psu_debug::WorkspaceState ws = make_workspace(w, h, scale, false);
        for (std::size_t i = 0; i < 5; ++i) ws.tools[i].visible = false;
        ws.tools[2].visible = true; ws.tools[2].w = 380.f; ws.tools[2].h = 260.f; ws.tools[2].applied = false;
        auto frame = [&]() {
            PsuDebugCommand cmd{}; bounds.clear(); widgets.clear(); descriptions.clear(); description_windows.clear();
            ImGui::NewFrame();
            psu_debug_panel(&s, w, h, 35, scale, &cmd, true, nullptr, &mem, nullptr, &ws);
            ImGui::Render(); mock_textures(ImGui::GetDrawData()); return cmd;
        };
        auto click = [&](const char* label) {
            HOST_CHECK(widgets.count(label)); ImRect r = widgets.at(label); ImVec2 pos = r.GetCenter();
            io.AddMousePosEvent(pos.x, pos.y); frame(); io.AddMouseButtonEvent(0, true); frame();
            io.AddMouseButtonEvent(0, false); frame(); frame();
        };
        frame(); frame();
        for (int attempt = 0; attempt < 4 && !tab_selected("Bloom"); ++attempt) { click("Bloom"); frame(); }
        HOST_CHECK(tab_selected("Bloom"));
        psu_ui::psu_debug_description_observer = [](const char* id, const ImVec2& mn, const ImVec2& mx, const ImVec2& wmn, const ImVec2& wmx) {
            descriptions[id] = ImRect(mn, mx); description_windows[id] = ImRect(wmn, wmx);
        };
        frame(); frame();
        ImGuiWindow* graphics = find_tool_window(tool_windows[2]);
        HOST_CHECK(graphics != nullptr);
        ImGuiWindow* content = graphics ? find_content_child(graphics) : nullptr;
        HOST_CHECK(content != nullptr);
        /* Reference the uniquely named AO tab for pinned-strip geometry: the
           Bloom tab shares its label with the Bloom checkbox inside the page. */
        HOST_CHECK(widgets.count("AO"));
        ImRect strip_tab = widgets.count("AO") ? widgets.at("AO") : ImRect();
        if (widgets.count("AO") && graphics) {
            HOST_CHECK(strip_tab.Min.x >= graphics->Pos.x && strip_tab.Min.y >= graphics->Pos.y);
            HOST_CHECK(strip_tab.Max.x <= graphics->Pos.x + graphics->Size.x && strip_tab.Max.y <= graphics->Pos.y + graphics->Size.y);
        }
        if (content) HOST_CHECK(strip_tab.Max.y <= content->Pos.y + 2.f);
        const char* bloom_sliders[] = {
            "graphics.effects.bloom_strength", "graphics.effects.bloom_threshold",
            "graphics.tuning.bloom_knee", "graphics.tuning.bloom_peak", "graphics.tuning.bloom_spread",
            "graphics.tuning.bloom_coarse", "graphics.tuning.bloom_levels"};
        int visible_sliders = 0;
        for (const char* id : bloom_sliders) {
            /* The page is taller than the test window, so scroll each control
               into view before checking its layout and hit rect. */
            for (int attempt = 0; attempt < 10 && content && !descriptions.count(id); ++attempt) {
                io.AddMousePosEvent(content->Pos.x + 10.f, content->Pos.y + 10.f); frame();
                io.AddMouseWheelEvent(0.f, -4.f); frame();
            }
            HOST_CHECK(descriptions.count(id));
            if (!descriptions.count(id)) continue;
            const ImRect d = descriptions.at(id), wm = description_windows.at(id);
            HOST_CHECK(d.Min.x >= wm.Min.x - 0.5f && d.Max.x <= wm.Max.x + 0.5f);
            if (!widgets.count(std::string("##") + id)) continue;
            ++visible_sliders;
            const ImRect sr = widgets.at(std::string("##") + id);
            HOST_CHECK(d.Min.y >= wm.Min.y - 0.5f && d.Max.y <= wm.Max.y + 0.5f);
            HOST_CHECK(sr.Min.y >= d.Max.y - 0.5f);
            HOST_CHECK(sr.Min.x >= wm.Min.x - 0.5f && sr.Max.x <= wm.Max.x + 0.5f);
            HOST_CHECK(sr.Max.x - sr.Min.x > wm.Max.x - wm.Min.x - 40.f);
        }
        HOST_CHECK(visible_sliders > 0);
        /* Return the page to the top before the pinned-strip scroll check. */
        if (content) {
            io.AddMousePosEvent(content->Pos.x + 10.f, content->Pos.y + 10.f); frame();
            io.AddMouseWheelEvent(0.f, 200.f); frame(); frame();
        }
        /* Wheel scrolling moves the tab body, not the pinned tab strip. */
        if (content && widgets.count("##graphics.tuning.bloom_knee")) {
            const ImVec2 inside = widgets.at("##graphics.tuning.bloom_knee").GetCenter();
            io.AddMousePosEvent(inside.x, inside.y); frame();
            const float before_scroll = content->Scroll.y;
            io.AddMouseWheelEvent(0.f, -10.f); frame(); frame();
            HOST_CHECK(content->Scroll.y > before_scroll + 0.5f);
            HOST_CHECK(widgets.count("AO"));
            if (widgets.count("AO")) {
                const ImRect after = widgets.at("AO");
                HOST_CHECK(std::fabs(after.Min.x - strip_tab.Min.x) < 0.5f &&
                           std::fabs(after.Min.y - strip_tab.Min.y) < 0.5f);
                HOST_CHECK(after.Max.y <= content->Pos.y + 2.f);
            }
        }
        /* One home per subsystem, verified on the catalog itself. */
        {
            const psu_debug::DebugCatalog& cat = psu_debug::default_catalog();
            int bloom_fields = 0, ao_fields = 0;
            for (std::size_t i = 0; i < cat.field_count(); ++i) {
                const psu_debug::FieldDef* f = cat.field_at(i);
                if (std::strncmp(f->id, "graphics.", 9) != 0) continue;
                if (std::strstr(f->id, "bloom") || std::strstr(f->id, "glow") || std::strstr(f->id, "glare")) {
                    HOST_CHECK(std::strcmp(f->section, "bloom") == 0); ++bloom_fields;
                }
                if (std::strncmp(f->id, "graphics.lighting.ao", 20) == 0) {
                    HOST_CHECK(std::strcmp(f->section, "ao") == 0); ++ao_fields;
                }
            }
            HOST_CHECK(bloom_fields > 0 && ao_fields > 0);
        }
        psu_ui::psu_debug_description_observer = nullptr;
        ImGui::DestroyContext();
    }
    /* Menu bar, tool visibility and window movement persist through the
       WorkspaceState rather than through ImGui ini state. */
    {
        ImGui::CreateContext(); auto& io = ImGui::GetIO(); io.IniFilename = nullptr; io.LogFilename = nullptr;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        ImGui::GetPlatformIO().Renderer_TextureMaxWidth = 4096; ImGui::GetPlatformIO().Renderer_TextureMaxHeight = 4096;
        ImGui::GetCurrentContext()->TestEngineHookItems = true;
        unsigned w = 1920, h = 1200; float scale = psu_debug_page_scale(h, 1, 0);
        psu_debug_apply_style(scale);
        io.DisplaySize = ImVec2(float(w), float(h)); io.DeltaTime = 1.f / 60.f;
        s.width = w; s.height = h; s.debug_mode = PSU_DEBUG_MODE_WORKSPACE;
        psu_debug::WorkspaceState ws = make_workspace(w, h, scale, true);
        /* Keep the first row clear of the menu bar so the menu is clickable. */
        for (std::size_t i = 0; i < 5; ++i) ws.tools[i].y += 48.f;
        auto frame = [&]() {
            PsuDebugCommand cmd{}; bounds.clear(); widgets.clear();
            ImGui::NewFrame();
            psu_debug_panel(&s, w, h, 21, scale, &cmd, true, nullptr, nullptr, nullptr, &ws);
            ImGui::Render(); mock_textures(ImGui::GetDrawData()); return cmd;
        };
        auto click = [&](const char* label) {
            if (!widgets.count(label)) { fprintf(stderr, "missing widget: %s\n", label); for (auto& kv : widgets) fprintf(stderr, "  have [%s]\n", kv.first.c_str()); }
            HOST_CHECK(widgets.count(label));
            const ImRect r = widgets.at(label);
            auto pos = r.GetCenter();
            io.AddMousePosEvent(pos.x, pos.y); HOST_CHECK(!frame().mask);
            io.AddMouseButtonEvent(0, true); auto down = frame();
            io.AddMouseButtonEvent(0, false); auto up = frame();
            HOST_CHECK(!(down.mask && up.mask)); ++clicks;
            return down.mask ? down : up;
        };
        frame(); frame();
        HOST_CHECK(find_main_menu_bar());
        HOST_CHECK(count_tool_windows() == 6);
        HOST_CHECK(widgets.count("Tools") && widgets.count("System") && widgets.count("Graphics") &&
                   widgets.count("Game") && widgets.count("UI"));
        click("Tools"); frame();
        HOST_CHECK(widgets.count("Close all tools") && widgets.count("Open all tools") && widgets.count("Reset layout"));
        click("Close all tools"); frame(); frame();
        for (std::size_t i = 0; i < 6; ++i) HOST_CHECK(!ws.tools[i].visible);
        HOST_CHECK(ws.dirty && count_tool_windows() == 0);
        click("Tools"); frame();
        click("Open all tools"); frame(); frame();
        for (std::size_t i = 0; i < 6; ++i) HOST_CHECK(ws.tools[i].visible);
        HOST_CHECK(count_tool_windows() == 6);
        /* Drag the Pacing tool by its title bar and read the state back. */
        ImGuiWindow* pacing = find_tool_window(tool_windows[3]);
        HOST_CHECK(pacing != nullptr);
        const ImVec2 start = pacing->TitleBarRect().GetCenter();
        const float old_x = ws.tools[3].x, old_y = ws.tools[3].y;
        io.AddMousePosEvent(start.x, start.y); frame();
        io.AddMouseButtonEvent(0, true); frame();
        io.AddMousePosEvent(start.x + 40.f, start.y + 30.f); frame();
        io.AddMousePosEvent(start.x + 80.f, start.y + 60.f); frame();
        io.AddMouseButtonEvent(0, false); frame();
        frame();
        HOST_CHECK(ws.tools[3].x > old_x + 40.f && ws.tools[3].y > old_y + 30.f);
        HOST_CHECK(ws.dirty && ws.tools[3].applied);
        pacing = find_tool_window(tool_windows[3]);
        HOST_CHECK(pacing != nullptr && std::fabs(pacing->Pos.x - ws.tools[3].x) < 1.5f &&
                   std::fabs(pacing->Pos.y - ws.tools[3].y) < 1.5f);
        const float moved_x = ws.tools[3].x, moved_y = ws.tools[3].y;
        frame();
        HOST_CHECK(ws.tools[3].x == moved_x && ws.tools[3].y == moved_y);
        /* Reset layout restores default visibility and an on-screen grid. */
        click("Tools"); frame();
        click("Reset layout"); frame(); frame();
        const auto& catalog = psu_debug::default_catalog();
        for (std::size_t i = 0; i < catalog.window_count(); ++i) {
            const psu_debug::WindowDef* def = catalog.window_at(i);
            HOST_CHECK(ws.tools[i].visible == def->default_open);
            HOST_CHECK(ws.tools[i].x >= 0.f && ws.tools[i].y >= 0.f && ws.tools[i].x + ws.tools[i].w <= float(w) + 0.5f &&
                       ws.tools[i].y + ws.tools[i].h <= float(h) + 0.5f);
        }
        HOST_CHECK(count_tool_windows() == 2 && ws.dirty);
        ImGui::DestroyContext();
    }
    /* Appearance tool: live updates and plugin preference INI persistence. */
    {
        const char* ini_env = std::getenv("PSU_TEST_PREFS_INI");
        HOST_CHECK(ini_env != nullptr && *ini_env);
        test_prefs_path = ini_env ? ini_env : "";
        HOST_CHECK(!test_prefs_path.empty());
        const std::string initial =
            "; preference test comment\r\n"
            "[Other]\r\nKeep=1\r\n\r\n"
            "[Workspace]\r\nBackgroundOpacity=999\r\nFontSize=1\r\nUIScale=500\r\nUnknown=7\r\n";
        {
            std::ofstream out(test_prefs_path, std::ios::binary | std::ios::trunc);
            out.write(initial.data(), (std::streamsize)initial.size());
            HOST_CHECK(out.good());
        }
        psu_prefs::WorkspaceAppearance loaded;
        HOST_CHECK(psu_prefs::load_ini_file(test_prefs_path.c_str(), loaded));
        HOST_CHECK(loaded.background_opacity == 100 && loaded.font_size == 12 && loaded.ui_scale == 150);
        psu_prefs::reset_appearance();
        psu_prefs::change_handler() = &test_save_prefs;
        ImGui::CreateContext(); auto& io = ImGui::GetIO(); io.IniFilename = nullptr; io.LogFilename = nullptr;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        ImGui::GetPlatformIO().Renderer_TextureMaxWidth = 4096; ImGui::GetPlatformIO().Renderer_TextureMaxHeight = 4096;
        ImGui::GetCurrentContext()->TestEngineHookItems = true;
        unsigned w = 1280, h = 720; float scale = 1.f;
        psu_debug_apply_style(scale);
        io.DisplaySize = ImVec2(float(w), float(h)); io.DeltaTime = 1.f / 60.f;
        s.page = 0; s.width = w; s.height = h; s.debug_mode = PSU_DEBUG_MODE_WORKSPACE;
        psu_debug::WorkspaceState aws = make_workspace(w, h, scale, false);
        for (std::size_t i = 0; i < 6; ++i) aws.tools[i].visible = false;
        aws.tools[5].visible = true; aws.tools[5].w = 380.f; aws.tools[5].h = 300.f; aws.tools[5].applied = false;
        auto aframe = [&]() {
            PsuDebugCommand cmd{}; bounds.clear(); widgets.clear();
            ImGui::NewFrame();
            psu_debug_panel(&s, w, h, 35, scale, &cmd, true, nullptr, &mem, nullptr, &aws);
            ImGui::Render(); mock_textures(ImGui::GetDrawData()); return cmd;
        };
        aframe(); aframe();
        HOST_CHECK(find_tool_window(tool_windows[5]) != nullptr);
        HOST_CHECK(widgets.count("##appearance.background_opacity"));
        HOST_CHECK(widgets.count("##appearance.font_size"));
        HOST_CHECK(widgets.count("##appearance.ui_scale"));
        auto aclick = [&](const char* label) {
            HOST_CHECK(widgets.count(label));
            if (!widgets.count(label)) return;
            const ImRect r = widgets.at(label); const ImVec2 pos = r.GetCenter();
            io.AddMousePosEvent(pos.x, pos.y); aframe();
            io.AddMouseButtonEvent(0, true); aframe();
            io.AddMouseButtonEvent(0, false); aframe(); aframe();
        };
        aclick("##appearance.background_opacity");
        aclick("##appearance.font_size");
        aclick("##appearance.ui_scale");
        const psu_prefs::WorkspaceAppearance live = psu_prefs::current_appearance();
        HOST_CHECK(live.background_opacity >= 40 && live.background_opacity <= 100 && live.background_opacity != 94);
        HOST_CHECK(live.font_size >= 12 && live.font_size <= 24 && live.font_size != 14);
        HOST_CHECK(live.ui_scale >= 75 && live.ui_scale <= 150 && live.ui_scale != 100);
        psu_debug_apply_style(scale, live);
        ImGuiStyle& st = ImGui::GetStyle();
        HOST_CHECK(std::fabs(st.Colors[ImGuiCol_WindowBg].w - float(live.background_opacity) / 100.f) < 0.002f);
        HOST_CHECK(std::fabs(st.Colors[ImGuiCol_ChildBg].w - float(live.background_opacity) / 100.f) < 0.002f);
        HOST_CHECK(std::fabs(st.FontSizeBase - float(live.font_size)) < 0.01f);
        HOST_CHECK(std::fabs(psu_prefs::effective_scale(2.f, live) - 2.f * float(live.ui_scale) / 100.f) < 0.001f);
        /* The changed style renders without resetting context or losing data. */
        aframe();
        psu_prefs::WorkspaceAppearance persisted;
        HOST_CHECK(psu_prefs::load_ini_file(test_prefs_path.c_str(), persisted));
        HOST_CHECK(persisted == live);
        std::string written;
        HOST_CHECK(psu_prefs::read_ini_file(test_prefs_path.c_str(), written));
        HOST_CHECK(written.find("; preference test comment") != std::string::npos);
        HOST_CHECK(written.find("[Other]") != std::string::npos && written.find("Keep=1") != std::string::npos);
        HOST_CHECK(written.find("Unknown=7") != std::string::npos);
        HOST_CHECK(written.find("[Workspace]") != std::string::npos);
        psu_prefs::reset_appearance();
        psu_debug_apply_style(scale);
        st = ImGui::GetStyle();
        HOST_CHECK(std::fabs(st.Colors[ImGuiCol_WindowBg].w - PSU_DEBUG_WINDOW_ALPHA) < 0.0005f);
        HOST_CHECK(std::fabs(st.FontSizeBase - 14.f) < 0.01f);
        HOST_CHECK(std::fabs(psu_prefs::effective_scale(1.5f, psu_prefs::WorkspaceAppearance{}) - 1.5f) < 0.001f);
        psu_prefs::change_handler() = nullptr;
        ImGui::DestroyContext();
    }
    /* HUD mode: the HUD is the only window, is non-interactive and draws from
       the snapshot; the workspace bits are independent of the HUD bit. */
    {
        ImGui::CreateContext(); auto& io = ImGui::GetIO(); io.IniFilename = nullptr; io.LogFilename = nullptr;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        ImGui::GetPlatformIO().Renderer_TextureMaxWidth = 4096; ImGui::GetPlatformIO().Renderer_TextureMaxHeight = 4096;
        ImGui::GetCurrentContext()->TestEngineHookItems = true;
        unsigned w = 1280, h = 720; float scale = 1.f;
        psu_debug_apply_style(scale);
        io.DisplaySize = ImVec2(float(w), float(h)); io.DeltaTime = 1.f / 60.f;
        PsuDebugSnapshot hs = s;
        hs.debug_mode = PSU_DEBUG_MODE_HUD; hs.width = w; hs.height = h; hs.ready = 1;
        hs.frequency = 10000000; hs.native_interval = 166667;
        hs.present_sample_successes = 30; hs.present_sample_elapsed = 5000000; hs.present_sample_frequency = 10000000;
        psu_debug::WorkspaceState hws = make_workspace(w, h, scale, true);
        auto hud_frame = [&](bool interactive, PsuHitMap* hits) {
            PsuDebugCommand cmd{}; bounds.clear(); widgets.clear();
            ImGui::NewFrame();
            psu_debug_panel(&hs, w, h, 21, scale, &cmd, interactive, hits, nullptr, nullptr, &hws);
            ImGui::Render();
            auto* data = ImGui::GetDrawData(); HOST_CHECK(data && data->Valid); mock_textures(data);
            HOST_CHECK(!cmd.mask);
            bool translucent = false;
            for (int i = 0; data && i < data->CmdListsCount; i++) for (auto& v : data->CmdLists[i]->VtxBuffer) {
                HOST_CHECK(std::isfinite(v.pos.x) && std::isfinite(v.pos.y));
                unsigned alpha = (v.col >> IM_COL32_A_SHIFT) & 0xFF;
                if (alpha > 0 && alpha < 255) translucent = true;
            }
            return std::make_pair(data ? data->TotalVtxCount : 0, translucent);
        };
        PsuHitMap hud_hits{};
        std::pair<int, bool> full{0, false};
        for (int i = 0; i < 4; ++i) {
            full = hud_frame(true, &hud_hits);
            HOST_CHECK(hud_hits.count == 0 && !hud_hits.overflow);
        }
        ImGuiWindow* hud = find_hud_window();
        HOST_CHECK(hud != nullptr && count_tool_windows() == 0);
        HOST_CHECK(full.first > 0 && full.second);
        if (hud) {
            HOST_CHECK(hud->Pos.x >= 0.f && hud->Pos.y >= 0.f && hud->Pos.x + hud->Size.x <= float(w) + 0.5f &&
                       hud->Pos.y + hud->Size.y <= float(h) + 0.5f);
        }
        /* Clicking the HUD does not reach any tool or emit a command. */
        if (hud) {
            const ImVec2 center = hud->Rect().GetCenter();
            io.AddMousePosEvent(center.x, center.y); hud_frame(true, &hud_hits);
            io.AddMouseButtonEvent(0, true); hud_frame(true, &hud_hits);
            io.AddMouseButtonEvent(0, false); hud_frame(true, &hud_hits);
            HOST_CHECK(hud_hits.count == 0);
        }
        /* The FPS and simulation lines disappear when samples are unavailable,
           so the HUD vertex output follows the snapshot. */
        hs.present_sample_elapsed = 0; hs.present_sample_successes = 0; hs.present_sample_frequency = 0;
        hs.frequency = 0; hs.native_interval = 0;
        std::pair<int, bool> minimal{0, false};
        for (int i = 0; i < 3; ++i) minimal = hud_frame(true, &hud_hits);
        HOST_CHECK(minimal.first > 0 && full.first > minimal.first);
        /* HUD and workspace bits render together, and only workspace adds hit rects. */
        hs.debug_mode = PSU_DEBUG_MODE_WORKSPACE | PSU_DEBUG_MODE_HUD;
        hs.present_sample_elapsed = 5000000; hs.present_sample_successes = 30; hs.present_sample_frequency = 10000000;
        hs.frequency = 10000000; hs.native_interval = 166667;
        PsuHitMap both_hits{};
        for (int i = 0; i < 4; ++i) hud_frame(true, &both_hits);
        HOST_CHECK(find_hud_window() != nullptr && count_tool_windows() == 6);
        HOST_CHECK(both_hits.count > 0 && !both_hits.overflow);
        ImGui::DestroyContext();
    }
    /* A fresh context verifies live engine data rendered through the workspace
       follows the memory mock (the Display tab shows the engine width). */
    {
        ImGui::CreateContext(); auto& io = ImGui::GetIO(); io.IniFilename = nullptr; io.LogFilename = nullptr;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        ImGui::GetPlatformIO().Renderer_TextureMaxWidth = 4096; ImGui::GetPlatformIO().Renderer_TextureMaxHeight = 4096;
        ImGui::GetCurrentContext()->TestEngineHookItems = true;
        unsigned w = 1280, h = 720; float scale = 1.f;
        psu_debug_apply_style(scale);
        io.DisplaySize = ImVec2(float(w), float(h)); io.DeltaTime = 1.f / 60.f;
        PsuDebugSnapshot es = s; es.executable = psu_debug::EXEC_AOTI_OFFLINE; es.width = 640; es.height = 360;
        es.debug_mode = PSU_DEBUG_MODE_WORKSPACE;
        psu_debug::SocketInfo sock{};
        psu_debug::WorkspaceState ws = make_workspace(w, h, scale, true);
        auto frame = [&](bool interactive = true) {
            ImGui::NewFrame(); bounds.clear(); widgets.clear();
            psu_debug_panel(&es, w, h, 35, scale, nullptr, interactive, nullptr, &mem, &sock, &ws);
            ImGui::Render(); auto* d = ImGui::GetDrawData(); mock_textures(d); return d ? d->TotalVtxCount : 0; };
        frame(); frame();
        auto click = [&](const char* label) {
            HOST_CHECK(widgets.count(label)); ImRect r = widgets.at(label); ImVec2 pos = r.GetCenter();
            io.AddMousePosEvent(pos.x, pos.y); frame(); io.AddMouseButtonEvent(0, true); frame();
            io.AddMouseButtonEvent(0, false); frame(); frame();
        };
        for (int attempt = 0; attempt < 3 && !tab_selected("Display"); ++attempt) { click("Display"); frame(); }
        HOST_CHECK(tab_selected("Display"));
        mem.u32(0xA6C750, 640);
        int before = frame();
        mem.u32(0xA6C750, 12345);
        int after = frame();
        HOST_CHECK(before > 0 && after != before);
        ImGui::DestroyContext();
    }
    printf("%d real ImGui workspace frames, %lld vertices, 6 windows/25 tabs, translucent windows, HUD/menu/interaction PASS\n", cases, total_vertices);
    printf("%d actual mouse interactions across tabs, menus, windows and controls PASS\n", clicks);
    return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    p = Path(tmp) / 'test.cpp'
    p.write_text(source)
    exe = Path(tmp) / 'test'
    subprocess.run(['clang++', '-DIMGUI_ENABLE_TEST_ENGINE', '-std=c++17', '-O0', '-g', '-fsanitize=address,undefined',
                    '-fno-omit-frame-pointer', '-I' + str(vendor), '-I' + str(root / 'debug'), str(p),
                    *[str(vendor / x) for x in ('imgui.cpp', 'imgui_draw.cpp', 'imgui_tables.cpp', 'imgui_widgets.cpp')],
                    str(root / 'debug/safe_memory_win32.cpp'), '-o', str(exe)], check=True)
    env = dict(os.environ)
    env['PSU_TEST_PREFS_INI'] = str(Path(tmp) / 'psu-fix-test.ini')
    subprocess.run([str(exe)], check=True, env=env)
