#pragma once
// PSU host styling. Shared ShaderWall layout/widgets and the in-game overlay
// are deliberately unchanged. All ornament is procedural ImGui geometry.
#include "../third_party/shaderwall-ui/ui_workspace.h"
namespace psuset::theme
{
inline constexpr swtheme::Palette palette{0x202020, 0x343433, 0x181818, 0x646460, 0x80c784,
                                          0xe8e7e3, 0xb0b0aa, 0x80c784, 0xe9ba69, 0xffa3a0};
inline constexpr swtheme::RGB cyan = 0x69cbd3, yellow = 0xe9da71;
inline constexpr swtheme::RGB chrome_top = 0x343433, chrome_bottom = 0x2c2c2b;
inline constexpr swtheme::RGB button_top = 0x3e3e3d, button_bottom = 0x343433;
inline constexpr swtheme::RGB selected_top = 0x396443, selected_bottom = 0x305a3b;
// The host owns font discovery. Dynamic font baking keeps both roles DPI aware.
inline void set_fonts(ImFont* regular, ImFont* semibold)
{
    auto& io = ImGui::GetIO();
    io.FontDefault = regular ? regular : io.Fonts->AddFontDefaultVector();
    swtheme::semiboldFont = semibold ? semibold : io.FontDefault;
}
inline void apply(float dpi)
{
    swtheme::apply({palette, false, 1., dpi}, dpi);
    auto& s = ImGui::GetStyle();
    // Keep readable body type; tighten whitespace rather than shrinking text.
    s.WindowPadding = {10 * dpi, 8 * dpi};
    s.FramePadding = {7 * dpi, 3 * dpi};
    s.ItemSpacing = {6 * dpi, 3 * dpi};
    s.ItemInnerSpacing = {5 * dpi, 3 * dpi};
    s.CellPadding = {5 * dpi, 2 * dpi};
    s.FrameRounding = s.PopupRounding = s.ChildRounding = s.TabRounding = 0;
    s.GrabRounding = s.ScrollbarRounding = dpi;
    s.ChildBorderSize = std::max(1.f, dpi);
    auto& c = s.Colors;
    c[ImGuiCol_Separator] = swtheme::color(0x494946);
    c[ImGuiCol_Header] = swtheme::color(selected_bottom);
    c[ImGuiCol_HeaderHovered] = swtheme::color(0x41453f);
    c[ImGuiCol_HeaderActive] = swtheme::color(selected_top);
    c[ImGuiCol_Button] = swtheme::color(button_bottom);
    c[ImGuiCol_ButtonHovered] = swtheme::color(0x484846);
    c[ImGuiCol_ButtonActive] = swtheme::color(0x292929);
    c[ImGuiCol_FrameBgHovered] = swtheme::color(0x282828);
    c[ImGuiCol_FrameBgActive] = swtheme::color(0x303030);
    c[ImGuiCol_TableHeaderBg] = swtheme::color(chrome_top);
    c[ImGuiCol_TableBorderLight] = swtheme::color(0x494946);
    c[ImGuiCol_TableRowBgAlt] = swtheme::color(0x262626);
    c[ImGuiCol_TextLink] = swtheme::color(cyan);
    c[ImGuiCol_SliderGrab] = c[ImGuiCol_SliderGrabActive] = swtheme::color(palette.accent);
}
inline void icon(const swui::Page& page, ImVec2 pos, float size, ImU32 color)
{
    auto* dl = ImGui::GetWindowDrawList();
    const float stroke = std::max(1.f, size * .085f);
    auto p = [&](float x, float y) { return ImVec2(pos.x + x * size, pos.y + y * size); };
    auto line = [&](float x, float y, float u, float v) { dl->AddLine(p(x, y), p(u, v), color, stroke); };
    auto rect = [&](float x, float y, float u, float v) { dl->AddRect(p(x, y), p(u, v), color, 0, stroke, 0); };
    auto dot = [&](float x, float y) { dl->AddCircleFilled(p(x, y), size * .065f, color); };
    if (page.id == "Display")
    {
        rect(.10f, .13f, .90f, .70f);
        line(.5f, .70f, .5f, .87f);
        line(.29f, .87f, .71f, .87f);
    }
    else if (page.id == "Graphics")
    {
        const ImVec2 pts[] = {p(.5f, .07f), p(.88f, .29f), p(.88f, .71f), p(.5f, .93f), p(.12f, .71f), p(.12f, .29f)};
        dl->AddPolyline(pts, 6, color, stroke, ImDrawFlags_Closed);
        line(.12f, .29f, .5f, .51f);
        line(.88f, .29f, .5f, .51f);
        line(.5f, .51f, .5f, .93f);
    }
    else if (page.id == "Performance")
    {
        dl->AddCircle(p(.5f, .52f), size * .40f, color, 20, stroke);
        line(.5f, .52f, .76f, .28f);
        dot(.5f, .52f);
        line(.27f, .74f, .73f, .74f);
    }
    else if (page.id == "Game UI")
    {
        rect(.12f, .13f, .88f, .87f);
        line(.12f, .35f, .88f, .35f);
        line(.39f, .35f, .39f, .87f);
    }
    else if (page.id == "Audio")
    {
        const ImVec2 pts[] = {p(.10f, .37f), p(.30f, .37f), p(.55f, .16f), p(.55f, .84f), p(.30f, .63f), p(.10f, .63f)};
        dl->AddPolyline(pts, 6, color, stroke, ImDrawFlags_Closed);
        line(.70f, .35f, .79f, .50f);
        line(.79f, .50f, .70f, .65f);
        line(.84f, .23f, .97f, .50f);
        line(.97f, .50f, .84f, .77f);
    }
    else if (page.id == "Keyboard")
    {
        rect(.08f, .24f, .92f, .76f);
        for (float y : {.40f, .57f})
            for (float x : {.25f, .42f, .59f, .76f})
                dot(x, y);
    }
    else if (page.id == "Controller")
    {
        const ImVec2 pts[] = {p(.18f, .25f), p(.82f, .25f), p(.95f, .67f), p(.81f, .81f),
                              p(.62f, .60f), p(.38f, .60f), p(.19f, .81f), p(.05f, .67f)};
        dl->AddPolyline(pts, 8, color, stroke, ImDrawFlags_Closed);
        line(.27f, .35f, .27f, .55f);
        line(.17f, .45f, .37f, .45f);
        dot(.73f, .38f);
        dot(.82f, .49f);
    }
    else
    {
        for (float y : {.22f, .50f, .78f})
            line(.10f, y, .90f, y);
        dot(.32f, .22f);
        dot(.68f, .50f);
        dot(.45f, .78f);
    }
}
// Host-only chrome; shared layout and native interaction remain authoritative.
inline void gradient(ImVec2 a, ImVec2 b, swtheme::RGB top, swtheme::RGB bottom)
{
    const auto t = ImGui::GetColorU32(swtheme::color(top)), d = ImGui::GetColorU32(swtheme::color(bottom));
    ImGui::GetWindowDrawList()->AddRectFilledMultiColor(a, b, t, t, d, d);
}
inline void heading(const char* title, const swui::Page* page, bool strip)
{
    ImGui::PushFont(swtheme::semiboldFont, strip ? swui::metrics().heading : swui::metrics().font);
    const float w = std::max(1.f, ImGui::GetContentRegionAvail().x);
    const float h = strip ? std::max(ImGui::GetFrameHeight(), swui::dp(30)) : ImGui::GetTextLineHeight() + swui::dp(6);
    ImGui::Dummy({w, h});
    const auto a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
    if (strip)
        gradient(a, b, chrome_top, chrome_bottom);
    const auto color = ImGui::GetColorU32(swtheme::color(strip ? (page ? yellow : palette.text) : cyan));
    float x = a.x + (strip ? swui::dp(8) : 0.f);
    if (page && w > swui::dp(48))
    {
        const float size = swui::dp(strip ? 18 : 15);
        icon(*page, {x, a.y + (h - size) * .5f}, size, color);
        x += size + swui::dp(6);
    }
    swui::clipped_text({x, a.y + (h - ImGui::GetTextLineHeight()) * .5f}, std::max(0.f, b.x - x - swui::dp(4)), color,
                       title);
    ImGui::GetWindowDrawList()->AddLine({a.x, b.y - 1}, {b.x, b.y - 1}, ImGui::GetColorU32(ImGuiCol_Separator));
    ImGui::PopFont();
}
inline void section(const char* title)
{
    const std::string name(title);
    const char* glyph = "Advanced";
    if (name.find("resolution") != std::string::npos)
        glyph = "Display";
    else if (name.find("Bindings") != std::string::npos)
        glyph = "Keyboard";
    else if (name.find("Controller") != std::string::npos || name.find("Stick") != std::string::npos ||
             name.find("profiles") != std::string::npos)
        glyph = "Controller";
    else if (name == "Visibility and detail" || name == "Model detail limits" || name == "Textures and antialiasing" ||
             name == "Lighting and shadows" || name == "Effects and colour" || name == "Other graphics settings")
        glyph = "Graphics";
    else if (name == "Motion and interface")
        glyph = "Performance";
    const swui::Page page{glyph, "", "", "", ""};
    heading(title, &page, false);
}
inline bool command_button(const char* label, float width, bool enabled, bool primary)
{
    const float h = ImGui::GetFrameHeight();
    const auto a = ImGui::GetCursorScreenPos();
    ImGui::BeginDisabled(!enabled);
    if (enabled)
    {
        gradient(a, {a.x + width, a.y + h}, primary ? selected_top : button_top,
                 primary ? selected_bottom : button_bottom);
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
        if (primary)
        {
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, swtheme::color(selected_top));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, swtheme::color(selected_bottom));
        }
    }
    const bool pressed = ImGui::Button(label, {width, h});
    if (enabled)
        ImGui::PopStyleColor(primary ? 3 : 1);
    ImGui::EndDisabled();
    return pressed;
}
inline swui::Slot command(const char* label, std::function<void()> action, bool enabled = true, bool primary = false,
                          const char* help = nullptr)
{
    const std::string text(label);
    const float w = swui::button_width(label);
    return {{w, w, 0},
            [=](float width)
            {
                const bool pressed = command_button(text.c_str(), width, enabled, primary);
                swui::help_tip(help);
                if (pressed)
                    action();
            }};
}
inline swui::Slot history_button(bool redo, std::function<void()> action, bool enabled)
{
    return swui::fixed(
        [=](float width)
        {
            const bool pressed = command_button(redo ? "##redo" : "##undo", width, enabled, false);
            const auto a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
            const ImVec2 center{(a.x + b.x) * .5f, (a.y + b.y) * .5f};
            const float size = swui::dp(16), stroke = std::max(1.f, swui::dp(1.5f));
            auto point = [&](float x, float y)
            { return ImVec2(center.x + (redo ? -x : x) * size, center.y + y * size); };
            auto* dl = ImGui::GetWindowDrawList();
            const auto color = ImGui::GetColorU32(enabled ? ImGuiCol_Text : ImGuiCol_TextDisabled);
            dl->AddLine(point(-.15f, -.38f), point(-.43f, -.10f), color, stroke);
            dl->AddLine(point(-.43f, -.10f), point(-.15f, .18f), color, stroke);
            dl->AddBezierCubic(point(-.43f, -.10f), point(.02f, -.10f), point(.44f, -.10f), point(.44f, .38f), color,
                               stroke);
            swui::help_tip(redo ? "Redo (Ctrl+Y / Ctrl+Shift+Z)" : "Undo (Ctrl+Z)");
            if (pressed)
                action();
        },
        30);
}
inline int navigation(const std::vector<swui::Page>& pages, int current, const swui::Chrome& chrome)
{
    int requested = current;
    std::string group;
    for (size_t i = 0; i < pages.size(); ++i)
    {
        const auto& page = pages[i];
        if (page.group != group)
        {
            group = page.group;
            if (!group.empty())
            {
                ImGui::Spacing();
                ImGui::TextDisabled("%s", group.c_str());
                ImGui::Separator();
            }
        }
        const bool selected = int(i) == current;
        if (selected)
        {
            const auto a = ImGui::GetCursorScreenPos();
            gradient(a,
                     {a.x + std::max(1.f, ImGui::GetContentRegionAvail().x),
                      a.y + std::max(ImGui::GetFrameHeight(), swui::dp(26))},
                     selected_top, selected_bottom);
            ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0, 0, 0, 0));
        }
        if (swui::navigation_item(page, selected, chrome))
            requested = int(i);
        if (selected)
            ImGui::PopStyleColor();
    }
    return requested;
}
template <class Draw>
inline void workspace(const std::vector<swui::Page>& pages, int& selection, int& lastDrawn, const swui::Chrome& chrome,
                      Draw&& draw, const std::vector<swui::Slot>& footer)
{
    heading(chrome.appName, nullptr, true);
    const int current = selection;
    const auto avail = ImGui::GetContentRegionAvail();
    const auto l = swui::workspace_layout(avail.x, avail.y, swui::row_height(footer), ImGui::GetStyle().ItemSpacing.y,
                                          swui::scale());
    ImGui::PushStyleColor(ImGuiCol_ChildBg, swtheme::color(palette.surface));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(swui::dp(7), swui::dp(6)));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(ImGui::GetStyle().ItemSpacing.x, swui::dp(2)));
    int requested = current;
    if (ImGui::BeginChild("##navigation", {l.sidebar, l.body},
                          ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding))
        requested = psuset::theme::navigation(pages, current, chrome);
    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor();
    ImGui::SameLine();
    if (current >= 0 && size_t(current) < pages.size())
    {
        const auto& page = pages[size_t(current)];
        ImGui::PushID(page.id.c_str());
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(swui::dp(7), swui::dp(5)));
        if (ImGui::BeginChild("##page", {0, l.body}, ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding,
                              ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
        {
            heading(page.title.c_str(), &page, true);
            if (!page.subtitle.empty())
                swui::caption(page.subtitle.c_str());
            if (ImGui::BeginChild("##page-content", {0, 0}, ImGuiChildFlags_None))
                draw(current);
            ImGui::EndChild();
            lastDrawn = current;
        }
        ImGui::EndChild();
        ImGui::PopStyleVar();
        ImGui::PopID();
    }
    ImGui::Separator();
    swui::row(footer);
    if (selection == current)
        selection = requested;
}
inline swui::Chrome chrome()
{
    swui::Chrome c;
    c.appName = "Phantasy Star Universe — Settings";
    c.version = "";
    c.icon = icon;
    return c;
}
inline std::vector<swui::Page> pages()
{
    return {
        {"Display", "Display", "", "System", "system"},
        {"Graphics", "Graphics", "", "System", "system"},
        {"Performance", "Performance", "", "System", "system"},
        {"Game UI", "Game UI", "", "System", "system"},
        {"Audio", "Audio", "", "System", "system"},
        {"Keyboard", "Keyboard", "", "Input", "input"},
        {"Controller", "Controller", "", "Input", "input"},
        {"Advanced", "Advanced", "", "Maintenance", "maintenance"},
    };
}
} // namespace psuset::theme
