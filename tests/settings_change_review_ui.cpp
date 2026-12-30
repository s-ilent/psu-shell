#include "../settings/change_review_ui.h"
#include "imgui_internal.h"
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
    using namespace psuset;
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    io.Fonts->AddFontDefaultVector();
    std::vector<ReviewRow> rows;
    for (int i = 0; i < 32; ++i)
        rows.push_back({"Controller / Desk gamepad with long name", "Movement stick dead zone",
                        "Controller.abc/MoveDeadZone", "Inherited / not set", "25 percent", true});
    HOST_CHECK(review_category_start(0, true) && !review_category_start(1, true) && review_category_start(2, false));
    HOST_CHECK(marker_space(13, 4, true, true) == 34 && marker_space(13, 4, false, true) == 17 &&
           marker_space(13, 4, false, false) == 0);
    unsigned frames = 0;
    for (float dpi : {1.f, 1.5f, 2.f})
        for (float width : {360.f, 780.f})
        {
            ImGui::GetStyle() = ImGuiStyle();
            ImGui::GetStyle().ScaleAllSizes(dpi);
            ImGui::GetStyle().FontScaleDpi = dpi;
            io.DisplaySize = {width * dpi, 620 * dpi};
            io.DeltaTime = 1.f / 60.f;
            for (unsigned pass = 0; pass < 4; ++pass)
            {
                ImGui::NewFrame();
                ImGui::SetNextWindowPos({0, 0});
                ImGui::SetNextWindowSize(io.DisplaySize);
                ImGui::Begin("Review", nullptr, ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoTitleBar);
                HOST_CHECK(!draw_review_table(rows, 300 * dpi, pass % 2 != 0));
                const auto* table = ImGui::TableFindByID(ImGui::GetID("##change-review"));
                HOST_CHECK(table && table->ColumnsCount == 3 && table->InnerWindow);
                if (pass >= 2)
                    HOST_CHECK(table->InnerWindow->ScrollMax.y > 0 && table->InnerWindow->ScrollMax.x == 0);
                HOST_CHECK(ImGui::GetCursorScreenPos().y < io.DisplaySize.y);
                ImGui::Button("Apply to draft");
                ImGui::SameLine();
                ImGui::Button("Cancel");
                draw_review_table({}, 30 * dpi);
                ImGui::End();
                ImGui::Render();
                textures();
                HOST_CHECK(ImGui::GetDrawData()->TotalVtxCount > 0);
                ++frames;
            }
        }
    ImGui::DestroyContext();
    std::printf("Change review table: %u real ImGui frames, narrow/wide at three DPI scales, vertical scroll and "
                "accessible buttons PASS\n",
                frames);
}
