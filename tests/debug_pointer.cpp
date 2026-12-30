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
#include "../debug/mouse_items.h"
int main()
{
    PsuPointerGate gate{};
    PsuHitMap map{};
    psu_hit_add(&map, {1, 2, 10, 20});
    HOST_CHECK(psu_hit_test(&map, 1, 2) && !psu_hit_test(&map, 10, 20));
    for (unsigned i = 0; i < 1000; i++)
    {
        HOST_CHECK(!psu_pointer_gate(&gate, 0, 1, 1));
        HOST_CHECK(!psu_pointer_gate(&gate, 1, 1, 1));
        HOST_CHECK(psu_pointer_gate(&gate, 1, 1, 0));
        HOST_CHECK(psu_pointer_gate(&gate, 1, 1, 1));
        HOST_CHECK(psu_pointer_gate(&gate, 1, 0, 1));
        HOST_CHECK(!psu_pointer_gate(&gate, 1, 0, 0));
        HOST_CHECK(!psu_pointer_gate(&gate, 1, 0, 1));
        HOST_CHECK(!psu_pointer_gate(&gate, 1, 1, 1));
        HOST_CHECK(psu_pointer_gate(&gate, 1, 1, 0));
        HOST_CHECK(!psu_pointer_gate(&gate, 0, 1, 0));
    }
    for (unsigned i = 0; i < PSU_DEBUG_HIT_CAP; i++)
        psu_hit_add(&map, {0, 0, 1, 1});
    HOST_CHECK(map.overflow && !psu_hit_test(&map, 1, 2));
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = ImVec2(640, 480);
    io.DeltaTime = 1.f / 60;
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    for (int frame = 0; frame < 3; frame++)
    {
        psu_hit_clear(&map);
        psu_debug_hit_sink = &map;
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(10, 10));
        ImGui::SetNextWindowSize(ImVec2(300, 300));
        ImGui::Begin("test", nullptr, ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoCollapse);
        ImGui::TextUnformatted("Passive");
        auto passive = ImGui::GetItemRectMin();
        ImGui::BeginDisabled();
        psu_mouse_widget::Button("Disabled");
        auto disabled = ImGui::GetItemRectMin();
        ImGui::EndDisabled();
        psu_mouse_widget::Button("Enabled");
        auto enabled = ImGui::GetItemRectMin();
        int value = 4;
        psu_mouse_widget::SliderInt("slider", &value, 0, 10);
        auto slider = ImGui::GetCurrentContext()->LastItemData.NavRect;
        HOST_CHECK(!psu_hit_test(&map, passive.x + 1, passive.y + 1));
        HOST_CHECK(!psu_hit_test(&map, disabled.x + 1, disabled.y + 1));
        HOST_CHECK(psu_hit_test(&map, enabled.x + 1, enabled.y + 1));
        HOST_CHECK(psu_hit_test(&map, slider.Min.x + 1, slider.Min.y + 1));
        HOST_CHECK(!psu_hit_test(&map, 600, 400));
        HOST_CHECK(map.count == 2);
        ImGui::End();
        ImGui::Render();
        psu_debug_hit_sink = nullptr;
        for (auto* tex : ImGui::GetPlatformIO().Textures)
            if (tex->Status != ImTextureStatus_OK)
            {
                tex->SetTexID((ImTextureID)1);
                tex->SetStatus(ImTextureStatus_OK);
            }
    }
    ImGui::DestroyContext();
    puts("1000 gesture cycles; real ImGui enabled/disabled/text/slider/outside bounds PASS");
}
