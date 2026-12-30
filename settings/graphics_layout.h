#pragma once
#include "schema.h"

namespace psuset
{
// Presentation order only. Never reorder either document's fields or values:
// a row refers back to its actual source and stable index within that document.
struct GraphicsPlacement
{
    unsigned group;
    const char* section;
    const char* key;
};
inline constexpr const char* graphics_group_titles[] = {
    "Visibility and detail", "Model detail limits",  "Textures and antialiasing", "Lighting and shadows",
    "Effects and colour",    "Motion and interface", "Other graphics settings"};
inline constexpr unsigned graphics_other_group = sizeof(graphics_group_titles) / sizeof(graphics_group_titles[0]) - 1;
inline constexpr GraphicsPlacement graphics_placements[] = {
    {0, "performance", "CLIPPING_SCENE"},
    {0, "performance", "CLIPPING_OBJECT"},
    {0, "performance", "CLIPPING_ENEMY"},
    {0, "performance", "CLIPPING_PLAYER"},
    {0, "Graphics", "FOVPercent"},
    {0, "Graphics", "DrawDistanceScale"},
    {0, "performance", "RATE"},
    {1, "performance", "LOD0"},
    {1, "Graphics", "HighDetailLimit"},
    {1, "performance", "LOD1"},
    {1, "Graphics", "LowDetailLimit"},
    {1, "performance", "LODBUF"},
    {1, "Graphics", "ModelCapacity"},
    {2, "performance", "LOW_TEX"},
    {2, "performance", "MIPMAP"},
    {2, "performance", "ANISOTROPIC_FILTER"},
    {2, "Features", "AnisotropicFiltering"},
    {2, "Features", "SceneMSAA"},
    {2, "Graphics", "MSAASamples"},
    {2, "Features", "CutoutAA"},
    {3, "performance", "SHADOW_LEVEL"},
    {3, "Features", "PerPixelLighting"},
    {3, "Features", "AmbientOcclusion"},
    {3, "Graphics", "AOPhases"},
    {4, "performance", "POSTEFFECT"},
    {4, "Graphics", "ObjectEffectCapacity"},
    {4, "Graphics", "DepthOfFieldScale"},
    {4, "Features", "HighPrecisionScene"},
    {4, "Features", "Bloom"},
    {4, "Features", "SoftParticles"},
    {4, "Features", "DisplayGrade"},
    {5, "performance", "INT"},
    {5, "performance", "CALC_MOTION"},
    {5, "Features", "SDFFont"},
};
struct GraphicsRow
{
    unsigned group;
    bool plugin;
    size_t index;
};
inline std::vector<GraphicsRow> graphics_rows(const std::vector<Field>& game, const std::vector<Field>& plugin)
{
    std::vector<GraphicsRow> rows;
    for (const auto& placement : graphics_placements)
    {
        const bool from_plugin = std::string_view(placement.section) != "performance";
        const auto& fields = from_plugin ? plugin : game;
        for (size_t i = 0; i < fields.size(); ++i)
        {
            const auto& f = fields[i];
            if (f.page == "Graphics" && f.section == placement.section && f.key == placement.key)
                rows.push_back({placement.group, from_plugin, i});
        }
    }
    // New schema entries must remain accessible even before a layout update.
    for (bool from_plugin : {false, true})
    {
        const auto& fields = from_plugin ? plugin : game;
        for (size_t i = 0; i < fields.size(); ++i)
            if (fields[i].page == "Graphics")
            {
                const bool found = std::any_of(rows.begin(), rows.end(), [&](const GraphicsRow& row)
                                               { return row.plugin == from_plugin && row.index == i; });
                if (!found)
                    rows.push_back({graphics_other_group, from_plugin, i});
            }
    }
    return rows;
}
} // namespace psuset
