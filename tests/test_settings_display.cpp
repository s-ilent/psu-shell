#include "../settings/schema.h"
#include "../settings/resolution_selection.h"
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
    HOST_CHECK(valid_display_pair({}, {}));
    HOST_CHECK(valid_display_pair(Value("0"), Value("0")));
    HOST_CHECK(valid_display_pair(Value("1280"), Value("720")));
    HOST_CHECK(valid_display_pair(Value("1600"), Value("900")));
    HOST_CHECK(valid_display_pair(Value("7680"), Value("4320")));
    HOST_CHECK(valid_display_pair(Value("1366"), Value("768")));
    HOST_CHECK(valid_display_pair(Value("1281"), Value("721")));
    HOST_CHECK(valid_display_pair(Value("1360"), Value("768")));
    HOST_CHECK(valid_display_pair(Value("3440"), Value("1440")));
    HOST_CHECK(!valid_display_pair(Value("0"), {}));
    HOST_CHECK(valid_display_pair(Value("1280"), Value("1080")));
    HOST_CHECK(!valid_display_pair(Value("1280"), Value("0")));
    HOST_CHECK(!valid_display_pair(Value("0"), Value("720")));
    HOST_CHECK(!valid_display_pair(Value("7680"), Value("4321")));
    HOST_CHECK(!valid_display_pair(Value("1280 "), Value("720")));
    HOST_CHECK(!valid_display_pair(Value("-1280"), Value("720")));
    auto f = plugin_fields();
    HOST_CHECK(allowed(f[0], Value("1600")) && allowed(f[1], Value("900")));
    HOST_CHECK(!allowed(f[0], Value("1279")) && !allowed(f[1], Value("4321")));
    const ResolutionDraft unset{}, zero{"0", "0", "0"}, inactive{"1", "1920", "1080"}, invalid{"5", "1920", {}};
    const Modes modified{3840, 2160, 800, 600, 1024, 768, 3840, 2160, 1280, 1024, 3840, 2160};
    HOST_CHECK(!requested_size(stock_modes, unset));
    HOST_CHECK(requested_size(stock_modes, inactive) == (ResolutionSize{800, 600}));
    HOST_CHECK(!requested_size(stock_modes, invalid));
    HOST_CHECK(override_disabled(zero) && override_valid(inactive) && !override_valid(invalid));
    auto next = select_resolution(stock_modes, unset, {1920, 1080});
    HOST_CHECK(next && next->slot == Value("5") && next->width == Value("1920") && next->height == Value("1080"));
    next = select_resolution(stock_modes, *next, {800, 600});
    HOST_CHECK(next && next->slot == Value("1") && !next->width && !next->height);
    next = select_resolution(stock_modes, zero, {800, 600});
    HOST_CHECK(next && next->slot == Value("1") && next->width == Value("0") && next->height == Value("0"));
    next = select_resolution(modified, {"3", {}, {}}, {3840, 2160});
    HOST_CHECK(next && next->slot == Value("3") && !next->width && !next->height);
    next = select_resolution(modified, {"5", "1920", "1080"}, {3840, 2160});
    HOST_CHECK(next && next->slot == Value("5") && !next->width && !next->height);
    for (const auto size : std::array<ResolutionSize, 6>{
             {{1600, 1200}, {1920, 1200}, {2560, 1080}, {3440, 1440}, {5120, 1440}, {7680, 2160}}})
    {
        const auto chosen = select_resolution(stock_modes, unset, size);
        HOST_CHECK(chosen && chosen->slot == Value("5") && requested_size(stock_modes, *chosen) == size);
    }
    for (const auto size : std::array<ResolutionSize, 4>{{{2560, 720}, {7680, 720}, {1280, 800}, {1280, 1080}}})
    {
        const auto chosen = select_resolution(stock_modes, unset, size);
        HOST_CHECK(chosen && chosen->slot == Value("5") && requested_size(stock_modes, *chosen) == size);
    }
    HOST_CHECK(!select_resolution(stock_modes, unset, {2560, 719}));
    HOST_CHECK(!valid_display_pair(Value("1280"), Value("960"))); // native slot, not custom override
    HOST_CHECK(select_resolution(stock_modes, unset, {1280, 960})->slot == Value("3"));
    HOST_CHECK(!select_resolution(stock_modes, unset, {1920, 2560}));
    HOST_CHECK(!select_resolution(stock_modes, unset, {0, 0}));
    for (const auto& modes : {stock_modes, modified})
    {
        const auto sizes = resolution_sizes(modes);
        for (size_t i = 0; i < sizes.size(); ++i)
        {
            HOST_CHECK(std::count(sizes.begin(), sizes.end(), sizes[i]) == 1);
            const auto chosen = select_resolution(modes, unset, sizes[i]);
            HOST_CHECK(chosen && requested_size(modes, *chosen) == sizes[i]);
        }
        const bool rounded = valid_display_pair(Value("1366"), Value("768"));
        HOST_CHECK(bool(select_resolution(modes, unset, {1366, 768})) == rounded);
        HOST_CHECK((std::find(sizes.begin(), sizes.end(), ResolutionSize{1366, 768}) != sizes.end()) == rounded);
    }
    for (unsigned n = 80; n <= 480; ++n)
    {
        const ResolutionSize size{16 * n, 9 * n};
        const auto chosen = select_resolution(stock_modes, inactive, size);
        HOST_CHECK(chosen && requested_size(stock_modes, *chosen) == size);
    }
    std::puts("Unified resolution selector: native, override, duplicate mode, inactive/invalid, rounded admission and "
              "401 exact 16:9 sizes PASS");
    std::puts(
        "Display override: paired defaults, rounded 16:9 and non-16:9 fit sizes, singular/portrait/bounds guards PASS");
}
