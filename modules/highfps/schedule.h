/* Integral render multiples; no clock writes. Derived from B2.8. */
static u32 b_rate_slots(u32 rate)
{
    return rate == 120u ? 1u : rate == 180u ? 2u : rate == 240u ? 3u : 0u;
}
static u32 b_rate_offset(u32 freq, u32 rate, u32 slot)
{
    if (!slot || slot > b_rate_slots(rate) || freq < rate)
        return 0;
    return (freq / rate) * slot + ((freq % rate) * slot) / rate;
}
static u32 b_rate_late(u32 freq, u32 rate)
{
    if (!b_rate_slots(rate))
        return 0;
    {
        u32 quarter = (freq / rate) / 4u, cap = freq / 500u;
        return quarter < cap ? quarter : cap;
    }
}
static double b_rate_fraction(u32 rate, u32 slot)
{
    return slot && slot <= b_rate_slots(rate) ? (double)slot / (double)(rate / 60u) : .5;
}
static int b_shared_eligible(u32 native_rate, int field, int focused, int device_ready, int turbo, int failed)
{
    return native_rate == 60u && field && focused && device_ready && !turbo && !failed;
}

/* Rational refresh grid. Frame 1 begins at grid phase zero. Every native
   tick retains one ordinary Present; other grid points are extra renders. */
static int b_cadence_valid(u32 rate)
{
    return rate == 60u || rate == 90u || rate == 120u || rate == 144u || rate == 165u || rate == 180u || rate == 240u;
}
static int b_cadence_fractional(u32 rate)
{
    return b_cadence_valid(rate) && rate % 60u != 0;
}
static u32 b_cadence_first(u32 rate, u32 frame)
{
    return (60u - (((frame - 1u) % 60u) * (rate % 60u)) % 60u) % 60u;
}
static u32 b_cadence_slots(u32 rate, u32 frame)
{
    return frame && b_cadence_valid(rate) ? (rate - 1u - b_cadence_first(rate, frame)) / 60u : 0;
}
static u32 b_cadence_num(u32 rate, u32 frame, u32 slot)
{
    return b_cadence_first(rate, frame) + 60u * slot;
}
static u32 b_cadence_offset(u32 freq, u32 rate, u32 frame, u32 slot)
{
    u32 num, den;
    if (!frame || !b_cadence_valid(rate) || slot > b_cadence_slots(rate, frame) || freq < rate)
        return 0;
    num = b_cadence_num(rate, frame, slot);
    den = rate * 60u;
    return (freq / den) * num + ((freq % den) * num) / den;
}
static double b_cadence_fraction(u32 rate, u32 frame, u32 slot)
{
    return (double)b_cadence_num(rate, frame, slot) / (double)rate;
}
static u32 b_cadence_late(u32 freq, u32 rate, u32 frame, u32 slot)
{
    u32 offset, remaining, tol, cap;
    if (!frame || !b_cadence_valid(rate) || slot > b_cadence_slots(rate, frame) || freq < rate)
        return 0;
    offset = b_cadence_offset(freq, rate, frame, slot);
    remaining = freq / 60u - offset;
    tol = (freq / rate) / 4u;
    cap = freq / 500u;
    if (tol > cap)
        tol = cap;
    return tol < remaining / 2u ? tol : remaining / 2u;
}

/* Private pose storage keeps replay slots 1..N unchanged. If the ordinary
   grid point is fractional, append it as N+1, including ticks with N=0.
   There are at most three positive sample phases at the supported rates. */
static u32 b_visual_ordinary_slot(u32 rate, u32 frame)
{
    return frame && b_cadence_fractional(rate) && b_cadence_first(rate, frame) ? b_cadence_slots(rate, frame) + 1u : 0;
}
static u32 b_visual_slots(u32 rate, u32 frame)
{
    u32 ordinary = b_visual_ordinary_slot(rate, frame);
    return ordinary ? ordinary : b_cadence_slots(rate, frame);
}
static double b_visual_fraction(u32 rate, u32 frame, u32 slot)
{
    if (!slot || slot > b_visual_slots(rate, frame))
        return 0;
    return b_cadence_fraction(rate, frame, slot == b_visual_ordinary_slot(rate, frame) ? 0u : slot);
}
