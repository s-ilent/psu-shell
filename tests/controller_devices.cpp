#include "../settings/controller_devices.h"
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
#include <stdexcept>
int main()
{
    using namespace psupad;
    std::vector<Device> devices;
    unsigned calls = 0;
    bool mapped = true;
    auto describe = [&](std::uint32_t id)
    {
        ++calls;
        return Device{id, std::to_string(id), mapped};
    };
    const std::uint32_t initial[] = {1, 2};
    refresh_devices(devices, initial, 2, false, describe);
    HOST_CHECK(calls == 2 && devices.size() == 2 && devices[0].id == 1 && devices[1].id == 2);
    auto* storage = devices.data();
    for (int i = 0; i < 40; ++i)
        refresh_devices(devices, initial, 2, false, describe);
    HOST_CHECK(calls == 2 && devices.data() == storage);
    const std::uint32_t change[] = {2, 3, 3, 0};
    refresh_devices(devices, change, 4, false, describe);
    HOST_CHECK(calls == 3 && devices.size() == 2 && devices[0].id == 2 && devices[1].id == 3);
    refresh_devices(devices, nullptr, 0, false, describe);
    HOST_CHECK(devices.size() == 2 && calls == 3);
    const std::uint32_t reordered[] = {3, 2};
    refresh_devices(devices, reordered, 2, false, describe);
    HOST_CHECK(calls == 3 && devices[0].id == 3 && devices[1].id == 2);
    mapped = false;
    refresh_devices(devices, reordered, 2, true, describe);
    HOST_CHECK(calls == 5 && !devices[0].mapped && !devices[1].mapped);
    const std::uint32_t unknown[] = {8};
    try
    {
        refresh_devices(devices, unknown, 1, false, [](auto) -> Device { throw std::runtime_error("mock failure"); });
        HOST_CHECK(false);
    }
    catch (const std::runtime_error&)
    {
    }
    HOST_CHECK(devices.size() == 2 && devices[0].id == 3);
    refresh_devices(devices, initial, 0, false, describe);
    HOST_CHECK(devices.empty());
    refresh_devices(devices, initial, 2, false, describe);
    HOST_CHECK(calls == 7);
    std::array<std::uint32_t, 150> many{};
    for (size_t i = 0; i < many.size(); ++i)
        many[i] = std::uint32_t(i + 10);
    refresh_devices(devices, many.data(), int(many.size()), false, describe);
    HOST_CHECK(devices.size() == 128 && calls == 135 && devices.back().id == 137);
    std::puts("Device catalog: 40 unchanged scans, hotplug, reorder, invalidation, failed enumeration, exception "
              "safety and cap PASS");
}
