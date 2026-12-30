#include "../settings/workspace_theme.h"
#include "../settings/field_ui.h"
#include "../settings/graphics_layout.h"
#include "../settings/binding_ui.h"
#include "../settings/stick_plot.h"
#include "../settings/display_preview_ui.h"
#include <cassert>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <cstdio>
#include <fstream>
#include <iterator>
#include <set>

static void textures()
{
    for (ImTextureData* t : ImGui::GetPlatformIO().Textures)
    {
        if (t->Status == ImTextureStatus_WantCreate)
        {
            t->SetTexID((ImTextureID)(size_t)t->UniqueID);
            t->SetStatus(ImTextureStatus_OK);
        }
        else if (t->Status == ImTextureStatus_WantUpdates)
            t->SetStatus(ImTextureStatus_OK);
        else if (t->Status == ImTextureStatus_WantDestroy)
        {
            t->SetTexID(ImTextureID_Invalid);
            t->SetStatus(ImTextureStatus_Destroyed);
        }
    }
}
// Optional host-side draw-data capture; no Windows renderer or game required.
// Rasterize actual ImGui indexed triangles, with the actual baked font atlas.
static void capture(const char* path)
{
    auto* d = ImGui::GetDrawData();
    const int width = int(d->DisplaySize.x), height = int(d->DisplaySize.y);
    std::vector<unsigned char> pixels(size_t(width) * height * 3);
    auto edge = [](const ImVec2& a, const ImVec2& b, float x, float y)
    { return (b.x - a.x) * (y - a.y) - (b.y - a.y) * (x - a.x); };
    for (const auto* list : d->CmdLists)
        for (const auto& cmd : list->CmdBuffer)
        {
            HOST_CHECK(!cmd.UserCallback);
            ImTextureData* tex = nullptr;
            for (auto* t : ImGui::GetPlatformIO().Textures)
                if (t->GetTexID() == cmd.GetTexID())
                {
                    tex = t;
                    break;
                }
            HOST_CHECK(tex && tex->Pixels && tex->BytesPerPixel == 4);
            for (unsigned i = 0; i < cmd.ElemCount; i += 3)
            {
                const auto& a = list->VtxBuffer[cmd.VtxOffset + list->IdxBuffer[cmd.IdxOffset + i]];
                const auto& b = list->VtxBuffer[cmd.VtxOffset + list->IdxBuffer[cmd.IdxOffset + i + 1]];
                const auto& c = list->VtxBuffer[cmd.VtxOffset + list->IdxBuffer[cmd.IdxOffset + i + 2]];
                const float area = edge(a.pos, b.pos, c.pos.x, c.pos.y);
                if (std::abs(area) < 1e-5f)
                    continue;
                const int x0 =
                    std::max(0, int(std::floor(std::max(cmd.ClipRect.x, std::min({a.pos.x, b.pos.x, c.pos.x})))));
                const int y0 =
                    std::max(0, int(std::floor(std::max(cmd.ClipRect.y, std::min({a.pos.y, b.pos.y, c.pos.y})))));
                const int x1 =
                    std::min(width, int(std::ceil(std::min(cmd.ClipRect.z, std::max({a.pos.x, b.pos.x, c.pos.x})))));
                const int y1 =
                    std::min(height, int(std::ceil(std::min(cmd.ClipRect.w, std::max({a.pos.y, b.pos.y, c.pos.y})))));
                for (int y = y0; y < y1; ++y)
                    for (int x = x0; x < x1; ++x)
                    {
                        const float px = x + .5f, py = y + .5f;
                        if (px < cmd.ClipRect.x || py < cmd.ClipRect.y || px >= cmd.ClipRect.z || py >= cmd.ClipRect.w)
                            continue;
                        const float w0 = edge(b.pos, c.pos, px, py) / area, w1 = edge(c.pos, a.pos, px, py) / area,
                                    w2 = 1.f - w0 - w1;
                        if (w0 < 0 || w1 < 0 || w2 < 0)
                            continue;
                        const float u = w0 * a.uv.x + w1 * b.uv.x + w2 * c.uv.x,
                                    v = w0 * a.uv.y + w1 * b.uv.y + w2 * c.uv.y;
                        const int tx = std::clamp(int(u * tex->Width), 0, tex->Width - 1),
                                  ty = std::clamp(int(v * tex->Height), 0, tex->Height - 1);
                        auto* rgba = tex->Pixels + (size_t(ty) * tex->Width + tx) * 4;
                        auto channel = [&](int shift)
                        {
                            return w0 * ((a.col >> shift) & 255) + w1 * ((b.col >> shift) & 255) +
                                   w2 * ((c.col >> shift) & 255);
                        };
                        const float alpha = channel(IM_COL32_A_SHIFT) * rgba[3] / (255.f * 255.f);
                        auto* dst = &pixels[(size_t(y) * width + x) * 3];
                        for (int k = 0; k < 3; ++k)
                        {
                            const int shifts[] = {IM_COL32_R_SHIFT, IM_COL32_G_SHIFT, IM_COL32_B_SHIFT};
                            const float src = channel(shifts[k]) * rgba[k] / 255.f;
                            dst[k] =
                                static_cast<unsigned char>(std::clamp(src * alpha + dst[k] * (1 - alpha), 0.f, 255.f));
                        }
                    }
            }
        }
    std::ofstream f(path, std::ios::binary);
    f << "P6\n" << width << " " << height << "\n255\n";
    f.write(reinterpret_cast<const char*>(pixels.data()), pixels.size());
    HOST_CHECK(f);
}
int main(int argc, char** argv)
{
    using namespace psuset;
    auto pages = theme::pages();
    auto chrome = theme::chrome();
    HOST_CHECK(pages.size() == 8 && chrome.icon);
    std::set<std::string> ids;
    for (const auto& p : pages)
        HOST_CHECK(ids.insert(p.id).second);
    const auto& p = theme::palette;
    for (auto surface : {p.background, p.surface, p.control, theme::chrome_top, theme::chrome_bottom, theme::button_top,
                         theme::button_bottom, theme::selected_top, theme::selected_bottom})
        HOST_CHECK(swtheme::contrast(p.text, surface) > 4.5);
    HOST_CHECK(swtheme::contrast(p.muted, p.background) > 4.5 && swtheme::contrast(swtheme::ink(p.accent), p.accent) > 4.5);
    HOST_CHECK(swtheme::contrast(theme::yellow, theme::chrome_top) > 4.5 &&
           swtheme::contrast(theme::cyan, p.background) > 4.5);
    std::ifstream in("settings/settings.tsv", std::ios::binary);
    HOST_CHECK(in);
    auto game = parse_schema(std::string((std::istreambuf_iterator<char>(in)), {}));
    auto plugin = plugin_fields();
    for (const auto& f : game)
        HOST_CHECK(ids.count(std::string(native_page(f.page))));
    for (const auto& f : plugin)
        HOST_CHECK(ids.count(f.page));
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    io.DeltaTime = 1.f / 60.f;
    ImFont* regular = nullptr;
    ImFont* semibold = nullptr;
    if (argc > 3)
    {
        regular = io.Fonts->AddFontFromFileTTF(argv[2]);
        semibold = io.Fonts->AddFontFromFileTTF(argv[3]);
        HOST_CHECK(regular && semibold);
    }
    theme::set_fonts(regular, semibold);
    HOST_CHECK(io.FontDefault && swtheme::semiboldFont);
    std::vector<Value> original(game.size()), enhancements(plugin.size());
    // Fixture is explicit (not a capture of the user's config). Exercise all
    // numeric range widgets, and leave the rest unset to check nonmutation.
    for (size_t i = 0; i < game.size(); ++i)
        if (auto r = numeric_range(game[i]))
            original[i] = std::to_string((r->low + r->high) / 2);
    const auto base = original;
    const auto base_plugin = enhancements;
    unsigned frames = 0;
    bool capture_mode = false;
    auto frame = [&](int selected, float w, float h)
    {
        int last = -1;
        io.DisplaySize = {w, h};
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({0, 0});
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("PSU theme test", nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                         ImGuiWindowFlags_NoSavedSettings);
        auto draw = [&](int page)
        {
            static std::string query;
            static bool modified_only = false;
            HOST_CHECK(!draw_search_controls(query, modified_only));
            if (pages[page].id == "Display" || pages[page].id == "Game UI")
                draw_display_preview(3440,1440,75,true);
            if (pages[page].id == "Graphics")
                draw_fov_preview(125);
            if (capture_mode && pages[page].id == "Graphics")
            {
                auto gv = original, pv = enhancements;
                unsigned group = graphics_other_group + 1;
                for (const auto& row : graphics_rows(game, plugin))
                {
                    if (group != row.group)
                    {
                        group = row.group;
                        theme::section(graphics_group_titles[group]);
                    }
                    const auto& f = (row.plugin ? plugin : game)[row.index];
                    auto& v = (row.plugin ? pv : gv)[row.index];
                    if (!v && !f.choices.empty() && !numeric_range(f))
                        v = f.choices.back().value;
                    ImGui::PushID(row.plugin ? "plugin" : "game");
                    ImGui::PushID(int(row.index));
                    const auto before = v;
                    draw_choice_field(f, v);
                    HOST_CHECK(before == v);
                    ImGui::PopID();
                    ImGui::PopID();
                }
                return;
            }
            if (capture_mode && (pages[page].id == "Keyboard" || pages[page].id == "Controller"))
            {
                const bool modern = pages[page].id == "Controller";
                const auto& fields = modern ? plugin : game;
                auto values = modern ? enhancements : original;
                auto rows = modern ? modern_action_indices(fields) : binding_indices(fields, "Keyboard", false);
                HOST_CHECK(rows.size() > 3);
                for (size_t i : rows)
                    if (allowed(fields[i], Value(fields[i].defaults)))
                        values[i] = fields[i].defaults;
                const auto saved = values;
                values[rows[2]] = values[rows[3]];
                const auto expected = values;
                theme::section("Bindings");
                swui::caption(modern ? "Double-click an action to assign a button or trigger."
                                     : "Double-click an action to assign a key.");
                int selected_binding = int(rows[2]);
                HOST_CHECK(!draw_binding_editor(fields, values, rows, selected_binding, -1, -1, &saved));
                HOST_CHECK(values == expected);
                if (modern)
                {
                    theme::section("Controller testing");
                    psupad::draw_stick_plots({.6f, -.4f, .45f, -.3f, 25, true}, {-.3f, .6f, -.2f, .5f, 25, true},
                                             swui::scale());
                }
                return;
            }
            bool heading = false;
            for (size_t i = 0; i < game.size(); ++i)
                if (native_page(game[i].page) == pages[page].id)
                {
                    if (!heading)
                    {
                        theme::section("Game settings");
                        heading = true;
                    }
                    ImGui::PushID(int(i));
                    draw_choice_field(game[i], original[i]);
                    ImGui::PopID();
                }
            heading = false;
            for (size_t i = 0; i < plugin.size(); ++i)
                if (plugin[i].page == pages[page].id)
                {
                    if (!heading)
                    {
                        theme::section("Enhancements");
                        heading = true;
                    }
                    ImGui::PushID("plugin");
                    ImGui::PushID(int(i));
                    draw_choice_field(plugin[i], enhancements[i]);
                    ImGui::PopID();
                    ImGui::PopID();
                }
        };
        const std::vector<swui::Slot> footer{swui::status_slot("Unsaved changes", p.warning),
                                             theme::history_button(
                                                 false, [] {}, true),
                                             theme::history_button(
                                                 true, [] {}, false),
                                             theme::command("Review (3)", [] {}),
                                             theme::command("Revert", [] {}),
                                             theme::command(
                                                 "Save changes", [] {}, true, true),
                                             theme::command("Open launcher", [] {})};
        theme::workspace(pages, selected, last, chrome, draw, footer);
        ImGui::End();
        ImGui::Render();
        textures();
        HOST_CHECK(last == selected && ImGui::GetDrawData()->TotalVtxCount > 0 && original == base &&
               enhancements == base_plugin);
        ++frames;
    };
    for (float dpi : {1.f, 1.5f, 2.f})
    {
        theme::apply(dpi);
        for (float w : {700.f, 990.f, 1280.f})
            for (int i = 0; i < 8; ++i)
            {
                frame(i, w * dpi, (w == 700.f ? 480.f : w == 990.f ? 740.f : 900.f) * dpi);
                frame(i, w * dpi, (w == 700.f ? 480.f : w == 990.f ? 740.f : 900.f) * dpi);
            }
    }
    if (argc > 1)
    {
        capture_mode = true;
        theme::apply(1.f);
        const std::string page = argc > 4 ? argv[4] : "Graphics";
        const auto i = std::find_if(pages.begin(), pages.end(), [&](const swui::Page& p) { return p.id == page; });
        HOST_CHECK(i != pages.end());
        const int selected = int(i - pages.begin());
        frame(selected, 1120, 720);
        frame(selected, 1120, 720);
        capture(argv[1]);
    }
    swtheme::semiboldFont = nullptr;
    ImGui::DestroyContext();
    std::printf("PSU theme: eight pages, %u real ImGui frames, three DPI scales, three logical sizes, contrast and "
                "nonmutation PASS\n",
                frames);
}
