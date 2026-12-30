#pragma once
#include "../core/display_domain.h"
#include "../core/ui_affine.h"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <optional>
#include <vector>

namespace psuset
{
struct PreviewSize
{
    float width, height;
};
inline PreviewSize fit_preview(unsigned w, unsigned h, float max_w, float max_h)
{
    if (!w || !h || !(max_w > 0) || !(max_h > 0))
        return {};
    const float factor = std::min(max_w / w, max_h / h);
    return {w * factor, h * factor};
}
// Representative reference-space HUD dimensions, not recovered game geometry.
// Use the shared physical fit on the supported custom/rounded domain. Stock
// rasters use a neutral fit only for the schematic, with no user scale claim.
inline float preview_hud_scale(unsigned w, unsigned h, unsigned percent, bool enabled)
{
    const float neutral = std::min(w / 1280.f, h / 720.f);
    if (!enabled || !psu_ui_scaled_display(w, h))
        return neutral;
    const float scale = ui_affine_fit_scale(w, h, percent);
    return scale > 0 ? scale : neutral;
}
inline bool preview_scale_active(unsigned w, unsigned h, bool enabled)
{
    return enabled && psu_ui_scaled_display(w, h);
}
// An illustrative 60-degree native vertical angle, not the current camera.
inline float example_vertical_fov(unsigned percent)
{
    return 60.f * std::clamp(percent, 75u, 150u) / 100.f;
}
struct RateSuggestion
{
    unsigned fps;
    bool divisor;
};
// Match the desktop refresh, then a whole-number divisor; only otherwise
// offer the highest admitted rate below it. Never select an unlisted rate.
inline std::optional<RateSuggestion> suggest_rate(unsigned hz, const std::vector<unsigned>& rates)
{
    unsigned below = 0, divisor = 0;
    for (unsigned fps : rates)
    {
        if (!fps || fps > hz)
            continue;
        below = std::max(below, fps);
        if (hz % fps == 0)
            divisor = std::max(divisor, fps);
    }
    if (divisor)
        return RateSuggestion{divisor, true};
    if (below)
        return RateSuggestion{below, false};
    return {};
}
} // namespace psuset
