#pragma once
#include "schema.h"

namespace psuset
{
// Defaults recovered from the pinned AOTI offline [performance] reader.
// Keep the reference TSV unchanged and preserve every stored INI value.
struct NativeGraphicsInfo
{
    const char* key;
    const char* def;
    const char* order;
    const char* help;
};
inline constexpr NativeGraphicsInfo native_graphics_info[] = {
    {"INT", "2", "1,2,3,4",
     "Lower frame skip gives smoother motion in the original timing mode. See Performance for high-FPS settings."},
    {"RATE", "0", "0,1,2", "Changes original effect detail, including depth of field."},
    {"LOW_TEX", "0", "0,1,2", "Lower texture quality can reduce memory use."},
    {"CLIPPING_SCENE", "2", "2,1,0", "Controls how far away scenery remains visible."},
    {"CLIPPING_OBJECT", "2", "2,1,0", "Controls how far away objects remain visible."},
    {"CLIPPING_ENEMY", "2", "2,1,0", "Controls how far away enemies remain visible."},
    {"CLIPPING_PLAYER", "2", "2,1,0", "Controls the original player draw-distance setting."},
    {"CALC_MOTION", "1", "1,0", "Choose hardware or CPU motion calculation."},
    {"POSTEFFECT", "1", "1,0", "Enables the original screen effects."},
    {"LOD0", "16", "", "Original high-detail model limit. Extended high-detail models can override it."},
    {"LOD1", "20", "",
     "Original low-detail model limit. Extended low-detail models can override it; the total model limit still "
     "applies."},
    {"LODBUF", "8", "", "Extra room in the model display pool. An extended high-detail limit replaces this value."},
    {"MIPMAP", "1", "1,0", "Reduces texture shimmer at a distance."},
    {"ANISOTROPIC_FILTER", "1", "1,0", "Keeps textures sharper at oblique angles."},
    {"SHADOW_LEVEL", "0", "5,4,3,2,1,0", "Select which categories cast original shadows."},
};
inline void order_choices(Field& f, std::string_view order)
{
    if (order.empty())
        return;
    std::vector<Choice> sorted;
    for (const auto& value : split(order, ','))
    {
        auto it = std::find_if(f.choices.begin(), f.choices.end(), [&](const Choice& c) { return c.value == value; });
        if (it == f.choices.end() ||
            std::any_of(sorted.begin(), sorted.end(), [&](const Choice& c) { return c.value == value; }))
            throw std::runtime_error("Invalid graphics presentation order: " + f.key);
        sorted.push_back(*it);
    }
    if (sorted.size() != f.choices.size())
        throw std::runtime_error("Incomplete graphics presentation order: " + f.key);
    f.choices = std::move(sorted);
}
inline void describe_native_graphics(std::vector<Field>& fields)
{
    for (auto& f : fields)
        if (f.page == "Graphics" && f.section == "performance")
        {
            for (const auto& info : native_graphics_info)
                if (f.key == info.key)
                {
                    if (!allowed(f, Value(info.def)))
                        throw std::runtime_error("Invalid recovered graphics default: " + f.key);
                    f.defaults = info.def;
                    f.note = info.help;
                    order_choices(f, info.order);
                    break;
                }
        }
}
inline void describe_native_general(std::vector<Field>& fields)
{
    for (auto& f : fields)
        if (f.page == "General" && f.section == "system")
        {
            if (f.key == "CHATLOG")
            {
                f.label = "Save chat logs";
                f.note = "Save chat, action, mail and casino logs to disk.";
            }
            if (f.key == "MOUSE_OPERATION")
                f.note = "Enable mouse-based character control.";
            if (f.key == "LANGUAGE")
                f.note = "Uses the system language in the game when unset. Requires matching game language resources.";
        }
}
inline void describe_plugin_graphics(std::vector<Field>& fields)
{
    for (auto& f : fields)
        if (f.page == "Graphics")
        {
            if (f.section == "Features" && f.choices.size() == 2 && f.choices[0].value == "0" &&
                f.choices[1].value == "1")
                order_choices(f, "1,0");
            if (f.key == "MSAASamples")
                order_choices(f, "8,4,2");
            if (f.key == "AOPhases")
                order_choices(f, "4,2,1");
            if (f.key == "DrawDistanceScale")
                f.note = "Extends scenery, object and enemy draw distances. Does not extend player draw distance. "
                         "Experimental.";
            if (f.key == "DepthOfFieldScale")
                f.note =
                    "Adds depth-of-field passes at High effect detail. May alter the blur and GPU cost. Experimental.";
            if (f.key == "ModelCapacity")
                f.note = "Raises the combined high- and low-detail model list limit from 100 to 120. Does not enlarge "
                         "the drawing resource pool. Experimental.";
            if (f.key == "HighDetailLimit")
                f.note = "Overrides the original high-detail limit and model display buffer. The combined model limit "
                         "still applies. Experimental.";
            if (f.key == "LowDetailLimit")
                f.note = "Overrides the original low-detail limit. The game can reduce this count to fit the combined "
                         "model limit. Experimental.";
            if (f.key == "HighPrecisionScene")
            {
                f.label = "High-precision rendering (Experimental)";
                f.note = "Reduces precision loss in native scene rendering. Independent of colour grading.";
            }
            if (f.key == "MSAASamples")
                f.note =
                    "More samples smooth edges at a higher GPU and memory cost. Used by scene or cutout antialiasing.";
            if (f.key == "CutoutAA")
                f.note = "Smooths edges of supported cutout textures, such as foliage. Also requests scene "
                         "multisampling; hardware support is required.";
            if (f.key == "AOPhases")
            {
                f.label = "Ambient occlusion phases (Experimental)";
                f.note = "More phases increase sampling work. Used when ambient occlusion is enabled.";
            }
            if (f.key == "DisplayGrade")
            {
                f.label = "Colour grading (Experimental)";
                f.note = "Applies GT7 SDR colour treatment. With bloom enabled, retains optical highlight energy "
                         "in FP16 before mapping when supported. Independent of the precision settings; not HDR output.";
            }
            if (f.key == "SDFFont")
            {
                f.label = "Sharper fonts (Experimental)";
                f.note = "Uses the optional psu-font.sdf asset. Missing glyphs use the original font rendering.";
            }
            if (f.key == "Bloom")
                f.label = "Bloom (Experimental)";
            if (f.key == "AnisotropicFiltering")
                f.note = "Keeps mesh textures sharper at oblique angles.";
            if (f.key == "SceneMSAA")
                f.note = "Smooths geometry edges. More samples cost more GPU time and memory.";
            if (f.key == "PerPixelLighting")
                f.note = "Improves lighting smoothness on supported models.";
            if (f.key == "Bloom")
                f.note = "Adds a soft glow to bright highlights.";
            if (f.key == "AmbientOcclusion")
                f.note = "Adds contact shadows where surfaces meet. Also requests per-pixel lighting.";
            if (f.key == "SoftParticles")
                f.note = "Softens particle edges where they intersect scenery. Also requests per-pixel lighting.";
        }
}
} // namespace psuset
