#define NOMINMAX
#include <windows.h>
#include <d3d9.h>
#include <shlobj.h>
#include <commdlg.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <bcrypt.h>
#include <array>
#include <chrono>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <system_error>
#include <vector>
#include "imgui.h"
#include "imgui_internal.h"
#include "imgui_impl_dx9.h"
#include "imgui_impl_win32.h"
#include "../third_party/shaderwall-ui/ui_workspace.h"
#include "../third_party/shaderwall-ui/ui_document.h"
#include "schema.h"
#include "display_preview.h"
#include "resolution.h"
#include "resolution_selection.h"
#include "sha256_win32.h"

#include "config_win32.h"
#include "self_test.h"
#include "field_ui.h"
#include "controller_ui.h"
#include "workspace_theme.h"
#include "install_paths.h"
#include "settings_transfer_win32.h"
#include "binding_ui.h"
#include "keyboard_listen.h"
#include "edit_history.h"
#include "departure.h"
#include "change_review.h"
#include "change_review_ui.h"
#include "search_index.h"
#include "monitor_catalog_win32.h"
#include "monitor_identify.h"
#include "display_preview_ui.h"
#include "graphics_options.h"
#include "graphics_layout.h"
#include "dependency_notes.h"
#include "frame_pacer.h"
#include "stream_bytes.h"

static Config game, plugin;
static ControllerPage controller_page;
static psuset::KeyboardListen keyboard_listen;
static psuset::EditHistory edit_history;
static psuset::EditState edit_state()
{
    return {game.doc.draft, plugin.doc.draft};
}
static void reset_history()
{
    edit_history.reset(edit_state());
}
static void edit_step(bool redo)
{
    edit_history.observe(edit_state());
    auto state = redo ? edit_history.redo() : edit_history.undo();
    if (!state)
        return;
    keyboard_listen.cancel();
    controller_page.cancel();
    // Profile schema only grows until reload/save. Keep appended fields so
    // redo can restore a removed or newly created profile by stable index.
    state->game.resize(game.fields.size());
    state->plugin.resize(plugin.fields.size());
    game.doc.draft = std::move(state->game);
    plugin.doc.draft = std::move(state->plugin);
}
static std::vector<swui::Page> pages;
static int selected = 0, last = -1;
static std::string status;
static std::string search_query;
static std::optional<psuset::SettingLocation> search_jump;
static bool search_modified_only = false;
// Import candidates own their schema and drafts until the user accepts.
struct ImportReview
{
    Config game, plugin;
};
static std::optional<ImportReview> pending_import;
static bool open_import_review = false, open_change_review = false;

static fs::path game_exe, default_exe, default_ini;
static bool launch_allowed = false;
static psuset::Modes resolution_modes = psuset::stock_modes;
static bool resolution_verified = false;
static psuset::MonitorCatalog monitor_catalog;
static psuset::MonitorIdentify monitor_identify;
static std::string launch_status;
static psuset::Modes read_resolution_modes(const fs::path& path)
{
    if (!fs::exists(path))
        throw std::runtime_error("PsuIlluminusOff.exe not found. Select the installation in Advanced.");
    std::ifstream in(path, std::ios::binary);
    if (!in)
        throw std::runtime_error("Cannot read offline executable.");
    return psuset::read_modes(psuset::read_exact_bytes(in, psuset::exe_size), psuset::sha256);
}
// Executable inspection is optional display metadata, never a launch gate.
static void refresh_resolution_modes()
{
    resolution_verified = false;
    resolution_modes = psuset::stock_modes;
    try
    {
        resolution_modes = read_resolution_modes(game_exe);
        resolution_verified = true;
    }
    catch (const std::exception&)
    {
        // Modified or unknown layout: display clearly marked stock choices.
    }
    for (auto& f : game.fields)
        if (f.key == "RESOLUTION")
        {
            f.choices.clear();
            for (unsigned i = 0; i < 6; ++i)
                f.choices.push_back({std::to_string(i), std::to_string(resolution_modes[2 * i]) + " × " +
                                                            std::to_string(resolution_modes[2 * i + 1]) + " (slot " +
                                                            std::to_string(i) + ")"});
        }
}
static void refresh_launcher()
{
    launch_allowed = false;
    try
    {
        launch_status = psuset::launcher_problem({game_exe, game.path, plugin.path}, default_ini);
        launch_allowed = launch_status.empty();
    }
    catch (const std::exception& e)
    {
        launch_status = e.what();
    }
}
static void refresh_installation()
{
    refresh_launcher();
    refresh_resolution_modes();
    reset_history();
}
static bool save_all()
{
    keyboard_listen.cancel();
    controller_page.cancel();
    const auto started = std::chrono::steady_clock::now();
    const auto original_game = game.doc.original, original_plugin = plugin.doc.original;
    try
    {
        save_pair(game, plugin);
        reset_history();
        const auto elapsed =
            std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - started).count();
        OutputDebugStringA(("PSU Settings: Save changes " + std::to_string(elapsed) + " ms\n").c_str());
        status = "Saved. Restart PSU to apply.";
        return true;
    }
    catch (const std::exception& e)
    {
        const bool committed = original_game != game.doc.original || original_plugin != plugin.doc.original;
        if (committed)
            reset_history();
        status = std::string("Save stopped: ") + e.what();
        if (committed)
            status += " Already committed changes remain saved.";
        return false;
    }
}
static void launch_game()
{
    keyboard_listen.cancel();
    refresh_launcher();
    if (!launch_allowed)
    {
        status = launch_status;
        return;
    }
    try
    {
        if (game_running())
        {
            status = "Close the running game, launcher or options utility first.";
            return;
        }
    }
    catch (const std::exception& e)
    {
        status = e.what();
        return;
    }
    if ((game.dirty() || plugin.dirty()) && !save_all())
        return;
    if (game.dirty() || plugin.dirty())
    {
        status = "Unsaved changes remain; launch cancelled.";
        return;
    }
    controller_page.stop();
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    auto dir = game_exe.parent_path();
    const auto launcher = psuset::launcher_path(game_exe);
    if (!CreateProcessW(launcher.c_str(), nullptr, nullptr, nullptr, FALSE, 0, nullptr, dir.c_str(), &si, &pi))
    {
        status = "Could not open the game launcher.";
        return;
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    status = "";
}

static HWND hwnd;
static IDirect3D9* d3d;
static IDirect3DDevice9* device;
static D3DPRESENT_PARAMETERS pp{};
static bool resize = false;
static psuset::FramePacer frame_pacer;
static std::uint64_t ui_now()
{
    return std::uint64_t(
        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch())
            .count());
}
static void wait_messages(DWORD delay)
{
    MsgWaitForMultipleObjectsEx(0, nullptr, delay, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
}
static unsigned pending_width = 0, pending_height = 0;
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);
// Read only installed Windows font faces. No font files are distributed and
// failure to locate an optional face must not prevent the editor opening.
static void init_fonts()
{
    ImFont* body = nullptr;
    ImFont* heading = nullptr;
    wchar_t dir[MAX_PATH]{};
    const UINT n = GetWindowsDirectoryW(dir, MAX_PATH);
    if (n && n < MAX_PATH)
    {
        const fs::path root = fs::path(dir) / L"Fonts";
        auto load = [&](const wchar_t* name) -> ImFont*
        {
            try
            {
                const auto raw = bytes(root / name);
                if (!raw || raw->size() < 12 || raw->size() > 32 * 1024 * 1024)
                    return nullptr;
                // Only installed OpenType/TrueType faces; do not interpret arbitrary files.
                if (raw->compare(0, 4, std::string("\0\1\0\0", 4)) != 0 && raw->compare(0, 4, "OTTO") != 0)
                    return nullptr;
                void* data = ImGui::MemAlloc(raw->size());
                if (!data)
                    return nullptr;
                std::memcpy(data, raw->data(), raw->size());
                return ImGui::GetIO().Fonts->AddFontFromMemoryTTF(data, int(raw->size()));
            }
            catch (const std::exception&)
            {
                return nullptr;
            }
        };
        body = load(L"segoeui.ttf");
        if (body)
        {
            heading = load(L"seguisb.ttf");
            if (!heading)
                heading = load(L"segoeuib.ttf");
        }
        else if ((body = load(L"tahoma.ttf")))
            heading = load(L"tahomabd.ttf");
        else if ((body = load(L"arial.ttf")))
            heading = load(L"arialbd.ttf");
    }
    psuset::theme::set_fonts(body, heading);
}
// Maintain logical window dimensions across DPI changes, but never require a
// window larger than the actual monitor's work area.
static POINT window_extent(HMONITOR monitor, LONG width, LONG height)
{
    const float dpi = ImGui_ImplWin32_GetDpiScaleForMonitor(monitor);
    POINT size{static_cast<LONG>(std::round(width * dpi)), static_cast<LONG>(std::round(height * dpi))};
    MONITORINFO info{sizeof(info)};
    if (GetMonitorInfoW(monitor, &info))
    {
        size.x = std::min(size.x, info.rcWork.right - info.rcWork.left);
        size.y = std::min(size.y, info.rcWork.bottom - info.rcWork.top);
    }
    return size;
}
// A native modal also works when the renderer is lost or minimized.
// A failed save must never authorize departure, even after a partial commit.
static bool confirm_departure(const wchar_t* question)
{
    return psuset::allow_departure(
        game.dirty() || plugin.dirty(),
        [&]
        {
            keyboard_listen.cancel();
            controller_page.cancel();
            const int result = MessageBoxW(hwnd, question, L"PSU Settings",
                                           MB_YESNOCANCEL | MB_ICONQUESTION | MB_DEFBUTTON3);
            if (result == IDYES)
                return psuset::DepartureChoice::Save;
            if (result == IDNO)
                return psuset::DepartureChoice::Discard;
            return psuset::DepartureChoice::Cancel;
        },
        []
        {
            if (save_all() && !game.dirty() && !plugin.dirty())
                return true;
            MessageBoxW(hwnd, L"Settings could not be fully saved. The editor will stay open. See the status for details.",
                        L"PSU Settings", MB_OK | MB_ICONERROR);
            return false;
        });
}
static void select_installation(const fs::path& exe, const fs::path& ini)
{
    try
    {
        const auto paths = psuset::installation(exe, ini);
        if (!confirm_departure(L"Save changes before switching installations?\nYes: Save    No: Discard"))
            return;
        // Discard only takes effect when loading both new documents succeeds.
        keyboard_listen.cancel();
        controller_page.stop();
        search_query.clear();
        search_modified_only = false;
        search_jump.reset();
        psuset::load_installation(game, plugin, paths);
        controller_page.profiles.selected.clear();
        game_exe = paths.executable;
        refresh_installation();
        status = "";
    }
    catch (const std::exception& e)
    {
        status = e.what();
    }
}
static std::optional<fs::path> pick_path(const fs::path& current, bool executable)
{
    // Explorer-style Unicode dialog; do not change the current directory.
    wchar_t file[32768]{};
    const auto name = current.filename().wstring();
    if (name.size() < 32768)
        std::copy(name.begin(), name.end(), file);
    const auto dir = current.parent_path().wstring();
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFilter =
        executable ? L"AOTI offline executable\0PsuIlluminusOff.exe\0\0" : L"INI configuration\0*.ini\0\0";
    ofn.lpstrFile = file;
    ofn.nMaxFile = 32768;
    ofn.lpstrInitialDir = dir.c_str();
    ofn.lpstrTitle = executable ? L"Select AOTI offline executable" : L"Select original game configuration";
    ofn.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_HIDEREADONLY;
    if (GetOpenFileNameW(&ofn))
        return fs::path(file);
    if (CommDlgExtendedError())
        status = "Could not open the file selection dialog.";
    return {};
}
static std::optional<fs::path> transfer_dialog(bool exporting)
{
    wchar_t file[32768]{};
    if (exporting)
    {
        constexpr wchar_t suggested[] = L"PSUSettings.psusettings";
        std::copy(std::begin(suggested), std::end(suggested), file);
    }
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFilter = L"PSU settings snapshot (*.psusettings)\0*.psusettings\0\0";
    ofn.lpstrFile = file;
    ofn.nMaxFile = 32768;
    ofn.lpstrDefExt = L"psusettings";
    ofn.lpstrTitle = exporting ? L"Export current settings draft" : L"Import settings snapshot";
    ofn.Flags =
        OFN_EXPLORER | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_HIDEREADONLY | (exporting ? 0 : OFN_FILEMUSTEXIST);
    if (exporting ? GetSaveFileNameW(&ofn) : GetOpenFileNameW(&ofn))
    {
        const auto path = psuset::normalized_path(fs::path(file));
        if (CompareStringOrdinal(path.extension().c_str(), -1, L".psusettings", -1, TRUE) != CSTR_EQUAL)
            throw std::runtime_error("Use a .psusettings file.");
        if (psuset::same_path(path, game.path) || psuset::same_path(path, plugin.path))
            throw std::runtime_error("Choose a separate settings snapshot, not a live INI.");
        return path;
    }
    if (CommDlgExtendedError())
        throw std::runtime_error("Could not open settings file dialog.");
    return {};
}
static bool navigate_to(psuset::SettingLocation location)
{
    const auto page =
        std::find_if(pages.begin(), pages.end(), [&](const swui::Page& p) { return p.id == location.page; });
    if (page == pages.end())
        return false;
    keyboard_listen.cancel();
    controller_page.cancel();
    if (location.plugin && location.section == "Controller")
        controller_page.profiles.selected.clear();
    search_jump = std::move(location);
    selected = int(page - pages.begin());
    search_query.clear();
    search_modified_only = false;
    return true;
}
static bool modern_backend()
{
    return ControllerPage::value(plugin, plugin.doc.draft, ControllerPage::index(plugin, "ModernControllers")) == 1;
}
static std::optional<psuset::SettingLocation> review_destination(const psuset::ReviewChange& change)
{
    const auto& c = change.plugin ? plugin : game;
    const auto& f = c.fields.at(change.index);
    const auto unit = psuset::review_unit(f, change.plugin);
    if (unit == "resolution")
        return psuset::SettingLocation{false, "Display", "screen", "RESOLUTION"};
    if (f.section == "ControllerProfiles" || f.key == "RadialMovement")
        return {};
    if (!change.plugin && f.page == "Gamepad" && modern_backend())
        return {};
    if (change.plugin && f.section.rfind("Controller.", 0) == 0)
    {
        if (!modern_backend() || !ProfileEditor::has(plugin, f.section))
            return {};
        // A profile unit may contain many values; reveal the profile controls.
        return psuset::SettingLocation{true, "Controller", f.section, "Name"};
    }
    if (change.plugin && f.section == "Controller" && !modern_backend())
        return {};
    return psuset::SettingLocation{change.plugin, std::string(psuset::review_page(f, change.plugin)), f.section, f.key};
}
static std::vector<psuset::ReviewChange> current_review_units(const Config& next_game, const Config& next_plugin,
                                                              bool importing)
{
    return psuset::review_units(next_game.fields, next_plugin.fields, importing ? game.doc.draft : game.doc.base,
                                next_game.doc.draft, importing ? plugin.doc.draft : plugin.doc.base,
                                next_plugin.doc.draft);
}
static std::vector<psuset::ReviewRow> review_rows(const Config& next_game, const Config& next_plugin, bool importing)
{
    const auto& before_game = importing ? game.doc.draft : game.doc.base;
    const auto& before_plugin = importing ? plugin.doc.draft : plugin.doc.base;
    const auto changes = psuset::review_changes(before_game, next_game.doc.draft, before_plugin, next_plugin.doc.draft);
    const auto units = current_review_units(next_game, next_plugin, importing);
    std::vector<psuset::ReviewRow> rows;
    rows.reserve(units.size());
    for (const auto& change : units)
    {
        const auto& c = change.plugin ? next_plugin : next_game;
        const auto& before = change.plugin ? before_plugin : before_game;
        const auto& f = c.fields.at(change.index);
        const bool profile = change.plugin && f.section.rfind("Controller.", 0) == 0;
        const auto old = psuset::review_value(before, change.index),
                   value = psuset::review_value(c.doc.draft, change.index);
        auto label = [&](const psuset::Value& v)
        {
            if (!v && profile)
                return std::string("Inherited / not set");
            if (v && profile && f.key == "Name")
                return *v;
            if (v && psuset::display_dimension(f))
                return *v + " px";
            return psuset::value_label(f, v);
        };
        std::string category(psuset::review_page(f, change.plugin));
        if (profile)
        {
            const auto name = psupad::profile_field(c.fields, f.section, "Name");
            auto title = psuset::review_value(c.doc.draft, name);
            if (!title)
                title = psuset::review_value(before, name);
            category += " / " + title.value_or("Profile");
        }
        else
            category += change.plugin ? " / Enhancement" : " / Game";
        const auto unit = psuset::review_unit(f, change.plugin);
        psuset::ReviewRow row{std::move(category), f.label,      f.section + "/" + f.key,
                              label(old),          label(value), !importing && review_destination(change).has_value()};
        if (unit == "resolution")
        {
            // The three stored keys are presented as one visible resolution.
            auto resolution_label = [&](const Values& g, const Values& p)
            {
                auto get = [](const Config& c, const Values& v, const char* section, const char* key)
                { return psuset::review_value(v, psupad::profile_field(c.fields, section, key)); };
                const psuset::ResolutionDraft d{get(next_game, g, "screen", "RESOLUTION"),
                                                get(next_plugin, p, "Display", "Width"),
                                                get(next_plugin, p, "Display", "Height")};
                const auto s = psuset::requested_size(resolution_modes, d);
                std::string text = s ? std::to_string(s->width) + " × " + std::to_string(s->height)
                                   : !d.slot && psuset::override_disabled(d) ? "Game default"
                                                                             : "Existing configuration";
                text += "\nSlot: " + d.slot.value_or("Default") + "; override: " + d.width.value_or("Default") + " × " +
                        d.height.value_or("Default");
                return text;
            };
            row.category = "Display";
            row.setting = "Resolution";
            row.detail = "Native resolution slot and both override dimensions";
            row.before = resolution_label(before_game, before_plugin);
            row.after = resolution_label(next_game.doc.draft, next_plugin.doc.draft);
        }
        else if (profile || unit == "confirm-cancel")
        {
            row.setting = profile ? "Controller profile" : "Confirm / cancel bindings";
            row.before.clear();
            row.after.clear();
            for (const auto& member : changes)
            {
                const auto& mc = member.plugin ? next_plugin : next_game;
                const auto& mf = mc.fields.at(member.index);
                if (psuset::review_unit(mf, member.plugin) != unit)
                    continue;
                const auto& mb = member.plugin ? before_plugin : before_game;
                auto display = [&](const psuset::Value& v)
                {
                    if (!v && profile)
                        return std::string("Inherited / not set");
                    if (v && profile && mf.key == "Name")
                        return *v;
                    return psuset::value_label(mf, v);
                };
                if (!row.before.empty())
                {
                    row.before += '\n';
                    row.after += '\n';
                }
                row.before += mf.label + ": " + display(psuset::review_value(mb, member.index));
                row.after += mf.label + ": " + display(psuset::review_value(mc.doc.draft, member.index));
            }
        }
        rows.push_back(std::move(row));
    }
    return rows;
}
static void draw_review_dialogs()
{
    if (open_change_review)
    {
        open_change_review = false;
        ImGui::OpenPopup("Pending changes");
    }
    if (open_import_review)
    {
        open_import_review = false;
        ImGui::OpenPopup("Review import");
    }
    auto size = []()
    {
        const auto& io = ImGui::GetIO();
        ImGui::SetNextWindowSize(ImVec2(std::min(swui::dp(780), io.DisplaySize.x * .93f), 0), ImGuiCond_Always);
    };
    if (ImGui::IsPopupOpen("Pending changes"))
        size();
    if (ImGui::BeginPopupModal("Pending changes", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        const auto rows = review_rows(game, plugin, false);
        ImGui::Text("%zu pending changes", rows.size());
        const auto action =
            psuset::draw_review_table(rows, std::min(swui::dp(360), ImGui::GetIO().DisplaySize.y * .55f), true);
        if (action)
        {
            const auto units = current_review_units(game, plugin, false);
            const auto& change = units.at(action->row);
            if (action->restore)
            {
                const auto& c = change.plugin ? plugin : game;
                const auto unit = psuset::review_unit(c.fields.at(change.index), change.plugin);
                psuset::restore_review_unit(game.fields, game.doc.base, game.doc.draft, false, unit);
                psuset::restore_review_unit(plugin.fields, plugin.doc.base, plugin.doc.draft, true, unit);
                edit_history.observe(edit_state());
                status = "Restored saved setting or group.";
            }
            else if (auto dest = review_destination(change))
            {
                if (dest->section.rfind("Controller.", 0) == 0)
                    controller_page.profiles.selected = dest->section;
                if (navigate_to(*dest))
                    ImGui::CloseCurrentPopup();
            }
        }
        const float close_width = swui::button_width("Close");
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.f, ImGui::GetContentRegionAvail().x - close_width));
        if (psuset::theme::command_button("Close", close_width, true, false) ||
            ImGui::IsKeyPressed(ImGuiKey_Escape, false))
            ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    if (ImGui::IsPopupOpen("Review import"))
        size();
    if (ImGui::BeginPopupModal("Review import", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        if (pending_import)
        {
            const auto rows = review_rows(pending_import->game, pending_import->plugin, true);
            ImGui::Text("%zu changes to import", rows.size());
            psuset::draw_review_table(rows, std::min(swui::dp(360), ImGui::GetIO().DisplaySize.y * .55f));
            const float cancel_width = swui::button_width("Cancel"), apply_width = swui::button_width("Apply to draft");
            const float gap = ImGui::GetStyle().ItemSpacing.x;
            const bool beside = ImGui::GetContentRegionAvail().x >= cancel_width + apply_width + gap;
            if (beside)
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - cancel_width -
                                     apply_width - gap);
            if (psuset::theme::command_button("Cancel", cancel_width, true, false) ||
                ImGui::IsKeyPressed(ImGuiKey_Escape, false))
            {
                pending_import.reset();
                ImGui::CloseCurrentPopup();
            }
            else
            {
                if (beside)
                    ImGui::SameLine();
                if (psuset::theme::command_button("Apply to draft", apply_width, !rows.empty(), true))
                {
                    game = std::move(pending_import->game);
                    plugin = std::move(pending_import->plugin);
                    pending_import.reset();
                    edit_history.observe(edit_state());
                    status = "Imported into draft. Review and save changes to apply.";
                    ImGui::CloseCurrentPopup();
                }
            }
        }
        else if (ImGui::Button("Close") || ImGui::IsKeyPressed(ImGuiKey_Escape, false))
            ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}
static void draw_transfer()
{
    psuset::theme::section("Import and export");
    if (ImGui::Button("Import settings"))
    {
        try
        {
            if (auto path = transfer_dialog(false))
            {
                const auto entries = psuset::decode_portable(psuset::read_portable_file(*path));
                keyboard_listen.cancel();
                controller_page.stop();
                // Validate independent candidates; merely opening the review
                // must not mutate either document or the undo history.
                ImportReview candidate{game, plugin};
                psuset::stage_transfer(candidate.game, candidate.plugin, entries);
                pending_import = std::move(candidate);
                open_import_review = true;
            }
        }
        catch (const std::exception& e)
        {
            status = e.what();
        }
    }
    swui::help_tip("Review a snapshot before applying it to the draft. Unlisted settings stay unchanged.");
    ImGui::SameLine();
    if (ImGui::Button("Export settings"))
    {
        try
        {
            if (auto path = transfer_dialog(true))
            {
                psuset::validate_transfer(game, plugin);
                psuset::write_portable_file(*path, psuset::encode_portable(psuset::portable_entries(game, plugin)));
                status = "Exported current settings draft.";
            }
        }
        catch (const std::exception& e)
        {
            status = e.what();
        }
    }
    swui::help_tip("Export the current draft to a new file. Profiles may include device identities; installation "
                   "paths, unknown keys and device mappings are excluded.");
}
static void draw_installation()
{
    psuset::theme::section("Installation and configuration");
    swui::caption("Paths apply until you close Settings.");
    swui::caption("Game executable");
    ImGui::TextWrapped("%s", utf8(game_exe.wstring()).c_str());
    if (ImGui::Button("Browse game executable"))
        if (auto p = pick_path(game_exe, true))
            select_installation(*p, game.path);
    swui::caption("Original game INI");
    ImGui::TextWrapped("%s", utf8(game.path.wstring()).c_str());
    if (ImGui::Button("Browse original INI"))
        if (auto p = pick_path(game.path, false))
            select_installation(game_exe, *p);
    ImGui::SameLine();
    if (ImGui::Button("Use default INI"))
        select_installation(game_exe, default_ini);
    swui::caption("Plugin INI (beside selected game executable)");
    ImGui::TextWrapped("%s", utf8(plugin.path.wstring()).c_str());
    if (ImGui::Button("Reset both paths"))
        select_installation(default_exe, default_ini);
    if (ImGui::Button("Reload files") &&
        confirm_departure(L"Save changes before reloading files?\nYes: Save    No: Discard"))
    {
        try
        {
            keyboard_listen.cancel();
            controller_page.stop();
            search_query.clear();
            search_modified_only = false;
            search_jump.reset();
            psuset::load_installation(game, plugin, psuset::installation(game_exe, game.path));
            controller_page.profiles.selected.clear();
            refresh_installation();
            status = "Reloaded.";
        }
        catch (const std::exception& e)
        {
            status = e.what();
        }
    }
    swui::help_tip("Read both configuration files again after external changes.");
    if (!launch_status.empty())
        swui::caption(launch_status.c_str());
}
static LRESULT CALLBACK wndproc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_TIMER && w == psuset::MonitorIdentify::timer)
    {
        monitor_identify.clear(h);
        return 0;
    }
    if (m == WM_DISPLAYCHANGE || m == WM_DEVICECHANGE)
    {
        monitor_identify.clear(h);
        monitor_catalog.invalidate();
        frame_pacer.request();
    }
    // Record activity before the ImGui backend can consume the message.
    if ((m >= WM_MOUSEFIRST && m <= WM_MOUSELAST) || (m >= WM_KEYFIRST && m <= WM_KEYLAST) || m == WM_MOUSELEAVE ||
        m == WM_CAPTURECHANGED || m == WM_IME_COMPOSITION || m == WM_SETFOCUS || m == WM_KILLFOCUS ||
        m == WM_ACTIVATEAPP)
        frame_pacer.input(ui_now());
    else if (m == WM_PAINT || m == WM_SIZE || m == WM_MOVE || m == WM_DPICHANGED || m == WM_DISPLAYCHANGE)
        frame_pacer.request();
    if (m == WM_KILLFOCUS || (m == WM_ACTIVATEAPP && !w))
        keyboard_listen.cancel();
    if (m == WM_ACTIVATEAPP && !w && controller_page.probe.ready())
        controller_page.stop();
    if (ImGui::GetCurrentContext() && ImGui_ImplWin32_WndProcHandler(h, m, w, l))
        return 1;
    switch (m)
    {
    case WM_SIZE:
        if (w != SIZE_MINIMIZED)
        {
            pending_width = LOWORD(l);
            pending_height = HIWORD(l);
            resize = true;
        }
        return 0;
    case WM_CLOSE:
        if (confirm_departure(L"Save changes before closing Settings?\nYes: Save    No: Discard"))
            DestroyWindow(h);
        return 0;
    case WM_DESTROY:
        monitor_identify.clear(h);
        PostQuitMessage(0);
        return 0;
    case WM_GETMINMAXINFO:
        reinterpret_cast<MINMAXINFO*>(l)->ptMinTrackSize =
            window_extent(MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST), 700, 480);
        return 0;
    case WM_DPICHANGED:
    {
        auto* r = reinterpret_cast<RECT*>(l);
        SetWindowPos(h, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top,
                     SWP_NOZORDER | SWP_NOACTIVATE);
        return 0;
    }
    }
    return DefWindowProcW(h, m, w, l);
}
// Consume a captured key before TranslateMessage creates character input.
// The physical key is stored only if it is admitted by the selected schema.
static bool capture_keyboard_message(const MSG& msg)
{
    if (msg.hwnd != hwnd || keyboard_listen.row < 0)
        return false;
    const bool down = msg.message == WM_KEYDOWN || msg.message == WM_SYSKEYDOWN;
    const bool print_up = (msg.message == WM_KEYUP || msg.message == WM_SYSKEYUP) && msg.wParam == VK_SNAPSHOT;
    if (!down && !print_up)
        return false;
    frame_pacer.input(ui_now());
    if (!keyboard_listen.active(ui_now()))
    {
        status = "Key assignment timed out.";
        return false;
    }
    if (down && (static_cast<unsigned long>(msg.lParam) & (1ul << 30)))
        return true;
    const auto data = static_cast<unsigned long>(msg.lParam);
    const auto token = psuset::keyboard_token((data >> 16) & 0x7f, (data & (1ul << 24)) != 0, unsigned(msg.wParam));
    const size_t row = size_t(keyboard_listen.row);
    if (row >= game.fields.size() || game.fields[row].page != "Keyboard")
    {
        keyboard_listen.cancel();
        return false;
    }
    if (!token || !psuset::allowed(game.fields[row], psuset::Value(token)))
    {
        status = "Unsupported key. Press another key or use the manual choices.";
        return true;
    }
    game.doc.draft[row] = token;
    edit_history.observe(edit_state());
    status = game.fields[row].label + " assigned to " + psuset::value_label(game.fields[row], game.doc.draft[row]) +
             ". Save changes to apply.";
    keyboard_listen.cancel();
    return true;
}
static int search_row(const Config& c)
{
    if (search_jump)
        for (size_t i = 0; i < c.fields.size(); ++i)
            if (search_jump->matches(c.plugin, c.fields[i]))
                return int(i);
    return -1;
}
static std::vector<psuset::FeatureRequest> graphics_requests()
{
    // Feature IDs are the actual startup parser's IDs; expansion is shared
    // with the runtime rather than reconstructed in presentation code.
    static const std::pair<const char*, unsigned> ids[] = {{"HighPrecisionScene", FEATURE_SCENE_PRECISION},
                                                           {"HighPrecisionPresentation", FEATURE_PRESENT_PRECISION},
                                                           {"SceneMSAA", FEATURE_SCENE_MSAA},
                                                           {"CutoutAA", FEATURE_CUTOUT_AA},
                                                           {"PerPixelLighting", FEATURE_PER_PIXEL},
                                                           {"AmbientOcclusion", FEATURE_LIVE_AO},
                                                           {"SoftParticles", FEATURE_SOFT_PARTICLES},
                                                           {"DisplayGrade", FEATURE_DISPLAY_GRADE}};
    std::vector<psuset::FeatureRequest> out;
    for (const auto& id : ids)
        for (size_t i = 0; i < plugin.fields.size(); ++i)
        {
            const auto& f = plugin.fields[i];
            if (f.section != "Features" || f.key != id.first)
                continue;
            if (!psuset::allowed(f, plugin.doc.draft[i]))
                return {};
            out.push_back({f.key, f.label, 1u << id.second, plugin.doc.draft[i].value_or(f.defaults) == "1"});
        }
    return out;
}
static std::vector<psuset::FeatureRequest> current_graphics_requests;
static std::string dependency_for(const psuset::Field& f, bool from_plugin)
{
    if (!from_plugin || (f.page != "Graphics" && f.page != "Display"))
        return {};
    const auto& requests = current_graphics_requests;
    if (requests.empty())
        return {};
    auto expand = [](std::uint32_t flags) { return native_parser::config_effective_features(flags, 0); };
    std::uint32_t requested = 0;
    for (const auto& request : requests)
        if (request.on)
            requested |= request.bit;
    const auto effective = expand(requested);
    if (f.section == "Graphics" && f.key == "MSAASamples" && !(effective & (1u << FEATURE_SCENE_MSAA)))
        return "Inactive until scene or cutout antialiasing is enabled.";
    if (f.section == "Graphics" && f.key == "AOPhases" && !(effective & (1u << FEATURE_LIVE_AO)))
        return "Inactive until ambient occlusion is enabled.";
    if (f.section == "Features")
        return psuset::dependency_note(requests, f.key, expand);
    return {};
}
static std::optional<unsigned> plugin_number(const char* section, const char* key)
{
    for (size_t i = 0; i < plugin.fields.size(); ++i)
    {
        const auto& f = plugin.fields[i];
        if (f.section == section && f.key == key)
        {
            const auto value = plugin.doc.draft[i].value_or(f.defaults);
            if (!psuset::allowed(f, psuset::Value(value)))
                return {};
            try
            {
                const int n = psuset::integer(value);
                if (n >= 0)
                    return unsigned(n);
            }
            catch (const std::exception&) {}
        }
    }
    return {};
}
static void draw_rate_suggestion(const psuset::Field& f, psuset::Value& value)
{
    const auto* monitor = monitor_catalog.selected(hwnd);
    if (!monitor || !monitor->desktop_hz)
        return;
    std::vector<unsigned> rates;
    for (const auto& choice : f.choices)
    {
        const int n = psuset::integer(choice.value);
        if (n > 0)
            rates.push_back(unsigned(n));
    }
    const auto suggestion = psuset::suggest_rate(monitor->desktop_hz,rates);
    if (!suggestion)
        return;
    const auto label = "Use " + std::to_string(suggestion->fps) + " FPS";
    const auto detail = std::to_string(monitor->desktop_hz) + " Hz desktop" +
        (suggestion->fps == monitor->desktop_hz ? " (match)" : suggestion->divisor ? " (whole divisor)" : " (closest below)");
    const bool beside = ImGui::GetContentRegionAvail().x >= swui::button_width(label.c_str()) + ImGui::CalcTextSize(detail.c_str()).x + ImGui::GetStyle().ItemSpacing.x;
    ImGui::BeginDisabled(value.value_or(f.defaults) == std::to_string(suggestion->fps));
    if (ImGui::Button(label.c_str()))
        value = std::to_string(suggestion->fps);
    ImGui::EndDisabled();
    if (beside)
        ImGui::SameLine();
    ImGui::TextDisabled("%s",detail.c_str());
    swui::help_tip("Uses the display selected on the Display page. Sets only the existing render-rate request; not a refresh-rate change or a performance guarantee. High frame rate rendering must be enabled separately.");
}
static void draw_field(Config& c, size_t i)
{
    psuset::draw_choice_field(c.fields[i], c.doc.draft[i], true, c.doc.base[i] != c.doc.draft[i]);
    const auto& f = c.fields[i];
    if (c.plugin && f.section == "Graphics" && f.key == "FOVPercent")
        if (auto percent = plugin_number("Graphics","FOVPercent"))
            psuset::draw_fov_preview(*percent);
    if (c.plugin && f.section == "HighFPS" && f.key == "RenderRate")
        draw_rate_suggestion(f,c.doc.draft[i]);
    const auto dependency = dependency_for(c.fields[i], c.plugin);
    if (!dependency.empty())
        swui::caption(dependency.c_str());
    if (search_jump && search_jump->matches(c.plugin, c.fields[i]))
        ImGui::SetScrollHereY(.4f);
}
static void draw_binding_page(const std::string& page)
{
    static int keyboard_selected = -1, pad_selected = -1;
    const bool controller = page == "Controller";
    if (controller && controller_page.draw(plugin, hwnd, status, search_row(plugin)))
        return;
    const std::string source = controller ? "Gamepad" : "Keyboard";
    auto& selection = controller ? pad_selected : keyboard_selected;
    const auto rows = psuset::binding_indices(game.fields, source, false);
    psuset::theme::section("Bindings");
    if (!controller)
        swui::caption("Double-click an action to assign a key.");
    auto preset = [&](unsigned i)
    {
        keyboard_listen.cancel();
        try
        {
            game.doc.draft = psuset::binding_preset(game.fields, game.doc.draft, source, i);
            status = "Preset staged.";
        }
        catch (const std::exception& e)
        {
            status = e.what();
        }
    };
    ImGui::SetNextItemWidth(std::min(swui::dp(220), ImGui::GetContentRegionAvail().x));
    if (ImGui::BeginCombo("##binding-preset", "Presets"))
    {
        if (ImGui::Selectable("Restore defaults"))
            preset(0);
        if (controller)
        {
            if (ImGui::Selectable("Pattern 1"))
                preset(1);
            if (ImGui::Selectable("Pattern 2"))
                preset(2);
        }
        ImGui::EndCombo();
    }
    if (!controller && keyboard_listen.row >= 0 && !keyboard_listen.active(ui_now()))
        status = "Key assignment timed out.";
    const auto before = game.doc.draft;
    const int previous = selection;
    const bool activated =
        psuset::draw_binding_editor(game.fields, game.doc.draft, rows, selection, controller ? -1 : keyboard_listen.row,
                                    search_row(game), &game.doc.base);
    if (!controller)
    {
        if (selection != previous || before != game.doc.draft)
            keyboard_listen.cancel();
        if (activated)
        {
            keyboard_listen.begin(selection, ui_now());
            status = "Press a key to assign it.";
        }
        if (keyboard_listen.row >= 0 && ImGui::Button("Cancel listening"))
        {
            keyboard_listen.cancel();
            status = "Key assignment cancelled.";
        }
    }
}
static std::string monitor_label(const psuset::MonitorInfo& m)
{
    auto name = utf8(m.device);
    if (m.name != m.device)
    {
        try
        {
            name = utf8(m.name) + " (" + name + ")";
        }
        catch (const std::exception&)
        { /* Optional friendly name. */
        }
    }
    if (m.primary)
        name += " — primary";
    if (m.mirrored)
        name += " — mirrored";
    return name;
}
static const psuset::MonitorInfo* draw_monitor_picker()
{
    const auto* monitor = monitor_catalog.selected(hwnd);
    if (!monitor)
    {
        swui::caption(
            "Windows display information is unavailable. Standard and custom game resolutions are still available.");
        return nullptr;
    }
    auto preview =
        monitor_catalog.selection().empty() ? "Automatic — " + monitor_label(*monitor) : monitor_label(*monitor);
    swui::form("display-monitor",
               {{"Display",
                 [&](float width)
                 {
                     ImGui::SetNextItemWidth(width);
                     if (ImGui::BeginCombo("##monitor", preview.c_str()))
                     {
                         if (ImGui::Selectable("Automatic (current monitor)", monitor_catalog.selection().empty()))
                             monitor_catalog.choose({});
                         for (const auto& m : monitor_catalog.displays())
                         {
                             ImGui::PushID(utf8(m.device).c_str());
                             if (ImGui::Selectable(monitor_label(m).c_str(), monitor_catalog.selection() == m.device))
                                 monitor_catalog.choose(m.device);
                             ImGui::PopID();
                         }
                         ImGui::EndCombo();
                     }
                 },
                 "Browse resolutions reported for this display. This does not change the game's output monitor."}},
               swui::metrics().labelMax);
    monitor = monitor_catalog.selected(hwnd);
    if (!monitor)
        return nullptr;
    auto size = [](psuset::MonitorSize s) { return std::to_string(s.width) + " × " + std::to_string(s.height); };
    std::string detail;
    if (monitor->desktop)
    {
        detail = "Desktop: " + size(monitor->desktop);
        if (monitor->desktop_hz)
            detail += " @ " + std::to_string(monitor->desktop_hz) + " Hz";
    }
    if (monitor->preferred)
    {
        if (!detail.empty())
            detail += "   |   ";
        detail += "Preferred: " + size(monitor->preferred);
    }
    if (!detail.empty())
        swui::caption(detail.c_str());
    if (ImGui::Button("Identify displays"))
        if (!monitor_identify.show(hwnd, monitor_catalog.displays()))
            status = "Unable to identify displays.";
    swui::help_tip("Shows each Windows display name on its screen for three seconds.");
    return monitor;
}
static void draw_layout_preview()
{
    psuset::ResolutionDraft draft;
    for (size_t i = 0; i < game.fields.size(); ++i)
        if (game.fields[i].section == "screen" && game.fields[i].key == "RESOLUTION")
            draft.slot = game.doc.draft[i];
    for (size_t i = 0; i < plugin.fields.size(); ++i)
        if (psuset::display_dimension(plugin.fields[i]))
        {
            if (plugin.fields[i].key == "Width")
                draft.width = plugin.doc.draft[i];
            else
                draft.height = plugin.doc.draft[i];
        }
    // Missing resolution is the recovered native slot 0; do not write it.
    if (!draft.slot && psuset::override_disabled(draft))
        if (auto def = psuset::native_missing_default("screen","RESOLUTION"))
            draft.slot = std::string(*def);
    const auto size = psuset::requested_size(resolution_modes,draft);
    const auto scale = plugin_number("UI","ScalePercent");
    const auto enabled = plugin_number("Features","UI");
    psuset::theme::section("Layout preview");
    if (!size || !scale || !enabled)
    {
        ImGui::TextDisabled("Preview unavailable for the current settings.");
        return;
    }
    psuset::draw_display_preview(size->width,size->height,*scale,*enabled != 0);
    if (!resolution_verified)
        swui::help_tip("Native resolution slots use standard fallback metadata; custom executable modes may differ.");
}
static void draw_resolution()
{
    size_t si = game.fields.size(), wi = plugin.fields.size(), hi = wi;
    for (size_t i = 0; i < game.fields.size(); ++i)
        if (game.fields[i].section == "screen" && game.fields[i].key == "RESOLUTION")
            si = i;
    for (size_t i = 0; i < plugin.fields.size(); ++i)
        if (psuset::display_dimension(plugin.fields[i]))
        {
            if (plugin.fields[i].key == "Width")
                wi = i;
            else
                hi = i;
        }
    if (si == game.fields.size() || wi == plugin.fields.size() || hi == plugin.fields.size())
        return;
    auto& slot = game.doc.draft[si];
    auto& w = plugin.doc.draft[wi];
    auto& h = plugin.doc.draft[hi];
    const psuset::ResolutionDraft draft{slot, w, h};
    const auto current = psuset::requested_size(resolution_modes, draft);
    auto label = [](psuset::ResolutionSize size)
    { return std::to_string(size.width) + " × " + std::to_string(size.height); };
    const std::string preview = current                                     ? label(*current)
                                : !slot && psuset::override_disabled(draft) ? "Game default"
                                                                            : "Existing configuration";
    auto apply = [&](const psuset::ResolutionDraft& next)
    {
        slot = next.slot;
        w = next.width;
        h = next.height;
    };
    static int custom_width = 1920, custom_height = 1080;
    bool open_custom = false;
    psuset::theme::section("Screen resolution");
    const auto* monitor = draw_monitor_picker();
    if (!resolution_verified)
        swui::caption(
            "Using standard resolution choices. Custom changes to the game's resolution table could not be read.");
    const bool resolution_changed = game.doc.base[si] != slot || plugin.doc.base[wi] != w || plugin.doc.base[hi] != h;
    swui::form("screen-resolution",
               {{resolution_changed ? "Resolution *" : "Resolution",
                 [&](float width)
                 {
                     const float gap = ImGui::GetStyle().ItemSpacing.x, button = psuset::default_button_width();
                     const bool beside = width >= button + gap + swui::dp(96);
                     ImGui::SetNextItemWidth(beside ? width - button - gap : width);
                     if (ImGui::BeginCombo("##resolution", preview.c_str()))
                     {
                         if (monitor && !monitor->modes.empty())
                         {
                             ImGui::TextDisabled("Available on this display");
                             bool admitted = false;
                             for (const auto& mode : monitor->modes)
                             {
                                 const psuset::ResolutionSize size{mode.size.width, mode.size.height};
                                 const auto next = psuset::select_resolution(resolution_modes, draft, size);
                                 if (!next)
                                     continue;
                                 admitted = true;
                                 auto text = label(size);
                                 if (mode.size == monitor->preferred)
                                     text += " (preferred)";
                                 if (!mode.rates.empty())
                                     text += " — up to " + std::to_string(mode.rates.back()) + " Hz";
                                 ImGui::PushID("monitor-mode");
                                 if (ImGui::Selectable(text.c_str(), current && *current == size))
                                     apply(*next);
                                 if (ImGui::IsItemHovered() && !mode.rates.empty())
                                 {
                                     std::string rates = "Display refresh rates: ";
                                     for (unsigned hz : mode.rates)
                                     {
                                         if (rates.back() != ' ')
                                             rates += ", ";
                                         rates += std::to_string(hz);
                                     }
                                     rates += " Hz. The game chooses its refresh rate.";
                                     ImGui::SetTooltip("%s", rates.c_str());
                                 }
                                 ImGui::PopID();
                             }
                             if (!admitted)
                                 ImGui::TextDisabled("No compatible advertised modes");
                             ImGui::Separator();
                             ImGui::TextDisabled("Other game resolutions");
                         }
                         for (const auto size : psuset::resolution_sizes(resolution_modes))
                         {
                             if (monitor && psuset::find_monitor_mode(monitor->modes, {size.width, size.height}))
                                 continue;
                             if (ImGui::Selectable(label(size).c_str(), current && *current == size))
                             {
                                 if (auto next = psuset::select_resolution(resolution_modes, draft, size))
                                     apply(*next);
                             }
                         }
                         if (ImGui::Selectable("Custom resolution..."))
                         {
                             custom_width = current ? int(current->width) : 1920;
                             custom_height = current ? int(current->height) : 1080;
                             open_custom = true;
                         }
                         ImGui::EndCombo();
                     }
                     if (beside)
                         ImGui::SameLine(0, gap);
                     if (psuset::default_button(!slot && !w && !h,
                                                "Restore default resolution and clear the resolution override."))
                         apply({});
                 },
                 "Select a resolution directly. Settings automatically choose the required original mode or resolution "
                 "override."}},
               swui::metrics().labelMax);
    if (monitor && monitor->preferred)
    {
        const psuset::ResolutionSize preferred{monitor->preferred.width,monitor->preferred.height};
        const psuset::ResolutionDraft latest{slot,w,h};
        const auto next = psuset::select_resolution(resolution_modes,latest,preferred);
        if (next)
        {
            const auto actual = psuset::requested_size(resolution_modes,latest);
            ImGui::BeginDisabled(actual && *actual == preferred);
            if (ImGui::Button("Use preferred resolution"))
                apply(*next);
            ImGui::EndDisabled();
            swui::help_tip("Stages the preferred display size using the existing resolution selector.");
        }
        else
            swui::caption("The preferred display size is not supported by the current game resolution override. Use an "
                          "original mode or a compatible landscape size.");
    }
    if (search_jump && search_jump->matches(false, game.fields[si]))
        ImGui::SetScrollHereY(.4f);
    if (!psuset::override_disabled(draft))
    {
        if (!psuset::override_valid(draft))
            swui::caption("The saved resolution override is invalid. Select a resolution to replace it.");
        else if (psuset::native_slot(slot) < 0)
            swui::caption("The existing resolution override requires an explicit resolution selection.");
        else if (psuset::native_slot(slot) != 5)
            swui::caption("An existing resolution override is inactive. Select a resolution to replace it.");
    }
    if (slot && psuset::native_slot(slot) < 0)
        swui::caption("The saved game resolution is unknown. Select a resolution to replace it.");
    if (open_custom)
        ImGui::OpenPopup("Custom resolution");
    if (ImGui::BeginPopupModal("Custom resolution", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::SetNextItemWidth(swui::dp(160));
        ImGui::InputInt("Width", &custom_width, 0);
        ImGui::SetNextItemWidth(swui::dp(160));
        ImGui::InputInt("Height", &custom_height, 0);
        const auto next =
            custom_width > 0 && custom_height > 0
                ? psuset::select_resolution(resolution_modes, draft, {unsigned(custom_width), unsigned(custom_height)})
                : std::nullopt;
        if (!next)
            swui::caption("Use an original mode or a landscape size from 1280 × 720 to 7680 × 4320.");
        ImGui::BeginDisabled(!next);
        if (ImGui::Button("Apply") && next)
        {
            apply(*next);
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndDisabled();
        ImGui::SameLine();
        if (ImGui::Button("Cancel"))
            ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}
static void draw_group(Config& c, const std::string& page)
{
    bool heading = false;
    for (size_t i = 0; i < c.fields.size(); ++i)
    {
        const auto& f = c.fields[i];
        if ((c.plugin ? std::string_view(f.page) : psuset::native_page(f.page)) != page)
            continue;
        if ((c.plugin && psuset::display_dimension(f)) || (!c.plugin && f.section == "screen" && f.key == "RESOLUTION"))
            continue;
        if (!heading)
        {
            psuset::theme::section(c.plugin ? "Enhancements" : "Game settings");
            heading = true;
        }
        ImGui::PushID(c.plugin ? "plugin" : "game");
        ImGui::PushID(int(i));
        draw_field(c, i);
        ImGui::PopID();
        ImGui::PopID();
    }
}
static void draw_graphics()
{
    unsigned group = psuset::graphics_other_group + 1;
    for (const auto& row : psuset::graphics_rows(game.fields, plugin.fields))
    {
        if (row.group != group)
        {
            group = row.group;
            psuset::theme::section(psuset::graphics_group_titles[group]);
        }
        auto& c = row.plugin ? plugin : game;
        ImGui::PushID(c.plugin ? "plugin" : "game");
        ImGui::PushID(int(row.index));
        draw_field(c, row.index);
        ImGui::PopID();
        ImGui::PopID();
    }
}
static bool draw_search()
{
    // Search stays at the head of every page. Results are navigation, not a
    // second editor, so all field/INI/profile semantics stay on the real page.
    const bool focus = ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_F, false);
    if (focus)
        ImGui::SetScrollY(0);
    const bool changed = psuset::draw_search_controls(search_query, search_modified_only, focus);
    if (changed)
    {
        keyboard_listen.cancel();
        controller_page.cancel();
        search_jump.reset();
    }
    if (search_query.empty() && !search_modified_only)
        return false;
    static std::string indexed_query;
    static std::vector<psuset::SearchEntry> entries;
    static std::vector<size_t> hits;
    static bool indexed_modern = false, indexed_empty = false;
    // Revert may change the backend while search is open. Rebuild then, too.
    const bool modern =
        ControllerPage::value(plugin, plugin.doc.draft, ControllerPage::index(plugin, "ModernControllers")) == 1;
    if (indexed_query != search_query || changed || modern != indexed_modern || indexed_empty != search_query.empty() ||
        entries.empty())
    {
        indexed_empty = search_query.empty();
        indexed_modern = modern;
        entries = psuset::build_search_index(game.fields, plugin.fields, modern, psuset::native_page);
        hits = psuset::search_settings(entries, search_query);
        if (search_query.empty())
            for (size_t i = 0; i < entries.size(); ++i)
                hits.push_back(i);
        indexed_query = search_query;
    }
    const auto units = current_review_units(game, plugin, false);
    std::vector<std::string> changed_units;
    for (const auto& change : units)
    {
        const auto& source = change.plugin ? plugin : game;
        changed_units.push_back(psuset::review_unit(source.fields.at(change.index), change.plugin));
    }
    std::vector<bool> modified_hits(entries.size());
    size_t visible = 0;
    for (size_t i : hits)
    {
        const auto& e = entries[i];
        const auto& c = e.location.plugin ? plugin : game;
        if (!changed_units.empty())
            for (const auto& f : c.fields)
                if (e.location.matches(c.plugin, f))
                {
                    const auto unit = psuset::review_unit(f, c.plugin);
                    modified_hits[i] =
                        std::find(changed_units.begin(), changed_units.end(), unit) != changed_units.end();
                    break;
                }
        if (!search_modified_only || modified_hits[i])
            ++visible;
    }
    ImGui::TextDisabled("%zu matching settings", visible);
    for (size_t i : hits)
    {
        const auto& e = entries[i];
        const bool modified = modified_hits[i];
        if (search_modified_only && !modified)
            continue;
        ImGui::PushID(int(i));
        const std::string title = e.location.page + " / " + e.label + (modified ? " *" : "") +
                                  (e.location.plugin ? " (Enhancement)" : " (Game)") + "###result";
        if (ImGui::Selectable(title.c_str()))
        {
            if (navigate_to(e.location))
            {
                indexed_query.clear();
                entries.clear();
                ImGui::PopID();
                return true;
            }
        }
        if (!e.description.empty())
            swui::help_tip(e.description.c_str());
        ImGui::PopID();
    }
    if (!visible)
        swui::caption("No matching settings. Try a shorter search or review all changes.");
    return true;
}
static void render_ui()
{
    const auto& io = ImGui::GetIO();
    ImGui::SetNextWindowPos({0, 0});
    ImGui::SetNextWindowSize(io.DisplaySize);
    ImGui::Begin("PSU Settings", nullptr,
                 ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoSavedSettings);
    const bool text_edit = io.WantTextInput || ImGui::IsAnyItemActive() ||
                           ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
    if (!text_edit && keyboard_listen.row < 0 && !controller_page.probe.capture.device && io.KeyCtrl)
    {
        if (ImGui::IsKeyPressed(ImGuiKey_Z, false))
            edit_step(io.KeyShift);
        else if (ImGui::IsKeyPressed(ImGuiKey_Y, false))
            edit_step(true);
        else if (ImGui::IsKeyPressed(ImGuiKey_S, false) && (game.dirty() || plugin.dirty()))
            save_all();
    }
    const bool dirty = game.dirty() || plugin.dirty();
    if (dirty && status == "Saved. Restart PSU to apply.")
        status.clear();
    const auto changes = current_review_units(game, plugin, false);
    auto display_pages = pages;
    for (auto& page : display_pages)
    {
        size_t count = 0;
        for (const auto& change : changes)
        {
            const auto& c = change.plugin ? plugin : game;
            if (psuset::review_page(c.fields.at(change.index), change.plugin) == page.id)
                ++count;
        }
        if (count)
            page.title += " (" + std::to_string(count) + ")";
    }
    const auto review_label = "Review (" + std::to_string(changes.size()) + ")";
    std::vector<swui::Slot> footer{
        swui::status_slot(status.empty() ? (dirty ? "Unsaved changes" : "") : status,
                          dirty ? psuset::theme::palette.warning : psuset::theme::palette.muted),
        psuset::theme::history_button(
            false,
            []
            {
                edit_step(false);
                status = "Undone.";
            },
            edit_history.can_undo()),
        psuset::theme::history_button(
            true,
            []
            {
                edit_step(true);
                status = "Redone.";
            },
            edit_history.can_redo()),
        psuset::theme::command(
            review_label.c_str(),
            []
            {
                keyboard_listen.cancel();
                controller_page.cancel();
                open_change_review = true;
            },
            !changes.empty()),
        psuset::theme::command(
            "Revert",
            [&]
            {
                keyboard_listen.cancel();
                controller_page.cancel();
                game.doc.revert(equal);
                plugin.doc.revert(equal);
                status = "Reverted changes.";
            },
            dirty),
        psuset::theme::command(
            "Save changes", [] { save_all(); }, dirty, true, "Save changes (Ctrl+S)"),
        psuset::theme::command(
            dirty ? "Save and open launcher" : "Open launcher", [] { launch_game(); }, launch_allowed)};
    const auto chrome = psuset::theme::chrome();
    psuset::theme::workspace(
        display_pages, selected, last, chrome,
        [&](int index)
        {
            const auto& p = pages[size_t(index)];
            const auto& name = p.id;
            if (name != "Keyboard")
                keyboard_listen.cancel();
            if (name != "Controller" && controller_page.probe.ready())
                controller_page.stop();
            if (draw_search())
                return;
            if (name == "Graphics" || name == "Display")
                current_graphics_requests = graphics_requests();
            if (dirty)
                swui::caption("* Changed since last save");
            if (name == "Display")
            {
                if (!launch_status.empty())
                    swui::caption(launch_status.c_str());
                draw_resolution();
            }
            if (name == "Advanced")
            {
                draw_installation();
                draw_transfer();
            }
            if (name == "Controller" || name == "Keyboard")
                draw_binding_page(name);
            else if (name == "Graphics")
                draw_graphics();
            else
            {
                draw_group(game, name);
                draw_group(plugin, name);
            }
            if (name == "Display" || name == "Game UI")
                draw_layout_preview();
            search_jump.reset();
        },
        footer);
    draw_review_dialogs();
    edit_history.observe(edit_state(), ImGui::GetActiveID());
    ImGui::End();
}
static void init_model()
{
    wchar_t exe[32768]{};
    const DWORD n = GetModuleFileNameW(nullptr, exe, 32768);
    if (!n || n >= 32768)
        throw std::runtime_error("Cannot resolve settings executable path");
    auto dir = fs::path(exe).parent_path();
    default_exe = dir / L"PsuIlluminusOff.exe";
    PWSTR local = nullptr;
    if (FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &local)))
        throw std::runtime_error("Cannot resolve LocalAppData");
    default_ini = fs::path(local) / L"SEGA" / L"PHANTASY STAR UNIVERSE Illuminus" / L"PsuIlluminus.ini";
    CoTaskMemFree(local);
    plugin.plugin = true;
    game.fields = psuset::embedded_game_fields();
    psuset::describe_native_graphics(game.fields);
    psuset::describe_native_general(game.fields);
    pages = psuset::theme::pages();
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!argv)
        throw std::runtime_error("Cannot read command line.");
    std::vector<std::wstring> args;
    for (int i = 1; i < argc; ++i)
        args.emplace_back(argv[i]);
    LocalFree(argv);
    const auto options = psuset::parse_path_args(args, {default_exe, default_ini});
    const auto paths = psuset::installation(options.executable, options.native_ini);
    psuset::load_installation(game, plugin, paths);
    game_exe = paths.executable;
    refresh_installation();
}
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, LPWSTR, int)
{
    try
    {
        init_model();
        ImGui_ImplWin32_EnableDpiAwareness();
        WNDCLASSEXW wc{sizeof(wc), CS_CLASSDC, wndproc,        0,
                       0,          instance,   nullptr,        LoadCursorW(nullptr, IDC_ARROW),
                       nullptr,    nullptr,    L"PSUSettings", nullptr};
        if (!RegisterClassExW(&wc))
            throw std::runtime_error("Cannot register window");
        const POINT initial = window_extent(MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY), 1120, 720);
        hwnd = CreateWindowW(wc.lpszClassName, L"Phantasy Star Universe | Settings", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT,
                             CW_USEDEFAULT, initial.x, initial.y, nullptr, nullptr, instance, nullptr);
        if (!hwnd)
            throw std::runtime_error("Cannot create window");
        d3d = Direct3DCreate9(D3D_SDK_VERSION);
        if (!d3d)
            throw std::runtime_error("Cannot initialize Direct3D9");
        pp.Windowed = TRUE;
        pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
        pp.BackBufferFormat = D3DFMT_UNKNOWN;
        pp.PresentationInterval = D3DPRESENT_INTERVAL_ONE;
        pp.hDeviceWindow = hwnd;
        if (FAILED(d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hwnd, D3DCREATE_SOFTWARE_VERTEXPROCESSING, &pp,
                                     &device)))
            throw std::runtime_error("Cannot create settings graphics device");
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGui::GetIO().IniFilename = nullptr;
        ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        init_fonts();
        if (!ImGui_ImplWin32_Init(hwnd) || !ImGui_ImplDX9_Init(device))
            throw std::runtime_error("Cannot initialize ImGui");
        ShowWindow(hwnd, SW_SHOW);
        UpdateWindow(hwnd);
        bool done = false;
        float prev_dpi = 0;
        while (!done)
        {
            MSG msg;
            while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
            {
                if (msg.message == WM_QUIT)
                {
                    done = true;
                    break;
                }
                if (capture_keyboard_message(msg))
                    continue;
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
            if (done)
                break;
            if (IsIconic(hwnd))
            {
                frame_pacer.request();
                wait_messages(INFINITE);
                continue;
            }
            const bool focused = GetForegroundWindow() == hwnd;
            const auto now = ui_now();
            const auto delay = frame_pacer.wait_ms(now, focused, controller_page.probe.ready(),
                                                   ImGui::IsAnyItemActive() || ImGui::GetIO().WantTextInput);
            if (delay)
            {
                wait_messages(delay);
                continue;
            }
            frame_pacer.rendered(now);
            HRESULT state = device->TestCooperativeLevel();
            if (state == D3DERR_DEVICELOST)
            {
                frame_pacer.request();
                Sleep(40);
                continue;
            }
            if (resize || state == D3DERR_DEVICENOTRESET)
            {
                ImGui_ImplDX9_InvalidateDeviceObjects();
                if (resize)
                {
                    pp.BackBufferWidth = pending_width;
                    pp.BackBufferHeight = pending_height;
                }
                if (FAILED(device->Reset(&pp)))
                {
                    frame_pacer.request();
                    Sleep(40);
                    continue;
                }
                resize = false;
                ImGui_ImplDX9_CreateDeviceObjects();
            }
            float dpi = ImGui_ImplWin32_GetDpiScaleForHwnd(hwnd);
            if (dpi != prev_dpi)
            {
                psuset::theme::apply(dpi);
                prev_dpi = dpi;
            }
            ImGui_ImplDX9_NewFrame();
            ImGui_ImplWin32_NewFrame();
            ImGui::NewFrame();
            render_ui();
            ImGui::Render();
            device->Clear(0, nullptr, D3DCLEAR_TARGET, D3DCOLOR_XRGB(16, 29, 37), 1.f, 0);
            if (SUCCEEDED(device->BeginScene()))
            {
                ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
                device->EndScene();
            }
            device->Present(nullptr, nullptr, nullptr, nullptr);
        }
        controller_page.stop();
        ImGui_ImplDX9_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
        device->Release();
        d3d->Release();
        UnregisterClassW(wc.lpszClassName, instance);
        return 0;
    }
    catch (const std::exception& e)
    {
        MessageBoxA(nullptr, e.what(), "PSU Settings", MB_OK | MB_ICONERROR);
        return 1;
    }
}
