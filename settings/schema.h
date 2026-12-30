#pragma once
#include "../core/display_domain.h"
#include "native_defaults.h"
#include <algorithm>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
#include <utility>

namespace psuset
{
namespace profile_schema
{
using u32 = unsigned int;
using u8 = unsigned char;
#include "../core/controller_actions.h"
#include "../core/controller_profiles.h"
} // namespace profile_schema
using Value = std::optional<std::string>;
struct Choice
{
    std::string value, label;
};
struct Field
{
    std::string page, section, key, label, defaults, note;
    std::vector<Choice> choices;
};
inline std::vector<std::string> split(std::string_view text, char sep)
{
    std::vector<std::string> out;
    for (;;)
    {
        auto at = text.find(sep);
        out.emplace_back(text.substr(0, at));
        if (at == text.npos)
            return out;
        text.remove_prefix(at + 1);
    }
}
inline int integer(std::string_view text)
{
    std::size_t used = 0;
    int n = std::stoi(std::string(text), &used);
    if (used != text.size())
        throw std::runtime_error("Invalid integer");
    return n;
}
inline std::vector<Choice> choices(std::string_view spec)
{
    std::vector<Choice> out;
    auto at = spec.find("..");
    if (at != spec.npos)
    {
        const int a = integer(spec.substr(0, at)), b = integer(spec.substr(at + 2));
        if (a > b || static_cast<long long>(b) - a > 20000)
            throw std::runtime_error("Invalid range");
        for (long long i = a; i <= b; ++i)
        {
            auto v = std::to_string(i);
            out.push_back({v, v});
        }
    }
    else
        for (const auto& part : split(spec, ';'))
        {
            auto eq = part.find('=');
            if (eq == part.npos)
                throw std::runtime_error("Invalid choice");
            out.push_back({part.substr(0, eq), part.substr(eq + 1)});
        }
    return out;
}
inline Field parse_line(std::string_view line)
{
    auto v = split(line, '\t');
    if (v.size() != 7 || v[0].empty() || v[1].empty() || v[2].empty() || v[3].empty())
        throw std::runtime_error("Invalid seven-column settings.tsv row");
    return {v[0], v[1], v[2], v[3], v[5], v[6], choices(v[4])};
}
inline bool display_dimension(const Field& f)
{
    return f.section == "Display" && (f.key == "Width" || f.key == "Height");
}
inline bool allowed(const Field& f, const Value& v)
{
    if (f.section == "ControllerProfiles")
    {
        profile_schema::CaIdentity id{};
        profile_schema::CaConfig c;
        return !v || profile_schema::ca_legacy_parse(v->data(), v->data() + v->size(), &id, &c) >= 0;
    }
    if (f.section.rfind("Controller.", 0) == 0 && f.key == "Name")
        return !v || profile_schema::ca_name_valid(v->data(), v->data() + v->size());
    if (v && display_dimension(f))
    {
        if (v->empty() || v->size() > 4 ||
            !std::all_of(v->begin(), v->end(), [](char c) { return c >= '0' && c <= '9'; }))
            return false;
        int n = integer(*v);
        return n == 0 || (f.key == "Width" ? n >= 1280 && n <= 7680 : n >= 720 && n <= 4320);
    }
    return !v || std::any_of(f.choices.begin(), f.choices.end(), [&](const Choice& c) { return c.value == *v; });
}
inline bool valid_display_pair(const Value& width, const Value& height)
{
    if (!width && !height)
        return true;
    if (!width || !height)
        return false;
    auto dimension = [](const std::string& s) -> int
    {
        if (s.empty() || s.size() > 4 || !std::all_of(s.begin(), s.end(), [](char c) { return c >= '0' && c <= '9'; }))
            return -1;
        return integer(s);
    };
    int w = dimension(*width), h = dimension(*height);
    return w >= 0 && h >= 0 && psu_display_pair((unsigned)w, (unsigned)h);
}
inline std::vector<Field> parse_schema(std::string_view text)
{
    if (text.substr(0, 3) == "\xef\xbb\xbf")
        text.remove_prefix(3);
    std::vector<Field> fields;
    for (auto line : split(text, '\n'))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.empty())
            continue;
        auto f = parse_line(line);
        if (std::any_of(fields.begin(), fields.end(),
                        [&](const Field& other) { return other.section == f.section && other.key == f.key; }))
            throw std::runtime_error("Duplicate setting: " + f.key);
        for (const auto& c : f.choices)
            if (std::count_if(f.choices.begin(), f.choices.end(),
                              [&](const Choice& other) { return other.value == c.value; }) != 1)
                throw std::runtime_error("Duplicate choice: " + f.key);
        if (f.page == "Keyboard" && !allowed(f, Value(f.defaults)))
            throw std::runtime_error("Invalid keyboard default: " + f.key);
        if (f.page == "Gamepad")
        {
            auto defaults = split(f.defaults, ',');
            if (defaults.size() != 3)
                throw std::runtime_error("Missing controller presets: " + f.key);
            for (const auto& d : defaults)
                if (!allowed(f, Value(d)))
                    throw std::runtime_error("Invalid controller default: " + f.key);
        }
        fields.push_back(std::move(f));
    }
    if (fields.empty())
        throw std::runtime_error("Empty settings schema");
    return fields;
}
inline void validate_gamepad(const std::vector<Field>& fields, const std::vector<Value>& values)
{
    if (fields.size() != values.size())
        throw std::runtime_error("Settings size mismatch");
    std::vector<std::string> used;
    for (size_t i = 0; i < fields.size(); ++i)
    {
        const auto& f = fields[i];
        if (f.page != "Gamepad")
            continue;
        const auto missing = native_missing_default(f.section, f.key);
        if (!missing)
            throw std::runtime_error("Unknown native gamepad default: " + f.key);
        const auto v = values[i].value_or(std::string(*missing));
        if ((f.key == "BUTTON_A" || f.key == "BUTTON_B") && v == "0")
            throw std::runtime_error("Enter and Cancel cannot be unassigned.");
        if (f.key.rfind("BUTTON_", 0) == 0 && v != "0")
        {
            if (std::find(used.begin(), used.end(), v) != used.end())
                throw std::runtime_error("Conflicting gamepad buttons.");
            used.push_back(v);
        }
    }
}
inline std::vector<Value> binding_preset(const std::vector<Field>& fields, const std::vector<Value>& current,
                                         std::string_view page, unsigned index)
{
    if (fields.size() != current.size() || (page != "Keyboard" && page != "Gamepad") || (page == "Keyboard" && index) ||
        (page == "Gamepad" && index > 2))
        throw std::runtime_error("Invalid binding preset request");
    auto next = current;
    for (size_t i = 0; i < fields.size(); ++i)
        if (fields[i].page == page)
        {
            const auto& f = fields[i];
            auto options = split(f.defaults, ',');
            if (page == "Gamepad" && index >= options.size())
                throw std::runtime_error("Missing preset");
            Value value = page == "Keyboard" ? f.defaults : options[index];
            if (!allowed(f, value))
                throw std::runtime_error("Invalid preset: " + f.key);
            next[i] = std::move(value);
        }
    if (page == "Gamepad")
        validate_gamepad(fields, next);
    return next;
}
inline std::vector<Field> plugin_fields()
{
    std::vector<Field> f;
    auto add = [&](const char* page, const char* section, const char* key, const char* label, const char* spec,
                   const char* def, const char* note)
    { f.push_back({page, section, key, label, def, note, choices(spec)}); };
    add("Display", "Display", "Width", "Override width (Experimental)",
        "0=Native;1280=1280;1920=1920;2560=2560;3840=3840;5120=5120;7680=7680", "0",
        "Choose a supported landscape width and height together; custom landscape dimensions from 1280x720 up to "
        "7680x4320.");
    add("Display", "Display", "Height", "Override height (Experimental)",
        "0=Native;720=720;1080=1080;1440=1440;2160=2160;2880=2880;4320=4320", "0",
        "Both dimensions must be set together, or both left at default.");
    add("Game UI", "UI", "ScalePercent", "UI scale (%)", "50..100", "100",
        "Relative to the existing resolution-proportional game UI.");
    add("Game UI", "Features", "UI", "UI fixes", "0=Off;1=On", "1", "");
    add("Performance", "Features", "Turbo", "Turbo (F9)", "0=Off;1=On", "1", "");
    add("Advanced", "Features", "RenderLifecycle", "Render lifecycle (Experimental)", "0=Off;1=On", "0", "Experimental observer.");
    add("Advanced", "Features", "TimingLifecycle", "Timing lifecycle (Experimental)", "0=Off;1=On", "0", "Experimental observer.");
    add("Controller", "Features", "ModernControllers", "Modern controllers", "0=Native DirectInput;1=SDL3 direct", "1",
        "Uses independent action bindings below. Requires x86 SDL3.dll beside the game executable; native fallback if "
        "unavailable. Restart required.");
    const std::string pad_sources =
        "1=South (A / Cross);2=East (B / Circle);3=West (X / Square);4=North (Y / Triangle);5=Back / "
        "Create;6=Guide;7=Start / Options;8=Left stick click;9=Right stick click;10=Left shoulder;11=Right "
        "shoulder;12=D-pad up;13=D-pad down;14=D-pad left;15=D-pad right;16=Misc 1;17=Right paddle 1;18=Left paddle "
        "1;19=Right paddle 2;20=Left paddle 2;21=Touchpad;22=Misc 2;23=Misc 3;24=Misc 4;25=Misc 5;26=Misc 6;27=Left "
        "trigger;28=Right trigger";
    const std::string pad_optional = "0=Unassigned;" + pad_sources;
    add("Controller", "Controller", "Cancel", "Cancel / action palette", pad_sources.c_str(), "1",
        "Modern backend only.");
    add("Controller", "Controller", "Confirm", "Confirm / interact", pad_sources.c_str(), "2", "Modern backend only.");
    add("Controller", "Controller", "Attack", "Normal attack", pad_optional.c_str(), "3", "Modern backend only.");
    add("Controller", "Controller", "PhotonArt", "Photon Art / TECHNIC", pad_optional.c_str(), "4",
        "Modern backend only.");
    add("Controller", "Controller", "LockOn", "Lock-on", pad_optional.c_str(), "10", "Modern backend only.");
    add("Controller", "Controller", "SwitchWeapon", "Switch weapon", pad_optional.c_str(), "11",
        "Modern backend only.");
    add("Controller", "Controller", "PageLeft", "Page left", pad_optional.c_str(), "27", "Modern backend only.");
    add("Controller", "Controller", "PageRight", "Page right / chat log", pad_optional.c_str(), "28",
        "Modern backend only.");
    add("Controller", "Controller", "CharacterInfo", "Character information", pad_optional.c_str(), "8",
        "Modern backend only.");
    add("Controller", "Controller", "FirstPerson", "First-person camera", pad_optional.c_str(), "9",
        "Modern backend only.");
    add("Controller", "Controller", "Select", "Select / back", pad_optional.c_str(), "5", "Modern backend only.");
    add("Controller", "Controller", "Menu", "Main menu", pad_optional.c_str(), "7", "Modern backend only.");
    add("Controller", "Controller", "DpadUp", "D-pad up", pad_optional.c_str(), "12", "Modern backend only.");
    add("Controller", "Controller", "DpadRight", "D-pad right", pad_optional.c_str(), "15", "Modern backend only.");
    add("Controller", "Controller", "DpadDown", "D-pad down", pad_optional.c_str(), "13", "Modern backend only.");
    add("Controller", "Controller", "DpadLeft", "D-pad left", pad_optional.c_str(), "14", "Modern backend only.");
    add("Controller", "Controller", "MoveDeadZone", "Movement dead zone (%)", "0..40", "25", "Modern backend only.");
    add("Controller", "Controller", "CameraDeadZone", "Camera dead zone (%)", "0..40", "25", "Modern backend only.");
    add("Controller", "Controller", "TriggerThreshold", "Trigger threshold (%)", "5..95", "25", "Modern backend only.");
    add("Controller", "Controller", "CameraSensitivity", "Camera sensitivity (%)", "25..200", "100",
        "Modern backend only.");
    add("Controller", "Controller", "InvertCameraY", "Invert camera Y", "0=Off;1=On", "0", "Modern backend only.");
    add("Controller", "Controller", "RadialMovement", "Movement dead zone shape", "0=Original axial;1=Radial", "0",
        "Radial preserves direction and caps combined magnitude at 1.");
    add("Controller", "Controller", "RadialCamera", "Camera dead zone shape", "0=Original axial;1=Radial", "0",
        "Radial preserves direction and caps combined magnitude at 1.");
    add("Controller", "Controller", "RumbleStrength", "Vibration strength (%)", "0..100", "100",
        "0 disables SDL vibration. Original native force timing is preserved. Restart required.");
    add("Advanced", "Features", "InputLifecycle", "Input lifecycle (Experimental)", "0=Off;1=On", "0", "Experimental observer.");
    add("Advanced", "Features", "DebugOverlay", "Debug overlay (Experimental)", "0=Off;1=On", "0",
        "F10 toggles the diagnostic overlay.");
    add("Display", "Features", "HighPrecisionPresentation", "10-bit presentation (Experimental)", "0=Off;1=On", "0",
        "Experimental; native swapchain and driver checks apply.");
    add("Graphics", "Graphics", "FOVPercent", "Field of view (%) (Experimental)", "75..150", "100",
        "Percentage of the native vertical field of view. AOTI offline only. Saved startup preference; the "
        "prepared in-game Testing page can override it for the current session.");
    add("Graphics", "Graphics", "DrawDistanceScale", "Extended draw distance (Experimental)",
        "200=200%;150=150%;125=125%;100=Original", "100",
        "Extends scenery, object and enemy visibility. Experimental.");
    add("Graphics", "Graphics", "DepthOfFieldScale", "Depth-of-field passes (Experimental)", "150=150%;125=125%;100=Original", "100",
        "Extra passes at High effect detail. May change the blur. Experimental.");
    add("Graphics", "Graphics", "ModelCapacity", "Model list capacity (Experimental)", "120=120;100=100", "100",
        "Allows more models in the selection list. Experimental.");
    add("Graphics", "Graphics", "HighDetailLimit", "Extended high-detail models (Experimental)", "88=88;80=80;72=72;0=Original", "0",
        "Allows more high-detail models using the full original display pool. Overrides the original display buffer. "
        "Experimental.");
    add("Graphics", "Graphics", "LowDetailLimit", "Extended low-detail models (Experimental)", "64=64;48=48;36=36;0=Original", "0",
        "Raises the low-detail model limit. The total model limit still applies. Experimental.");
    add("Graphics", "Features", "HighPrecisionScene", "16-bit scene textures (Experimental)", "0=Off;1=On", "0",
        "Experimental RGBA16 UNORM scene targets.");
    add("Graphics", "Features", "AnisotropicFiltering", "Mesh anisotropic filtering", "0=Off;1=On", "1",
        "Up to 16x on eligible native mesh draws.");
    add("Graphics", "Features", "SceneMSAA", "Scene multisampling", "0=Off;1=On", "1", "Offscreen MSAA; hardware support required.");
    add("Graphics", "Graphics", "MSAASamples", "MSAA samples", "2=2x;4=4x;8=8x", "8",
        "Used when scene MSAA is requested.");
    add("Graphics", "Features", "CutoutAA", "Cutout antialiasing", "0=Off;1=On", "1",
        "Requests scene MSAA; hardware support required.");
    add("Graphics", "Features", "PerPixelLighting", "Per-pixel lighting (Experimental)", "0=Off;1=On", "0", "Experimental.");
    add("Graphics", "Features", "Bloom", "Bloom pyramid (Experimental)", "0=Off;1=On", "0", "Experimental.");
    add("Graphics", "Features", "AmbientOcclusion", "Ambient occlusion (Experimental)", "0=Off;1=On", "0",
        "Experimental same-frame material GTAO; requests per-pixel lighting.");
    add("Graphics", "Graphics", "AOPhases", "GTAO phases (Experimental)", "1=1;2=2;4=4", "2",
        "More phases increase cost; comparison captures always use four.");
    add("Graphics", "Graphics", "ObjectEffectCapacity", "Object effect limit (Experimental)", "512=512;256=256;128=Original", "128",
        "Allows more simultaneous object effects. Experimental; may increase CPU and memory use.");
    add("Graphics", "Features", "SoftParticles", "Soft particles (Experimental)", "0=Off;1=On", "0",
        "Experimental depth-aware fade on supported particles.");
    add("Advanced", "Features", "LiveGraphicsTesting", "Live graphics testing (Experimental)", "0=Off;1=On", "0",
        "Prepare dormant graphics hooks with DebugOverlay; session toggles do not change INI. Restart to install.");
    add("Graphics", "Features", "SDFFont", "Prebaked SDF fonts (Experimental)", "0=Off;1=On", "0",
        "Uses optional psu-font.sdf beside the plugin; missing glyphs render natively.");
    add("Graphics", "Features", "DisplayGrade", "SDR grading (Experimental)", "0=Off;1=On", "0",
        "Requires actual 16-bit scene and 10-bit presentation; not HDR or calibration.");
    add("Advanced", "Features", "GraphicsCapture", "Graphics capture (Experimental)", "0=Off;1=On", "0", "Developer capture support.");
    add("Performance", "Features", "HighFPS", "High frame rate rendering (Experimental)", "0=Off;1=On", "0",
        "Field render replay; all supported visual smoothing is automatic. Simulation remains 60 Hz.");
    add("Performance", "HighFPS", "RenderRate", "Render rate (Experimental)",
        "60=60 FPS;90=90 FPS;120=120 FPS;144=144 FPS;165=165 FPS;180=180 FPS;240=240 FPS", "120",
        "Only applies with HighFPS enabled.");

    return f;
}
inline std::string_view native_page(std::string_view original)
{
    if (original == "Gamepad")
        return "Controller";
    if (original == "General")
        return "Advanced";
    return original;
}
} // namespace psuset
