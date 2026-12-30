#include "../settings/search_index.h"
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
#include <vector>
struct Choice
{
    std::string value, label;
};
struct Field
{
    std::string page, section, key, label, note;
    std::vector<Choice> choices;
};
int main()
{
    using namespace psuset;
    const std::vector<Field> game{
        {"Display", "screen", "RESOLUTION", "Screen resolution", "Screen size", {{"0", "640 x 480"}}},
        {"Graphics", "performance", "MIPMAP", "Mipmaps", "Texture shimmer", {{"1", "On"}}},
        {"Keyboard", "keyboard", "PL_MOVE_F", "Move forward", "", {{"W", "W"}}},
        {"Gamepad", "gamepad1", "BUTTON_A", "Cancel", "", {{"1", "Button 1"}}},
        {"General", "system", "CHATLOG", "Save chat logs", "", {}}};
    const std::vector<Field> plugin{
        {"Display", "Display", "Width", "Override width", "", {}},
        {"Display", "Display", "Height", "Override height", "", {}},
        {"Graphics", "Features", "AmbientOcclusion", "Ambient occlusion", "Contact shadows", {{"1", "On"}}},
        {"Controller",
         "Features",
         "ModernControllers",
         "Modern controllers",
         "",
         {{"0", "Native DirectInput"}, {"1", "SDL3 direct"}}},
        {"Controller", "Controller", "MoveDeadZone", "Movement dead zone (%)", "", {}},
        {"Controller", "Controller", "RadialMovement", "Movement dead zone shape", "", {}},
        {"Controller", "Controller.abc", "MoveDeadZone", "Movement dead zone (%)", "", {}},
        {"Controller", "ControllerProfiles", "Profile1", "Legacy profile", "", {}}};
    auto page = [](std::string_view p) { return p == "Gamepad" ? "Controller" : p == "General" ? "Advanced" : p; };
    auto modern = build_search_index(game, plugin, true, page);
    auto legacy = build_search_index(game, plugin, false, page);
    HOST_CHECK(modern.size() == 7 && legacy.size() == 7);
    auto hits = search_settings(modern, "  CONTACT  shadows ");
    HOST_CHECK(hits.size() == 1 && modern[hits.front()].location.key == "AmbientOcclusion");
    hits = search_settings(modern, "monitor refresh");
    HOST_CHECK(hits.size() == 1 && modern[hits.front()].location.matches(false, game.front()));
    hits = search_settings(modern, "movement dead");
    HOST_CHECK(hits.size() == 1 && modern[hits.front()].location.key == "MoveDeadZone");
    HOST_CHECK(search_settings(legacy, "movement dead").empty());
    HOST_CHECK(search_settings(modern, "button 1").empty() && search_settings(legacy, "button 1").size() == 1);
    hits = search_settings(modern, "chat logs");
    HOST_CHECK(hits.size() == 1 && modern[hits.front()].location.page == "Advanced");
    hits = search_settings(modern, "native directinput");
    HOST_CHECK(hits.size() == 1 && modern[hits.front()].location.key == "ModernControllers");
    hits = search_settings(modern, "ambient occlusion");
    HOST_CHECK(hits.size() == 1 && modern[hits.front()].location.plugin);
    HOST_CHECK(search_settings(modern, " \t ").empty() && search_settings(modern, "unknown thing").empty());
    std::puts("Settings search: case/word matching, descriptions, choices, backend visibility, hidden fields and exact "
              "identity PASS");
}
