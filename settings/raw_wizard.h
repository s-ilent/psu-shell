#pragma once
#include "controller_capture.h"
#include <array>
#include <cstdlib>
namespace psupad
{
struct RawSample
{
    std::array<unsigned char, 64> buttons{};
    std::array<short, 16> axes{};
    std::array<unsigned char, 8> hats{};
};
inline bool supported(RawLayout r)
{
    return r.buttons <= 64 && r.axes <= 16 && r.hats <= 8;
}
inline bool raw_neutral(const RawSample& s, const RawSample& base, RawLayout r, int tolerance)
{
    if (!supported(r))
        return false;
    for (unsigned i = 0; i < r.buttons; ++i)
        if (s.buttons[i])
            return false;
    for (unsigned i = 0; i < r.hats; ++i)
        if (s.hats[i])
            return false;
    for (unsigned i = 0; i < r.axes; ++i)
        if (std::abs(int(s.axes[i]) - int(base.axes[i])) > tolerance)
            return false;
    return true;
}
// A full axis consumes both halves; opposing half axes and distinct hat directions may coexist.
inline bool raw_conflict(std::string_view a, std::string_view b)
{
    if (a.empty() || b.empty())
        return false;
    if (a == b)
        return true;
    auto axis = [](std::string_view v)
    {
        if (v.front() == '+' || v.front() == '-')
            v.remove_prefix(1);
        if (!v.empty() && v.back() == '~')
            v.remove_suffix(1);
        return v;
    };
    auto x = axis(a), y = axis(b);
    if (x.empty() || x.front() != 'a' || x != y)
        return false;
    return !((a.front() == '+' && b.front() == '-') || (a.front() == '-' && b.front() == '+'));
}
inline std::string raw_candidate(const RawSample& s, const RawSample& base, RawLayout r, unsigned step,
                                 bool* blocked = nullptr)
{
    if (blocked)
        *blocked = false;
    if (!supported(r) || step >= 20)
        return {};
    std::string choice;
    unsigned count = 0;
    auto add = [&](std::string v)
    {
        ++count;
        choice = std::move(v);
    };
    for (unsigned i = 0; i < r.buttons; ++i)
        if (s.buttons[i])
            add((step < 14 || step >= 18) ? "b" + std::to_string(i) : "");
    for (unsigned i = 0; i < r.hats; ++i)
        if (s.hats[i])
        {
            unsigned h = s.hats[i];
            add(step < 14 && (h == 1 || h == 2 || h == 4 || h == 8) ? "h" + std::to_string(i) + "." + std::to_string(h)
                                                                    : "");
        }
    for (unsigned i = 0; i < r.axes; ++i)
    {
        int delta = int(s.axes[i]) - int(base.axes[i]);
        if (std::abs(delta) < 18000)
            continue;
        const auto a = "a" + std::to_string(i);
        const bool centered = std::abs(int(base.axes[i])) <= 10000;
        std::string v;
        if (step >= 14 && step < 18)
        {
            if (centered)
                v = a + (delta < 0 ? "~" : "");
        }
        else if (step >= 18 && base.axes[i] <= -24000 && delta > 0)
            v = a;
        else if (step >= 18 && base.axes[i] >= 24000 && delta < 0)
            v = a + "~";
        else if (centered && std::abs(int(s.axes[i])) >= 16000)
            v = (delta > 0 ? "+" : "-") + a;
        add(std::move(v));
    }
    if (blocked)
        *blocked = count > 1 || (count == 1 && choice.empty());
    return count == 1 ? choice : std::string{};
}
struct RawWizard
{
    unsigned device = 0, step = 0;
    std::uint32_t started = 0, stable_since = 0, candidate_since = 0;
    bool baseline_ready = false, stable = false, armed = false, finished = false;
    RawLayout layout{};
    RawSample base{};
    std::string candidate, message;
    std::vector<std::string> bindings = std::vector<std::string>(20);
    void cancel()
    {
        device = 0;
        armed = false;
        candidate.clear();
    }
    void begin(unsigned id, RawLayout r, std::uint32_t now)
    {
        *this = RawWizard{};
        if (!id || !supported(r))
            return;
        device = id;
        layout = r;
        started = now;
        message = "Release all buttons, sticks and triggers.";
    }
    void next(std::uint32_t now)
    {
        ++step;
        started = now;
        stable = armed = false;
        candidate.clear();
        if (step == 20)
        {
            finished = true;
            device = 0;
            message = "Review mapping, then save.";
        }
        else
            message = "Release controls before next input.";
    }
    void skip(std::uint32_t now)
    {
        if (device && baseline_ready && step >= 2)
            next(now);
    }
    void sample(unsigned id, std::uint32_t now, const RawSample& s, bool focus)
    {
        if (!device)
            return;
        if (id != device || !focus || now - started >= 20000)
        {
            cancel();
            message = "Capture cancelled (device, focus or timeout).";
            return;
        }
        if (!baseline_ready)
        {
            if (!stable || !raw_neutral(s, base, layout, 2500))
            {
                base = s;
                stable = raw_neutral(s, s, layout, 0);
                stable_since = now;
                return;
            }
            if (now - stable_since >= 300)
            {
                baseline_ready = true;
                stable = false;
                message = "Release controls before next input.";
            }
            return;
        }
        if (raw_neutral(s, base, layout, 4500))
        {
            candidate.clear();
            if (!stable)
            {
                stable = true;
                stable_since = now;
            }
            if (now - stable_since >= 120)
            {
                armed = true;
                message = "Move or press the requested control.";
            }
            return;
        }
        stable = false;
        if (!armed)
            return;
        bool blocked = false;
        auto v = raw_candidate(s, base, layout, step, &blocked);
        if (v.empty())
        {
            candidate.clear();
            if (blocked)
            {
                armed = false;
                message = "Use one compatible control. Release and try again.";
            }
            return;
        }
        if (v != candidate)
        {
            candidate = v;
            candidate_since = now;
            return;
        }
        if (now - candidate_since < 80)
            return;
        for (unsigned i = 0; i < step; ++i)
            if (raw_conflict(v, bindings[i]))
            {
                armed = false;
                candidate.clear();
                message = "That source is already mapped. Release and try another.";
                return;
            }
        bindings[step] = v;
        next(now);
    }
};
} // namespace psupad
