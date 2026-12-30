#pragma once
#include <optional>
#include <string_view>

namespace psuset
{
// Missing-key defaults from the pinned AOTI offline reader. Controller
// presets in settings.tsv are independent and must not be used as defaults.
struct NativeMissingDefault
{
    std::string_view section, key, value;
    unsigned call;
};
inline constexpr NativeMissingDefault native_missing_defaults[] = {
    {"screen", "RESOLUTION", "0", 0x758A61},
    {"screen", "WINDOW_MODE", "0", 0x758A7C},
    {"screen", "COLOR_MODE", "1", 0x758A97},
    {"screen", "VSYNCWAIT", "1", 0x758AB2},
    {"screen", "WORDWRAP", "1", 0x758ACD},
    {"system", "CHATLOG", "1", 0x758853},
    {"system", "MOUSE_OPERATION", "0", 0x75888E},
    {"sound", "BGM", "1", 0x758F3D},
    {"sound", "SE", "1", 0x758F58},
    {"sound", "STICKY_FOCUS", "0", 0x758F73},
    {"sound", "BUFFER_TYPE", "DEFAULT", 0x758F9A},
    {"gamepad1", "BUTTON_A", "1", 0x758B05},
    {"gamepad1", "BUTTON_B", "2", 0x758B20},
    {"gamepad1", "BUTTON_X", "3", 0x758B3B},
    {"gamepad1", "BUTTON_Y", "4", 0x758B56},
    {"gamepad1", "BUTTON_L1", "5", 0x758B71},
    {"gamepad1", "BUTTON_R1", "6", 0x758B8C},
    {"gamepad1", "BUTTON_L2", "7", 0x758BA7},
    {"gamepad1", "BUTTON_R2", "8", 0x758BC2},
    {"gamepad1", "BUTTON_L3", "9", 0x758BDD},
    {"gamepad1", "BUTTON_R3", "10", 0x758BF8},
    {"gamepad1", "BUTTON_START", "12", 0x758C2E},
    {"gamepad1", "BUTTON_U", "0", 0x758C49},
    {"gamepad1", "BUTTON_R", "0", 0x758C64},
    {"gamepad1", "BUTTON_D", "0", 0x758C7F},
    {"gamepad1", "BUTTON_L", "0", 0x758C9A},
    {"gamepad1", "STICK2_INPUT_X", "0", 0x758D21},
    {"gamepad1", "STICK2_INPUT_Y", "0", 0x758D3C},
};
inline std::optional<std::string_view> native_missing_default(std::string_view section, std::string_view key)
{
    for (const auto& d : native_missing_defaults)
        if (d.section == section && d.key == key)
            return d.value;
    return std::nullopt;
}
} // namespace psuset
