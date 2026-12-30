#include "settings/stick_plot.h"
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
#include <cmath>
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
    using namespace psupad;
    const auto p = stick_point({10, 20}, 5, -2, 2);
    HOST_CHECK(p.x == 5 && p.y == 25);
    const auto q = stick_point({10, 20}, 5, .5f, -.5f);
    HOST_CHECK(q.x == 12.5f && q.y == 17.5f);
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    io.Fonts->AddFontDefault();
    unsigned frames = 0;
    for (float dpi : {1.f, 1.5f, 2.f})
        for (float width : {260.f, 520.f})
        {
            ImGui::GetStyle() = ImGuiStyle();
            ImGui::GetStyle().ScaleAllSizes(dpi);
            io.DisplaySize = {width * dpi, 1000 * dpi};
            io.DeltaTime = 1.f / 60.f;
            for (unsigned k = 0; k < 4; ++k)
            {
                ImGui::NewFrame();
                ImGui::SetNextWindowPos({0, 0});
                ImGui::SetNextWindowSize(io.DisplaySize);
                ImGui::Begin("Plot", nullptr, ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoTitleBar);
                StickPlot move{.6f, -.4f, .45f, -.3f, 25, true}, camera{-1, 1, -.7f, .7f, 40, k % 2 == 0};
                draw_stick_plots(move, camera, dpi);
                ImGui::End();
                ImGui::Render();
                textures();
                HOST_CHECK(ImGui::GetDrawData()->TotalVtxCount > 0);
                ++frames;
            }
        }
    ImGui::DestroyContext();
    std::printf("Stick plots: point geometry, %u real ImGui frames, two widths and three scales PASS\n", frames);
}
