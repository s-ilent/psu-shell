#include "../settings/monitor_modes.h"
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
int main()
{
    using namespace psuset;
    std::vector<MonitorMode> modes;
    record_monitor_mode(modes, {0, 1080}, 60);
    HOST_CHECK(modes.empty());
    record_monitor_mode(modes, {3840, 2160}, 144);
    record_monitor_mode(modes, {1920, 1080}, 60);
    record_monitor_mode(modes, {3840, 2160}, 60);
    record_monitor_mode(modes, {3840, 2160}, 144);
    record_monitor_mode(modes, {3840, 2160}, 120);
    record_monitor_mode(modes, {1920, 1080}, 1);
    record_monitor_mode(modes, {1366, 768}, 0);
    record_monitor_mode(modes, {3440, 1440}, 165);
    sort_monitor_modes(modes);
    HOST_CHECK(modes.size() == 4 && (modes.front().size == MonitorSize{1366, 768}) && modes.front().rates.empty());
    const auto* fourk = find_monitor_mode(modes, {3840, 2160});
    HOST_CHECK(fourk && (fourk->rates == std::vector<unsigned>{60, 120, 144}));
    const auto* hd = find_monitor_mode(modes, {1920, 1080});
    HOST_CHECK(hd && (hd->rates == std::vector<unsigned>{60}));
    HOST_CHECK(find_monitor_mode(modes, {3440, 1440}) && !find_monitor_mode(modes, {2560, 1440}));
    std::puts("Monitor modes: duplicate rasters/rates, driver-default rate, ultrawide metadata and sorting PASS");
}
