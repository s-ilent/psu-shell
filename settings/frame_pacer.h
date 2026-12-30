#pragma once
#include <cstdint>

namespace psuset
{
// UI-only pacing. Time is monotonic milliseconds, independent of game timing.
struct FramePacer
{
    static constexpr unsigned active_ms = 16, idle_ms = 100, background_ms = 250, burst_ms = 400;
    std::uint64_t last_frame = 0, last_input = 0;
    bool rendered_once = false, input_seen = false, redraw = true;
    void request()
    {
        redraw = true;
    }
    void input(std::uint64_t now)
    {
        last_input = now;
        input_seen = true;
        request();
    }
    unsigned wait_ms(std::uint64_t now, bool focused, bool live, bool editing) const
    {
        if (!rendered_once)
            return 0;
        const bool recent = input_seen && now - last_input < burst_ms;
        const unsigned interval = redraw || (focused && (live || editing || recent)) ? active_ms
                                  : focused                                          ? idle_ms
                                                                                     : background_ms;
        const auto elapsed = now - last_frame;
        return elapsed >= interval ? 0 : unsigned(interval - elapsed);
    }
    void rendered(std::uint64_t now)
    {
        last_frame = now;
        rendered_once = true;
        redraw = false;
    }
};
} // namespace psuset
