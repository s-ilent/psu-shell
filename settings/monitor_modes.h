#pragma once
#include <algorithm>
#include <vector>

namespace psuset
{
struct MonitorSize
{
    unsigned width = 0, height = 0;
    explicit operator bool() const
    {
        return width && height;
    }
};
inline bool operator==(MonitorSize a, MonitorSize b)
{
    return a.width == b.width && a.height == b.height;
}
struct MonitorMode
{
    MonitorSize size;
    std::vector<unsigned> rates;
};
inline const MonitorMode* find_monitor_mode(const std::vector<MonitorMode>& modes, MonitorSize size)
{
    const auto i = std::find_if(modes.begin(), modes.end(), [&](const MonitorMode& m) { return m.size == size; });
    return i == modes.end() ? nullptr : &*i;
}
inline void record_monitor_mode(std::vector<MonitorMode>& modes, MonitorSize size, unsigned hz)
{
    if (!size)
        return;
    auto i = std::find_if(modes.begin(), modes.end(), [&](const MonitorMode& m) { return m.size == size; });
    if (i == modes.end())
    {
        modes.push_back({size, {}});
        i = modes.end() - 1;
    }
    // Windows reports 0 or 1 for driver-default frequency, not a measured Hz.
    if (hz > 1 && std::find(i->rates.begin(), i->rates.end(), hz) == i->rates.end())
    {
        i->rates.push_back(hz);
        std::sort(i->rates.begin(), i->rates.end());
    }
}
inline void sort_monitor_modes(std::vector<MonitorMode>& modes)
{
    std::sort(modes.begin(), modes.end(), [](const MonitorMode& a, const MonitorMode& b)
              { return a.size.width != b.size.width ? a.size.width < b.size.width : a.size.height < b.size.height; });
}
} // namespace psuset
