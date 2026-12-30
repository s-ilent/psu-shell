// Contract between the shipped INI, native startup parser and editable schema.
// Unknown native keys are ignored by design; successful parse alone is not proof
// that an editor field works. Check the actual state produced by each choice.
#include "../settings/schema.h"
#include "../settings/dependency_notes.h"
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
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
using u32 = unsigned int;
using u8 = unsigned char;
#define HOST_TEST
#include "../core/config.inc"
#undef HOST_TEST

static u32 flags;
static bool parse(const std::string& text)
{
    return parse_config(text.data(), unsigned(text.size()), &flags) != 0;
}
static std::string entry(const psuset::Field& f, const std::string& value)
{
    return "[" + f.section + "]\n" + f.key + "=" + value + "\n";
}
static const std::map<std::string, unsigned> feature_ids{{"UI", FEATURE_UI},
                                                         {"Turbo", FEATURE_TURBO},
                                                         {"RenderLifecycle", FEATURE_RENDER},
                                                         {"ModernControllers", FEATURE_MODERN_CONTROLLER},
                                                         {"TimingLifecycle", FEATURE_TIMING},
                                                         {"InputLifecycle", FEATURE_INPUT},
                                                         {"DebugOverlay", FEATURE_DEBUG},
                                                         {"HighFPS", FEATURE_HIGHFPS},
                                                         {"HighPrecisionScene", FEATURE_SCENE_PRECISION},
                                                         {"HighPrecisionPresentation", FEATURE_PRESENT_PRECISION},
                                                         {"AnisotropicFiltering", FEATURE_MESH_FILTER},
                                                         {"SceneMSAA", FEATURE_SCENE_MSAA},
                                                         {"CutoutAA", FEATURE_CUTOUT_AA},
                                                         {"PerPixelLighting", FEATURE_PER_PIXEL},
                                                         {"Bloom", FEATURE_BLOOM},
                                                         {"GraphicsCapture", FEATURE_GRAPHICS_CAPTURE},
                                                         {"AmbientOcclusion", FEATURE_LIVE_AO},
                                                         {"SoftParticles", FEATURE_SOFT_PARTICLES},
                                                         {"DisplayGrade", FEATURE_DISPLAY_GRADE},
                                                         {"SDFFont", FEATURE_SDF_FONT},
                                                         {"LiveGraphicsTesting", FEATURE_LIVE_GRAPHICS_TEST}};
static unsigned observed(const psuset::Field& f)
{
    if (f.section == "Features")
        return (flags >> feature_ids.at(f.key)) & 1;
    if (f.section == "Controller")
    {
        for (unsigned i = 0; i < CA_ACTIONS; i++)
            if (f.key == ca_keys[i])
                return ca_config.binding[i];
        if (f.key == "MoveDeadZone")
            return ca_config.move_dead;
        if (f.key == "CameraDeadZone")
            return ca_config.camera_dead;
        if (f.key == "TriggerThreshold")
            return ca_config.trigger;
        if (f.key == "CameraSensitivity")
            return ca_config.sensitivity;
        if (f.key == "InvertCameraY")
            return ca_config.invert_y;
        if (f.key == "RadialMovement")
            return ca_config.radial_move;
        if (f.key == "RadialCamera")
            return ca_config.radial_camera;
        if (f.key == "RumbleStrength")
            return ca_config.rumble_strength;
    }
    if (f.section == "UI" && f.key == "ScalePercent")
        return ui_scale_percent;
    if (f.section == "Graphics" && f.key == "MSAASamples")
        return graphics_msaa_samples;
    if (f.section == "Graphics" && f.key == "ObjectEffectCapacity")
        return graphics_object_effect_capacity;
    if (f.section == "Graphics" && f.key == "AOPhases")
        return graphics_ao_phases;
    if (f.section == "Graphics" && f.key == "FOVPercent")
        return scene_fov_percent;
    if (f.section == "Graphics" && f.key == "DrawDistanceScale")
        return graphics_distance_scale;
    if (f.section == "Graphics" && f.key == "DepthOfFieldScale")
        return graphics_dof_scale;
    if (f.section == "Graphics" && f.key == "ModelCapacity")
        return graphics_model_capacity;
    if (f.section == "Graphics" && f.key == "HighDetailLimit")
        return graphics_high_detail_limit;
    if (f.section == "Graphics" && f.key == "LowDetailLimit")
        return graphics_low_detail_limit;
    if (f.section == "Display" && f.key == "Width")
        return display_width;
    if (f.section == "Display" && f.key == "Height")
        return display_height;
    if (f.section == "HighFPS")
    {
        if (f.key == "RenderRate")
            return b_config_rate;
    }
    throw std::runtime_error("No native state receipt for " + f.section + "/" + f.key);
}
int main()
{
    const auto fields = psuset::plugin_fields();
    HOST_CHECK(parse(""));
    std::set<std::string> keys;
    for (const auto& f : fields)
    {
        HOST_CHECK(keys.insert(f.section + "/" + f.key).second);
        HOST_CHECK(observed(f) == unsigned(psuset::integer(f.defaults)));
    }
    std::ifstream ini("psu-fix.ini", std::ios::binary);
    HOST_CHECK(ini);
    std::string text((std::istreambuf_iterator<char>(ini)), {});
    HOST_CHECK(text.size() <= FEATURE_CONFIG_CAP && parse(text));
    std::map<std::string, std::string> shipped;
    std::string section;
    for (auto line : psuset::split(text, '\n'))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.empty() || line[0] == ';' || line[0] == '#')
            continue;
        if (line[0] == '[')
        {
            HOST_CHECK(line.back() == ']');
            section = line.substr(1, line.size() - 2);
            continue;
        }
        const auto eq = line.find('=');
        HOST_CHECK(eq != line.npos);
        HOST_CHECK(shipped.emplace(section + "/" + line.substr(0, eq), line.substr(eq + 1)).second);
    }
    // Audio policies are deliberately startup-only and not exposed in the
    // editor until the native runtime acceptance gate. Verify their exact
    // shipped values rather than accepting arbitrary unrepresented fields.
    HOST_CHECK(shipped.size() == keys.size() + 7);
    HOST_CHECK(!keys.count("Features/AudioDiagnostics") && !keys.count("Features/SpatialElevation") &&
           !keys.count("Audio/SpeakerCompatibility") && !keys.count("Audio/EffectsVolume"));
    HOST_CHECK(shipped.at("Features/AudioDiagnostics") == "0" && !(flags & (1u << FEATURE_AUDIO_DIAGNOSTICS)));
    HOST_CHECK(shipped.at("Features/SpatialElevation") == "0" && !(flags & (1u << FEATURE_SPATIAL_ELEVATION)));
    HOST_CHECK(shipped.at("Audio/SpeakerCompatibility") == "0" && audio_speaker_compat == 0 &&
           !(flags & (1u << FEATURE_AUDIO)));
    HOST_CHECK(shipped.at("Audio/EffectsVolume") == "100" && audio_effects_volume == 100);
    HOST_CHECK(shipped.at("Workspace/BackgroundOpacity") == "94" && shipped.at("Workspace/FontSize") == "14" &&
               shipped.at("Workspace/UIScale") == "100");
    HOST_CHECK(flags == FEATURE_DEFAULT_MASK);
    HOST_CHECK(config_effective_features(flags, 1) == (FEATURE_DEFAULT_MASK | (1u << FEATURE_INPUT) | (1u << FEATURE_GRAPHICS) | (1u << FEATURE_RENDER)));
    for (const auto& f : fields)
    {
        const auto v = shipped.at(f.section + "/" + f.key);
        HOST_CHECK(psuset::allowed(f, psuset::Value(v)));
        HOST_CHECK(observed(f) == unsigned(psuset::integer(v)));
        HOST_CHECK(v == f.defaults);
    }
    unsigned choices = 0;
    for (const auto& f : fields)
    {
        if (psuset::display_dimension(f))
            continue;
        for (const auto& c : f.choices)
        {
            HOST_CHECK(psuset::allowed(f, psuset::Value(c.value)));
            auto config = entry(f, c.value);
            if (f.section == "Controller" && f.key == "Confirm" && c.value == "1")
                config += "Cancel=2\n";
            if (f.section == "Controller" && f.key == "Cancel" && c.value == "2")
                config += "Confirm=1\n";
            HOST_CHECK(parse(config));
            HOST_CHECK(observed(f) == unsigned(psuset::integer(c.value)));
            ++choices;
            HOST_CHECK(!parse(config + f.key + "=" + c.value + "\n"));
        }
        HOST_CHECK(!parse(entry(f, "invalid")));
        // Other fields must return to defaults on a fresh parse.
        HOST_CHECK(parse(""));
        for (const auto& g : fields)
            HOST_CHECK(observed(g) == unsigned(psuset::integer(g.defaults)));
    }
    const std::string guid = "1234567890abcdef1234567890abcdef";
    const std::string model = "[Controller." + guid + "]\n", unit = "[Controller." + guid + ".serial.4142]\n";
    const std::string profile_ini =
        unit + "RumbleStrength=15\n" + model + "MoveDeadZone=8\nName=Pad\n[Controller]\nCameraDeadZone=12\n";
    HOST_CHECK(parse(profile_ini));
    CaIdentity id{};
    CaConfig effective_profile;
    HOST_CHECK(ca_guid_parse(guid.data(), guid.data() + guid.size(), &id.guid));
    ca_identity_serial(&id, "AB");
    ca_profile_resolve(&ca_profiles, &id, &ca_config, &effective_profile);
    HOST_CHECK(effective_profile.rumble_strength == 15 && effective_profile.move_dead == 8 &&
           effective_profile.camera_dead == 12);
    HOST_CHECK(!parse(profile_ini + model + "RumbleStrength=20\n"));
    HOST_CHECK(!parse(model + "Confirm=1\n"));
    HOST_CHECK(ca_profiles.first);
    HOST_CHECK(parse("") && !ca_profiles.first);
    unsigned resolutions = 0;
    for (unsigned n = 80; n <= 480; ++n)
    {
        auto w = std::to_string(16 * n), h = std::to_string(9 * n);
        HOST_CHECK(psuset::valid_display_pair(psuset::Value(w), psuset::Value(h)));
        HOST_CHECK(parse("[Display]\nWidth=" + w + "\nHeight=" + h + "\n"));
        HOST_CHECK(display_width == 16 * n && display_height == 9 * n && (flags & (1u << FEATURE_RESOLUTION)));
        ++resolutions;
    }
    // Exhaust the complete configured width range, using integer-rounded height.
    unsigned rounded = 0;
    for (unsigned w = 1280; w <= 7680; ++w)
    {
        unsigned h = (9 * w + 8) / 16;
        auto x = std::to_string(w), y = std::to_string(h);
        HOST_CHECK(psuset::valid_display_pair(psuset::Value(x), psuset::Value(y)));
        HOST_CHECK(parse("[Display]\nWidth=" + x + "\nHeight=" + y + "\n") && display_width == w && display_height == h);
        auto bad = std::to_string(h + 2);
        const bool fit =
            w >= 1280 && h + 2 >= 720 && h + 2 <= 4320 && w >= h + 2 && !(w == 1280 && (h + 2 == 960 || h + 2 == 1024));
        HOST_CHECK(psuset::valid_display_pair(psuset::Value(x), psuset::Value(bad)) == fit);
        HOST_CHECK(bool(parse("[Display]\nWidth=" + x + "\nHeight=" + bad + "\n")) == fit);
        ++rounded;
    }
    HOST_CHECK(rounded == 6401);
    std::printf("%u rounded raster pairs and adjacent landscape settings/parser agreement PASS\n", rounded);
    HOST_CHECK(parse("[Display]\nWidth=1920\nHeight=720\n") && display_width == 1920 && display_height == 720);
    HOST_CHECK(parse("[Display]\nWidth=1280\nHeight=900\n") && display_width == 1280 && display_height == 900);
    HOST_CHECK(!parse("[Display]\nWidth=1280\nHeight=960\n"));
    HOST_CHECK(!parse("[Display]\nWidth=1280\nHeight=1024\n"));
    HOST_CHECK(!parse("[Display]\nWidth=1279\nHeight=720\n"));
    HOST_CHECK(!parse("[Display]\nWidth=1920\nHeight=719\n"));
    HOST_CHECK(!parse("[Display]\nWidth=1920\n"));
    HOST_CHECK(parse("[Display]\nWidth=0\nHeight=0\n") && !(flags & (1u << FEATURE_RESOLUTION)));
    HOST_CHECK(parse("[Features]\nCutoutAA=1\nAmbientOcclusion=1\nSoftParticles=1\nDisplayGrade=1\nHighFPS="
                 "1\nModernControllers=1\n[HighFPS]\nNativePoseSmoothing=1\n"));
    const u32 effective = config_effective_features(flags, 1);
    for (auto bit : {FEATURE_SCENE_MSAA, FEATURE_PER_PIXEL,
                     FEATURE_GRAPHICS, FEATURE_RENDER, FEATURE_TIMING, FEATURE_INPUT})
        HOST_CHECK(effective & (1u << bit));
    auto visual_defaults = []()
    {
        HOST_CHECK(b_config_camera && b_config_lod_pose && b_config_model && b_config_native && b_config_native_smooth &&
               b_config_lod_world && b_config_material && b_particle_move && !b_config_native_audit &&
               !b_particle_audit);
    };
    visual_defaults();
    for (const auto& f : fields)
        if (f.section == "HighFPS")
            HOST_CHECK(f.key == "RenderRate");
    HOST_CHECK(parse("[HighFPS]\nCameraSmoothing=0\nLODAnimationSmoothing=0\nModelSmoothing=0\nNativePoseAudit="
                 "1\nNativePoseSmoothing=0\nLODWorldSmoothing=0\nMaterialUVSmoothing=0\n"));
    visual_defaults();
    b_config_camera = b_config_lod_pose = b_config_model = b_config_native = b_config_native_smooth =
        b_config_lod_world = b_config_material = b_particle_move = 0;
    b_config_native_audit = b_particle_audit = 1;
    HOST_CHECK(!parse("[HighFPS]\nRenderRate=143\n"));
    HOST_CHECK(!b_config_camera && b_particle_audit);
    HOST_CHECK(parse(""));
    visual_defaults();
    HOST_CHECK(b_config_native && b_config_native_smooth && !b_config_native_audit);
    HOST_CHECK(parse("[Graphics]\nDrawDistanceScale=150\nDepthOfFieldScale=125\nLowDetailLimit=64\n"));
    HOST_CHECK(flags == (FEATURE_DEFAULT_MASK | (1u << FEATURE_EXTENDED_DETAIL) | (1u << FEATURE_EXTENDED_LOD)));
    HOST_CHECK(config_effective_features(flags, 0) == (flags | (1u << FEATURE_GRAPHICS) | (1u << FEATURE_INPUT) | (1u << FEATURE_RENDER)));
    HOST_CHECK(!parse("[Graphics]\nDrawDistanceScale=300\n") && graphics_distance_scale == 150);
    HOST_CHECK(!parse("[Graphics]\nDepthOfFieldScale=200\n") && graphics_dof_scale == 125);
    HOST_CHECK(!parse("[Graphics]\nLowDetailLimit=65\n") && graphics_low_detail_limit == 64);
    HOST_CHECK(parse("[Graphics]\nDrawDistanceScale=150\n"));
    HOST_CHECK(flags == (FEATURE_DEFAULT_MASK | (1u << FEATURE_EXTENDED_DETAIL)));
    HOST_CHECK(config_effective_features(flags, 0) == (flags | (1u << FEATURE_GRAPHICS) | (1u << FEATURE_INPUT) | (1u << FEATURE_RENDER)));
    HOST_CHECK(parse("[Graphics]\nLowDetailLimit=64\n"));
    HOST_CHECK(flags == (FEATURE_DEFAULT_MASK | (1u << FEATURE_EXTENDED_LOD)));
    HOST_CHECK(config_effective_features(flags, 0) == (flags | (1u << FEATURE_GRAPHICS) | (1u << FEATURE_INPUT) | (1u << FEATURE_RENDER)));
    HOST_CHECK(parse("[Graphics]\nHighDetailLimit=88\n"));
    HOST_CHECK(flags == (FEATURE_DEFAULT_MASK | (1u << FEATURE_EXTENDED_LOD)) && graphics_high_detail_limit == 88 &&
           !graphics_low_detail_limit);
    HOST_CHECK(!parse("[Graphics]\nHighDetailLimit=96\n") && graphics_high_detail_limit == 88);
    HOST_CHECK(!parse("[Graphics]\nHighDetailLimit=80\nHighDetailLimit=72\n") && graphics_high_detail_limit == 88);
    HOST_CHECK(parse("[Graphics]\nModelCapacity=120\n"));
    HOST_CHECK(flags == (FEATURE_DEFAULT_MASK | (1u << FEATURE_EXTENDED_LOD)) && graphics_model_capacity == 120);
    HOST_CHECK(!parse("[Graphics]\nModelCapacity=128\n") && graphics_model_capacity == 120);
    HOST_CHECK(parse("[Graphics]\nObjectEffectCapacity=512\n"));
    HOST_CHECK(flags == (FEATURE_DEFAULT_MASK | (1u << FEATURE_OBJECT_EFFECT_CAPACITY)));
    HOST_CHECK(config_effective_features(flags, 0) == (flags | (1u << FEATURE_GRAPHICS) | (1u << FEATURE_INPUT) | (1u << FEATURE_RENDER)));
    HOST_CHECK(!parse("[Graphics]\nObjectEffectCapacity=1024\n") && graphics_object_effect_capacity == 512);
    HOST_CHECK(!parse("[Graphics]\nObjectEffectCapacity=256\nObjectEffectCapacity=512\n") &&
           graphics_object_effect_capacity == 512);
    HOST_CHECK(!parse("[Graphics]\nObjectEffectCapacity=256\nModelCapacity=128\n") &&
           graphics_object_effect_capacity == 512);
    HOST_CHECK(parse("[Graphics]\nObjectEffectCapacity=256\nModelCapacity=120\n"));
    HOST_CHECK((flags & (1u << FEATURE_OBJECT_EFFECT_CAPACITY)) && (flags & (1u << FEATURE_EXTENDED_LOD)));
    HOST_CHECK(graphics_object_effect_capacity == 256 && graphics_model_capacity == 120);
    HOST_CHECK(parse("") && graphics_object_effect_capacity == 128 && !(flags & (1u << FEATURE_OBJECT_EFFECT_CAPACITY)));
    HOST_CHECK(parse("[Features]\nFutureKey=any\n")); // do not reject future track settings
    HOST_CHECK(flags == FEATURE_DEFAULT_MASK);
    HOST_CHECK(ca_valid(&ca_config));
    HOST_CHECK(parse("[Features]\nModernControllers=0\n") && !(flags & (1u << FEATURE_MODERN_CONTROLLER)));
    {
        using psuset::FeatureRequest;
        std::vector<FeatureRequest> req{
            {"SceneMSAA", "Scene multisampling", 1u << FEATURE_SCENE_MSAA, false},
            {"CutoutAA", "Cutout antialiasing", 1u << FEATURE_CUTOUT_AA, true},
            {"PerPixelLighting", "Per-pixel lighting", 1u << FEATURE_PER_PIXEL, false},
            {"AmbientOcclusion", "Ambient occlusion", 1u << FEATURE_LIVE_AO, true},
            {"SoftParticles", "Soft particles", 1u << FEATURE_SOFT_PARTICLES, true},
            {"DisplayGrade", "Colour grading", 1u << FEATURE_DISPLAY_GRADE, true},
            {"HighPrecisionScene", "High-precision rendering", 1u << FEATURE_SCENE_PRECISION, false},
            {"HighPrecisionPresentation", "10-bit presentation", 1u << FEATURE_PRESENT_PRECISION, false}};
        auto expand = [](u32 bits) { return config_effective_features(bits, 0); };
        HOST_CHECK(psuset::dependency_note(req, "SceneMSAA", expand).find("Cutout antialiasing") != std::string::npos);
        HOST_CHECK(psuset::dependency_note(req, "PerPixelLighting", expand).find("Ambient occlusion, Soft particles") !=
               std::string::npos);
        HOST_CHECK(psuset::dependency_note(req, "HighPrecisionScene", expand).empty());
        HOST_CHECK(psuset::dependency_note(req, "HighPrecisionPresentation", expand).empty());
        req[0].on = true;
        HOST_CHECK(psuset::dependency_note(req, "SceneMSAA", expand).find("Also required by:") == 0);
        req[1].on = false;
        HOST_CHECK(psuset::dependency_note(req, "SceneMSAA", expand).empty());
    }
    std::printf("Settings contract: %zu keys, %u choices, %u canonical resolutions, duplicate/invalid inputs and "
                "effective dependencies PASS\n",
                fields.size(), choices, resolutions);
}
