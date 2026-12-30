#pragma once
#include <array>
#include <cmath>
#include <algorithm>
#include <cstdint>
namespace psupad
{
struct StickCalibration
{
    std::uint32_t device = 0, started = 0;
    unsigned count = 0;
    bool finished = false, rejected = false;
    std::array<float, 2> max_axis{}, max_radial{};
    void cancel()
    {
        *this = StickCalibration{};
    }
    void begin(std::uint32_t id, std::uint32_t now)
    {
        cancel();
        device = id;
        started = now;
    }
    void sample(std::uint32_t id, std::uint32_t now, const short* axes, std::uint32_t buttons, bool focus)
    {
        if (!device)
            return;
        if (id != device || !focus || buttons)
        {
            cancel();
            rejected = true;
            return;
        }
        for (unsigned i = 0; i < 2; ++i)
        {
            float x = axes[2 * i] / (axes[2 * i] < 0 ? 32768.f : 32767.f),
                  y = axes[2 * i + 1] / (axes[2 * i + 1] < 0 ? 32768.f : 32767.f);
            float radius = std::hypot(x, y);
            if (radius > .35f)
            {
                cancel();
                rejected = true;
                return;
            }
            max_axis[i] = std::max(max_axis[i], std::max(std::abs(x), std::abs(y)));
            max_radial[i] = std::max(max_radial[i], radius);
        }
        ++count;
        if (now - started >= 2000)
        {
            device = 0;
            finished = count >= 12;
            rejected = !finished;
        }
    }
    unsigned suggested(unsigned stick, bool radial) const
    {
        if (!finished || stick > 1)
            return 0;
        return std::min(40u,
                        std::max(3u, unsigned(std::ceil(100 * (radial ? max_radial[stick] : max_axis[stick]))) + 2));
    }
};
} // namespace psupad
