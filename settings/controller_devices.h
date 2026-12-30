#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace psupad
{
struct Device
{
    std::uint32_t id;
    std::string name;
    bool mapped;
};
// SDL instance IDs are unique for the lifetime of the subsystem. The device
// list is polled for hotplug, but identity metadata is stable until mappings
// are changed explicitly or the subsystem is restarted.
template <class Describe>
void refresh_devices(std::vector<Device>& devices, const std::uint32_t* ids, int count, bool invalidate,
                     Describe describe)
{
    if (!ids)
        return; // failed enumeration is not a successful empty snapshot
    std::array<std::uint32_t, 128> unique{};
    size_t n = 0;
    for (int i = 0; i < count && i < 128; ++i)
    {
        const auto id = ids[i];
        if (id && std::find(unique.begin(), unique.begin() + n, id) == unique.begin() + n)
            unique[n++] = id;
    }
    if (!invalidate && n == devices.size() &&
        std::equal(unique.begin(), unique.begin() + n, devices.begin(),
                   [](std::uint32_t id, const Device& d) { return id == d.id; }))
        return;
    std::vector<Device> next;
    next.reserve(n);
    for (size_t i = 0; i < n; ++i)
    {
        const auto id = unique[i];
        const auto existing = std::find_if(devices.begin(), devices.end(), [&](const Device& d) { return d.id == id; });
        if (!invalidate && existing != devices.end())
            next.push_back(*existing);
        else
            next.push_back(describe(id));
    }
    devices = std::move(next);
}
} // namespace psupad
