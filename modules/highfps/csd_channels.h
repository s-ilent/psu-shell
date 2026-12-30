#ifndef PSU_HIGHFPS_CSD_CHANNELS_H
#define PSU_HIGHFPS_CSD_CHANNELS_H
/* Read-only subset of 788190/788120, with private output and exact ordinary
   parity. Interior non-looping keys only; channel 6 uses an encoded pair. */
typedef struct
{
    int tick;
    unsigned value, mode;
    float tangent0, tangent1;
    unsigned reserved;
} BCSKey;
#define BCSD_KEYS_MAX 4096u
#define BCSD_CHANNELS 15u
static float bcsd_value(unsigned v)
{
    union
    {
        unsigned u;
        float f;
    } x;
    x.u = v;
    return x.f;
}
static unsigned bcsd_bits(float f)
{
    union
    {
        unsigned u;
        float f;
    } x;
    x.f = f;
    return x.u;
}
static int bcsd_number(float v)
{
    return v >= -1e20f && v <= 1e20f;
}
static int bcsd_channel_sample(unsigned channel, const BCSKey* keys, unsigned n, float time, unsigned* out)
{
    unsigned i, lo = 0, hi = n, result = 0;
    const BCSKey *a, *b;
    double d, t, v, x, y;
    if (!keys || !out || n < 2 || n > BCSD_KEYS_MAX || channel >= BCSD_CHANNELS || channel == 6 || !bcsd_number(time))
        return 0;
    /* Float ticks are exact in this restricted range; reject malformed order. */
    for (i = 0; i < n; i++)
        if (keys[i].tick < 0 || keys[i].tick > 16777215 || (i && keys[i - 1].tick >= keys[i].tick))
            return 0;
    if (time < (float)keys[0].tick || time >= (float)keys[n - 1].tick)
        return 0;
    while (hi - lo > 1)
    {
        unsigned mid = lo + (hi - lo) / 2;
        if (time < (float)keys[mid].tick)
            hi = mid;
        else
            lo = mid;
    }
    a = keys + lo;
    b = keys + hi;
    d = (double)b->tick - a->tick;
    t = ((double)time - a->tick) / d;
    if (channel == 0 || channel >= 12)
    {
        result = a->value;
    }
    else if (channel >= 7)
    {
        /* Native 7875E0 mixes each unsigned byte independently, truncates. */
        for (i = 0; i < 4; i++)
        {
            unsigned shift = i * 8;
            v = (1 - t) * ((a->value >> shift) & 255u) + t * ((b->value >> shift) & 255u);
            if (!(v >= 0 && v < 256))
                return 0;
            result |= (unsigned)v << shift;
        }
    }
    else
    {
        x = bcsd_value(a->value);
        y = bcsd_value(b->value);
        if (!bcsd_number((float)x) || !bcsd_number((float)y) || a->mode > 2)
            return 0;
        if (a->mode == 0)
            result = a->value;
        else if (a->mode == 1)
        {
            v = (1 - t) * x + t * y;
            if (!bcsd_number((float)v))
                return 0;
            result = bcsd_bits((float)v);
        }
        else
        {
            /* Both tangent values are from the LEFT key. Native code rounds
               the value difference to float before forming coefficients. */
            double m0 = a->tangent0, m1 = a->tangent1, delta = (float)(y - x);
            if (!bcsd_number(a->tangent0) || !bcsd_number(a->tangent1))
                return 0;
            v = ((m0 + m1) * d - 2 * delta) * (t * t * t) + (3 * delta - (2 * m0 + m1) * d) * (t * t) + d * m0 * t + x;
            if (!bcsd_number((float)v))
                return 0;
            result = bcsd_bits((float)v);
        }
    }
    *out = result;
    return 1;
}
/* Atomic acceptance: verify the actual native channel word at the receipt's
   evaluated time, then compute the proposed private value. No state writes. */
static int bcsd_channel_pair(unsigned channel, const BCSKey* keys, unsigned n, float native_time, unsigned native_value,
                             float sample_time, unsigned* out)
{
    unsigned base, next;
    if (!out || !bcsd_channel_sample(channel, keys, n, native_time, &base) || base != native_value ||
        !bcsd_channel_sample(channel, keys, n, sample_time, &next))
        return 0;
    *out = next;
    return 1;
}
#endif
