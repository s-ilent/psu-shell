#include "../settings/field_ui.h"
#include "../settings/graphics_options.h"
#include "../settings/graphics_layout.h"
#include "../settings/binding_ui.h"
#include "imgui_internal.h"
#include "../settings/workspace_theme.h"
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
int main()
{
    using namespace psuset;
    std::ifstream in("settings/settings.tsv", std::ios::binary);
    HOST_CHECK(in);
    auto game = parse_schema(std::string((std::istreambuf_iterator<char>(in)), {}));
    auto plugin = plugin_fields();
    describe_native_graphics(game);
    describe_native_general(game);
    describe_plugin_graphics(plugin);
    // The visual grouping must preserve the original source/index identity.
    const auto rows = graphics_rows(game, plugin);
    HOST_CHECK(rows.size() == 34);
    std::vector<unsigned> game_seen(game.size()), plugin_seen(plugin.size());
    unsigned prev_group = 0;
    for (const auto& row : rows)
    {
        HOST_CHECK(row.group >= prev_group && row.group < graphics_other_group);
        prev_group = row.group;
        const auto& fields = row.plugin ? plugin : game;
        HOST_CHECK(row.index < fields.size() && fields[row.index].page == "Graphics");
        ++(row.plugin ? plugin_seen : game_seen)[row.index];
    }
    for (size_t i = 0; i < game.size(); ++i)
        HOST_CHECK(game_seen[i] == unsigned(game[i].page == "Graphics"));
    for (size_t i = 0; i < plugin.size(); ++i)
        HOST_CHECK(plugin_seen[i] == unsigned(plugin[i].page == "Graphics"));
    auto future = plugin;
    future.push_back(
        {"Graphics", "Features", "FutureGraphics", "Future graphics", "0", "", {{"0", "Off"}, {"1", "On"}}});
    const auto extended = graphics_rows(game, future);
    HOST_CHECK(extended.size() == rows.size() + 1 && extended.back().plugin && extended.back().index == future.size() - 1 &&
           extended.back().group == graphics_other_group);
    std::printf("Graphics grouping: %zu fields exactly once, future field fallback PASS\n", rows.size());
    unsigned general_described = 0;
    for (const auto& f : game)
        if (f.section == "system")
        {
            if (f.key == "CHATLOG")
            {
                HOST_CHECK(f.label == "Save chat logs" && f.note == "Save chat, action, mail and casino logs to disk.");
                HOST_CHECK(f.choices.size() == 2 && f.choices[0].value == "0" && f.choices[1].value == "1" &&
                       f.defaults.empty());
                ++general_described;
            }
            if (f.key == "MOUSE_OPERATION")
            {
                HOST_CHECK(f.label == "Mouse control" && f.note == "Enable mouse-based character control.");
                HOST_CHECK(f.choices.size() == 2 && f.choices[0].value == "0" && f.choices[1].value == "1" &&
                       f.defaults.empty());
                ++general_described;
            }
        }
    HOST_CHECK(general_described == 2);
    unsigned described = 0;
    for (const auto& f : game)
        if (f.page == "Graphics")
        {
            HOST_CHECK(!f.note.empty() && !f.defaults.empty() && allowed(f, Value(f.defaults)));
            ++described;
        }
    HOST_CHECK(described == 15);
    for (const auto& f : game)
        if (f.key == "CLIPPING_SCENE")
            HOST_CHECK(f.choices.front().value == "2" && f.choices.back().value == "0");
    for (const auto& f : plugin)
        if (f.key == "MSAASamples")
            HOST_CHECK(f.choices.front().value == "8" && f.choices.back().value == "2");
    HOST_CHECK(value_label(plugin[2], {}) == "Default (100)");
    HOST_CHECK(value_label(game[0], {}) == "Default (640 × 480)");
    unsigned verified_defaults = 0;
    for (const auto& f : game)
        if (const auto d = native_missing_default(f.section, f.key))
        {
            const auto it =
                std::find_if(f.choices.begin(), f.choices.end(), [&](const Choice& c) { return c.value == *d; });
            HOST_CHECK(it != f.choices.end() && value_label(f, {}) == "Default (" + it->label + ")");
            ++verified_defaults;
        }
    HOST_CHECK(verified_defaults == 28);
    std::vector<Value> missing(game.size());
    auto find_key = [&](const char* key)
    {
        const auto it = std::find_if(game.begin(), game.end(), [&](const Field& f) { return f.key == key; });
        HOST_CHECK(it != game.end());
        return size_t(it - game.begin());
    };
    validate_gamepad(game, missing);
    missing[find_key("BUTTON_Y")] = "4";
    validate_gamepad(game, missing); // actual missing Cancel=1, not preset A=4
    missing[find_key("BUTTON_Y")].reset();
    missing[find_key("BUTTON_B")] = "3"; // actual missing X=3
    bool conflict = false;
    try
    {
        validate_gamepad(game, missing);
    }
    catch (const std::runtime_error& e)
    {
        conflict = std::string(e.what()) == "Conflicting gamepad buttons.";
    }
    HOST_CHECK(conflict);
    missing[find_key("BUTTON_B")].reset();
    HOST_CHECK(binding_preset(game, missing, "Gamepad", 0)[find_key("BUTTON_A")] == Value("4"));
    HOST_CHECK(binding_preset(game, missing, "Gamepad", 0)[find_key("STICK2_INPUT_X")] == Value("3"));
    for (const auto& f : game)
    {
        if (f.key == "PL_MOVE_F")
        {
            HOST_CHECK(value_label(f, {}) == "Default (W)");
            HOST_CHECK(value_label(f, Value("")) != value_label(f, {}));
            HOST_CHECK(value_label(f, Value("not-known")) == "Existing: not-known");
            const auto matches = matching_choices(f, "space");
            HOST_CHECK(!matches.empty());
            for (auto i : matches)
                HOST_CHECK(ascii_fold(f.choices[i].label).find("space") != std::string::npos ||
                       ascii_fold(f.choices[i].value).find("space") != std::string::npos);
            HOST_CHECK(matching_choices(f, "SPACE") == matches);
            HOST_CHECK(matching_choices(f, "impossible-test-query").empty());
        }
    }
    HOST_CHECK(numeric_range(plugin[2]) && numeric_value(plugin[2], {}) == 100);
    HOST_CHECK(!numeric_value(plugin[2], Value("101")) && !numeric_value(plugin[2], Value("050")));
    unsigned numeric = 0;
    for (const auto& f : game)
    {
        if (f.key == "LOD0" || f.key == "LOD1" || f.key == "LODBUF")
        {
            const auto r = numeric_range(f);
            HOST_CHECK(r);
            ++numeric;
            HOST_CHECK(numeric_value(f, {}) == integer(f.defaults)); // executable-verified defaults
            HOST_CHECK(numeric_value(f, Value(std::to_string(r->low))) == r->low);
            HOST_CHECK(numeric_value(f, Value(std::to_string(r->high))) == r->high);
        }
        else
            HOST_CHECK(!numeric_range(f));
    }
    HOST_CHECK(numeric == 3);
    for (const auto& f : plugin)
    {
        const auto r = numeric_range(f);
        if (f.key == "MoveDeadZone" || f.key == "CameraDeadZone")
        {
            HOST_CHECK(r && r->low == 0 && r->high == 40 && numeric_value(f, {}) == 25);
        }
        else if (f.key == "TriggerThreshold")
        {
            HOST_CHECK(r && r->low == 5 && r->high == 95 && numeric_value(f, {}) == 25);
        }
        else if (f.key == "CameraSensitivity")
        {
            HOST_CHECK(r && r->low == 25 && r->high == 200 && numeric_value(f, {}) == 100);
        }
        else if (f.key == "RumbleStrength")
        {
            HOST_CHECK(r && r->low == 0 && r->high == 100 && numeric_value(f, {}) == 100);
        }
        else if (f.key == "FOVPercent")
        {
            HOST_CHECK(r && r->low == 75 && r->high == 150 && numeric_value(f, {}) == 100);
            HOST_CHECK(!numeric_value(f, Value("74")) && !numeric_value(f, Value("151")));
        }
        else if (f.key != "ScalePercent")
            HOST_CHECK(!r);
        if (r)
            ++numeric;
    }
    HOST_CHECK(numeric == 10);
    const auto native_rows = binding_indices(game, "Gamepad", false), modern_rows = modern_action_indices(plugin);
    HOST_CHECK(native_rows.size() == 17 && modern_rows.size() == CA_ACTIONS);
    for (unsigned i = 0; i < CA_ACTIONS; ++i)
        HOST_CHECK(plugin[modern_rows[i]].key == profile_schema::ca_profile_keys[i]);
    HOST_CHECK(binding_indices(plugin, "Gamepad", true).size() == 24);
    const auto native_fields = game;
    game.insert(game.end(), plugin.begin(), plugin.end());
    unsigned segmented = 0;
    for (const auto& f : game)
        if (segmented_field(f))
            ++segmented;
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    io.DisplaySize = ImVec2(1000, 800);
    io.DeltaTime = 1.f / 60.f;
    unsigned frames = 0;
    for (float scale : {1.f, 1.5f, 2.f})
    {
        theme::apply(scale);
        for (float width : {400.f, 760.f})
            for (const auto& f : game)
            {
                Value v;
                const auto r = numeric_range(f);
                if (r && !numeric_value(f, {}))
                    v = std::to_string(r->low);
                const auto original = v;
                ImGui::NewFrame();
                ImGui::SetNextWindowPos(ImVec2(0, 0));
                ImGui::SetNextWindowSize(ImVec2(width, 600));
                ImGui::Begin("Field test", nullptr, ImGuiWindowFlags_NoSavedSettings);
                draw_choice_field(f, v);
                ImGui::End();
                ImGui::Render();
                textures();
                HOST_CHECK(v == original);
                ++frames;
            }
    }
    // Exercise the actual ImGui controls using click down/up events, including
    // horizontally joined, wrapped and stacked layouts at two DPI scales.
    unsigned clicks = 0;
    for (float dpi : {1.f, 2.f})
    {
        theme::apply(dpi);
        for (const Field f :
             {Field{"Display", "screen", "MODE", "Mode", "", "", {{"0", "Fullscreen"}, {"1", "Windowed"}}},
              Field{
                  "Graphics", "Features", "DETAIL", "Detail", "1", "", {{"0", "High"}, {"1", "Medium"}, {"2", "Low"}}}})
        {
            for (float width : {420.f, 160.f, 80.f})
            {
                Value v = "future";
                SegmentLayout layout{};
                ImVec2 origin{};
                float row_height = 0, gap = 0, reset_width = 0;
                auto frame = [&](float x, float y, bool down)
                {
                    io.AddMousePosEvent(x, y);
                    io.AddMouseButtonEvent(0, down);
                    ImGui::NewFrame();
                    ImGui::SetNextWindowPos({0, 0});
                    ImGui::SetNextWindowSize({1000, 800});
                    ImGui::Begin("Click test", nullptr,
                                 ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoSavedSettings |
                                     ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize);
                    origin = ImGui::GetCursorScreenPos();
                    layout = segment_layout(f, width * dpi);
                    row_height = ImGui::GetFrameHeightWithSpacing();
                    gap = ImGui::GetStyle().ItemSpacing.x;
                    reset_width = default_button_width();
                    draw_segmented_choices(f, v, width * dpi);
                    ImGui::End();
                    ImGui::Render();
                    textures();
                };
                frame(-100, -100, false);
                frame(-100, -100, false);
                HOST_CHECK(v == Value("future"));
                if (layout.horizontal)
                {
                    const float used = layout.segment_width * float(f.choices.size()) +
                                       (layout.reset_beside ? gap + reset_width : 0.f);
                    HOST_CHECK(used <= width * dpi && width * dpi - used < float(f.choices.size()) + .01f);
                }
                auto click = [&](float x, float y)
                {
                    frame(x, y, false);
                    frame(x, y, true);
                    frame(x, y, false);
                    ++clicks;
                };
                for (size_t i = 0; i < f.choices.size(); ++i)
                {
                    const float x = origin.x + layout.segment_width * (layout.horizontal ? float(i) + .5f : .5f);
                    const float y = origin.y + row_height * (layout.horizontal ? .4f : float(i) + .4f);
                    click(x, y);
                    HOST_CHECK(v == Value(f.choices[i].value));
                }
                float x = origin.x + reset_width * .5f, y = origin.y + row_height * .4f;
                if (layout.reset_beside)
                    x += layout.segment_width * f.choices.size() + gap;
                else
                    y += row_height * (layout.horizontal ? 1.f : float(f.choices.size()));
                click(x, y);
                HOST_CHECK(!v);
                frame(-100, -100, false);
                HOST_CHECK(!v);
            }
        }
    }
    // Reset icons have independent IDs and never change drafts on redraw.
    for (float dpi : {1.f, 1.5f, 2.f})
    {
        theme::apply(dpi);
        Value a = "1", b = "2";
        ImVec2 point{};
        auto frame = [&](float x, float y, bool down)
        {
            io.AddMousePosEvent(x, y);
            io.AddMouseButtonEvent(0, down);
            ImGui::NewFrame();
            ImGui::SetNextWindowPos({0, 0});
            ImGui::SetNextWindowSize({1000, 800});
            ImGui::Begin("Reset icon test", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoSavedSettings);
            ImGui::PushID(0);
            if (default_button(!a, "Restore default"))
                a.reset();
            const auto lo = ImGui::GetItemRectMin(), hi = ImGui::GetItemRectMax();
            HOST_CHECK(std::abs((hi.x - lo.x) - (hi.y - lo.y)) < .1f);
            point = {(lo.x + hi.x) * .5f, (lo.y + hi.y) * .5f};
            ImGui::PopID();
            ImGui::SameLine();
            ImGui::PushID(1);
            if (default_button(!b, "Restore default"))
                b.reset();
            ImGui::PopID();
            ImGui::End();
            ImGui::Render();
            textures();
        };
        frame(-100, -100, false);
        frame(-100, -100, false);
        HOST_CHECK(a == Value("1") && b == Value("2"));
        frame(point.x, point.y, false);
        frame(point.x, point.y, true);
        frame(point.x, point.y, false);
        HOST_CHECK(!a && b == Value("2"));
        frame(-100, -100, false);
        HOST_CHECK(!a && b == Value("2"));
    }
    unsigned controller_frames = 0;
    for (float dpi : {1.f, 2.f})
        for (float scale : {1.f, dpi})
        {
            theme::apply(dpi);
            io.DisplaySize = {1000 * scale, 800 * scale};
            std::vector<Value> nv(native_fields.size()), mv(plugin.size());
            int nsel = -1, msel = -1;
            const auto backend =
                std::find_if(plugin.begin(), plugin.end(), [](const Field& f) { return f.key == "ModernControllers"; });
            HOST_CHECK(backend != plugin.end());
            ImVec2 table_min{}, table_max{};
            bool first = true;
            for (int pass = 0; pass < 6; ++pass)
            {
                const bool modern = pass >= 2 && (pass % 2) == 0;
                ImGui::NewFrame();
                ImGui::SetNextWindowPos({0, 0});
                ImGui::SetNextWindowSize(io.DisplaySize);
                ImGui::Begin("Controller test", nullptr,
                             ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoSavedSettings);
                Value mode = modern ? "1" : "0";
                draw_choice_field(*backend, mode);
                swui::section("Bindings");
                ImGui::SetNextItemWidth(std::min(swui::dp(220), ImGui::GetContentRegionAvail().x));
                if (ImGui::BeginCombo("##binding-preset", "Presets"))
                    ImGui::EndCombo();
                const float before = ImGui::GetCursorScreenPos().y;
                HOST_CHECK(!draw_binding_editor(modern ? plugin : native_fields, modern ? mv : nv,
                                            modern ? modern_rows : native_rows, modern ? msel : nsel));
                HOST_CHECK(ImGui::GetCursorScreenPos().y > before + swui::dp(320));
                const auto* table = ImGui::TableFindByID(ImGui::GetID("##bindings"));
                HOST_CHECK(table);
                // Two warm-up frames settle DPI-dependent outer scrollbars before
                // comparing positions across backend changes.
                if (pass >= 1)
                {
                    if (first)
                    {
                        table_min = table->OuterRect.Min;
                        table_max = table->OuterRect.Max;
                        first = false;
                    }
                    else
                        HOST_CHECK(table_min.x == table->OuterRect.Min.x && table_min.y == table->OuterRect.Min.y &&
                               table_max.x == table->OuterRect.Max.x && table_max.y == table->OuterRect.Max.y);
                }
                ImGui::End();
                ImGui::Render();
                textures();
                ++controller_frames;
            }
            HOST_CHECK(nsel == int(native_rows.front()) && msel == int(modern_rows.front()));
            for (const auto& v : nv)
                HOST_CHECK(!v);
            for (const auto& v : mv)
                HOST_CHECK(!v);
        }
    std::printf("Controller shared editor: %u frames, independent selections and drafts PASS\n", controller_frames);
    // A double-click (even reselecting the same action) arms physical assignment;
    // initial selection, redraw, single click and resets never start listening.
    theme::apply(1.f);
    io.DisplaySize = {1000, 800};
    std::vector<Value> capture_values(plugin.size());
    int capture_selection = -1;
    const std::vector<Value> capture_base(plugin.size());
    ImVec2 row_point{}, reset_point{};
    float row_pitch = 0, table_scroll = 0;
    unsigned activated_count = 0;
    auto capture_frame = [&](float x, float y, bool down, int jump = -1)
    {
        io.AddMousePosEvent(x, y);
        io.AddMouseButtonEvent(0, down);
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({0, 0});
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("Controller click test", nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove |
                         ImGuiWindowFlags_NoResize);
        bool activated =
            draw_binding_editor(plugin, capture_values, modern_rows, capture_selection, -1, jump, &capture_base);
        const auto* table = ImGui::TableFindByID(ImGui::GetID("##bindings"));
        HOST_CHECK(table);
        const auto& style = ImGui::GetStyle();
        row_pitch = ImGui::GetFrameHeight() + 2 * style.CellPadding.y;
        row_point = {table->Columns[0].MinX + 20.f,
                     table->OuterRect.Min.y + ImGui::GetTextLineHeight() + 2 * style.CellPadding.y + row_pitch * .5f};
        reset_point = {table->Columns[2].WorkMinX + default_button_width() * .5f, row_point.y};
        table_scroll = table->InnerWindow->Scroll.y;
        ImGui::End();
        ImGui::Render();
        textures();
        activated_count += activated;
    };
    capture_frame(-100, -100, false);
    capture_frame(-100, -100, false);
    HOST_CHECK(!activated_count && capture_selection == int(modern_rows[0]));
    auto row_click = [&](unsigned row)
    {
        float x = row_point.x, y = row_point.y + row * row_pitch;
        capture_frame(x, y, false);
        capture_frame(x, y, true);
        capture_frame(x, y, false);
    };
    row_click(0);
    HOST_CHECK(activated_count == 0 && capture_selection == int(modern_rows[0]));
    row_click(0);
    HOST_CHECK(activated_count == 1 && capture_selection == int(modern_rows[0]));
    for (int i = 0; i < 30; ++i)
        capture_frame(-100, -100, false);
    row_click(1);
    HOST_CHECK(activated_count == 1 && capture_selection == int(modern_rows[1]));
    row_click(1);
    HOST_CHECK(activated_count == 2 && capture_selection == int(modern_rows[1]));
    capture_frame(-100, -100, false);
    HOST_CHECK(activated_count == 2);
    for (const auto& v : capture_values)
        HOST_CHECK(!v);
    capture_values[modern_rows[0]] = "1";
    capture_values[modern_rows[1]] = "2";
    capture_values[modern_rows[2]] = "3";
    for (int i = 0; i < 30; ++i)
        capture_frame(-100, -100, false);
    const float rx = reset_point.x, ry = reset_point.y + 2 * row_pitch;
    capture_frame(rx, ry, false);
    capture_frame(rx, ry, true);
    capture_frame(rx, ry, false);
    HOST_CHECK(activated_count == 2 && capture_selection == int(modern_rows[1]) &&
           capture_values[modern_rows[0]] == Value("1") && capture_values[modern_rows[1]] == Value("2") &&
           !capture_values[modern_rows[2]]);
    const auto saved_capture_values = capture_values;
    capture_frame(-100, -100, false, int(modern_rows.back()));
    capture_frame(-100, -100, false);
    capture_frame(-100, -100, false);
    HOST_CHECK(activated_count == 2 && capture_selection == int(modern_rows.back()) && table_scroll > 0 &&
           capture_values == saved_capture_values);
    std::puts(
        "Controller row activation: single/double click distinction, isolated row reset, nonmutating search jump PASS");
    ImGui::DestroyContext();
    std::printf("Field UI: %zu fields, %u frames, defaults, search, numeric ranges, %u segmented fields, %u actual "
                "clicks PASS\n",
                game.size(), frames, segmented, clicks);
}
