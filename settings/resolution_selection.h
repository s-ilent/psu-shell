#pragma once
#include "resolution.h"
#include "schema.h"

namespace psuset
{
inline constexpr Modes stock_modes{640, 480, 800, 600, 1024, 768, 1280, 960, 1280, 1024, 1280, 720};
struct ResolutionSize
{
    unsigned width, height;
};
inline bool operator==(ResolutionSize a, ResolutionSize b)
{
    return a.width == b.width && a.height == b.height;
}
struct ResolutionDraft
{
    Value slot, width, height;
};
inline int native_slot(const Value& v)
{
    for (int i = 0; i < 6; ++i)
        if (v == Value(std::to_string(i)))
            return i;
    return -1;
}
inline ResolutionSize mode_size(const Modes& modes, int slot)
{
    return {modes.at(2 * slot), modes.at(2 * slot + 1)};
}
inline bool override_disabled(const ResolutionDraft& d)
{
    return valid_display_pair(d.width, d.height) && (!d.width || integer(*d.width) == 0);
}
inline bool override_valid(const ResolutionDraft& d)
{
    return valid_display_pair(d.width, d.height) && !override_disabled(d);
}
inline std::optional<ResolutionSize> requested_size(const Modes& modes, const ResolutionDraft& d)
{
    const int slot = native_slot(d.slot);
    if (slot < 0)
        return {};
    if (slot == 5 && override_valid(d))
        return ResolutionSize{unsigned(integer(*d.width)), unsigned(integer(*d.height))};
    if (slot == 5 && !override_disabled(d))
        return {};
    return mode_size(modes, slot);
}
inline std::optional<ResolutionDraft> select_resolution(const Modes& modes, const ResolutionDraft& d,
                                                        ResolutionSize size)
{
    // Preserve the selected native slot if identical entries exist.
    int slot = native_slot(d.slot);
    if (slot < 0 || !(mode_size(modes, slot) == size))
    {
        slot = -1;
        for (int i = 0; i < 6; ++i)
            if (mode_size(modes, i) == size)
            {
                slot = i;
                break;
            }
    }
    if (slot >= 0)
    {
        if (override_disabled(d))
            return ResolutionDraft{std::to_string(slot), d.width, d.height};
        return ResolutionDraft{std::to_string(slot), {}, {}};
    }
    ResolutionDraft next{"5", std::to_string(size.width), std::to_string(size.height)};
    if (!override_valid(next))
        return {};
    return next;
}
inline std::vector<ResolutionSize> resolution_sizes(const Modes& modes)
{
    std::vector<ResolutionSize> sizes;
    auto add = [&](ResolutionSize size)
    {
        if (std::find(sizes.begin(), sizes.end(), size) == sizes.end())
            sizes.push_back(size);
    };
    for (int i = 0; i < 6; ++i)
        add(mode_size(modes, i));
    for (const auto size : std::array<ResolutionSize, 21>{
             {{1280, 720},  {1280, 800},  {1366, 768},  {2560, 720},  {3440, 720},  {1600, 900},  {1600, 1200},
              {1920, 1080}, {1920, 1200}, {2560, 1080}, {2560, 1440}, {2560, 1600}, {3200, 1800}, {3440, 1440},
              {3840, 1600}, {3840, 2160}, {5120, 1440}, {5120, 2160}, {5120, 2880}, {7680, 2160}, {7680, 4320}}})
    {
        // Native modes need no override. The shared validator determines
        // whether each non-native preset is admitted, including pixel rounding.
        if (select_resolution(modes, {}, size))
            add(size);
    }
    std::sort(sizes.begin(), sizes.end(), [](ResolutionSize a, ResolutionSize b)
              { return a.width != b.width ? a.width < b.width : a.height < b.height; });
    return sizes;
}
} // namespace psuset
