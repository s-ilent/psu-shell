#include "../settings/compact_controls.h"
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
static void textures()
{
    for (auto* t : ImGui::GetPlatformIO().Textures)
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
    unsigned cases = 0;
    for (float width = 80; width < 1000; width += 1)
        for (size_t n : {2, 3})
            for (bool reset : {false, true})
            {
                auto l = segment_geometry(width, 78, n, 6, 26, reset);
                HOST_CHECK(l.segment_width > 0);
                if (l.horizontal)
                {
                    float used = l.segment_width * n + (l.reset_beside ? 32 : 0);
                    HOST_CHECK(used <= width && width - used < float(n) + .01f);
                }
                else
                    HOST_CHECK(!l.reset_beside && l.segment_width == width);
                if (!reset)
                    HOST_CHECK(!l.reset_beside);
                ++cases;
            }
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    io.Fonts->AddFontDefaultVector();
    io.DeltaTime = 1.f / 60.f;
    unsigned frames = 0;
    for (float dpi : {1.f, 1.5f, 2.f})
        for (float width : {180.f, 280.f, 720.f})
        {
            ImGui::GetStyle() = ImGuiStyle();
            auto& st = ImGui::GetStyle();
            st.FontSizeBase = 16;
            st.FontScaleDpi = dpi;
            st.WindowPadding = {10 * dpi, 8 * dpi};
            st.FramePadding = {7 * dpi, 3 * dpi};
            st.ItemSpacing = {6 * dpi, 3 * dpi};
            st.ItemInnerSpacing = {5 * dpi, 3 * dpi};
            io.DisplaySize = {width * dpi, 320 * dpi};
            std::string q = "Bloom";
            bool changed_only = false;
            unsigned events = 0;
            ImVec2 clear{}, check{};
            auto frame = [&](ImVec2 pos, bool down)
            {
                io.AddMousePosEvent(pos.x, pos.y);
                io.AddMouseButtonEvent(0, down);
                ImGui::NewFrame();
                ImGui::SetNextWindowPos({0, 0});
                ImGui::SetNextWindowSize(io.DisplaySize);
                ImGui::Begin("Compact controls", nullptr,
                             ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoSavedSettings |
                                 ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove);
                auto a = ImGui::GetCursorScreenPos();
                float avail = ImGui::GetContentRegionAvail().x, h = ImGui::GetFrameHeight();
                auto cw = ImGui::CalcTextSize("Clear").x + 2 * st.FramePadding.x;
                auto fw = h + st.ItemInnerSpacing.x + ImGui::CalcTextSize("Changed only").x;
                auto l = search_geometry(avail, cw, fw, st.ItemSpacing.x, 140 * dpi);
                clear = {a.x + (l.inline_clear ? l.input + st.ItemSpacing.x : 0) + cw * .5f,
                         a.y + (l.inline_clear ? 0 : h + st.ItemSpacing.y) + h * .5f};
                events += draw_search_controls(q, changed_only);
                auto c = ImGui::GetItemRectMin(), d = ImGui::GetItemRectMax();
                check = {(c.x + d.x) * .5f, (c.y + d.y) * .5f};
                HOST_CHECK(d.x <= a.x + avail + 1.1f);
                if (l.inline_filter)
                    HOST_CHECK(std::abs(c.y - a.y) < 1.1f);
                else
                    HOST_CHECK(c.y > a.y);
                ImGui::End();
                ImGui::Render();
                textures();
                ++frames;
            };
            frame({-100, -100}, false);
            frame({-100, -100}, false);
            HOST_CHECK(events == 0);
            frame(check, false);
            frame(check, true);
            frame(check, false);
            HOST_CHECK(changed_only && q == "Bloom" && events == 1);
            frame(clear, false);
            frame(clear, true);
            frame(clear, false);
            HOST_CHECK(!changed_only && q.empty() && events == 2);
            frame({-100, -100}, false);
            HOST_CHECK(events == 2);
        }
    ImGui::DestroyContext();
    std::printf("Compact controls: %u segment geometry cases, %u real ImGui frames, search filter and Clear mouse "
                "input at three widths/DPIs PASS\n",
                cases, frames);
}
