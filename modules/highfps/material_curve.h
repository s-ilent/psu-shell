/* Read-only subset of AOTI 72C990/72C780/72C3E0. No native calls.
   The caller supplies a bounded read adapter for 32-bit game addresses. */
#define BMC_MAX_TRACKS 32u
#define BMC_MAX_KEYS 256u
#define BMC_MAX_MATERIALS 8u
#define BMC_MAX_STAGES 4u
#define BMC_WORDS 32u
#define BMC_SLOTS 3u
#define BMC_CLOCK_CAP 64u
#define BMC_DRAW_CAP 64u
typedef const u32* (*BMCRead)(u32 address, u32 bytes);
typedef struct
{
    u32 dest, base, clip, root, frame, bad;
    float time;
} BMCClock;
typedef struct
{
    u32 owner, pair, source, count, frame, slots, state, model;
    u32 baseline[BMC_WORDS], pose[BMC_SLOTS][BMC_WORDS];
} BMCDraw;
static float bmc_float(u32 n)
{
    union
    {
        u32 u;
        float f;
    } v;
    v.u = n;
    return v.f;
}
static u32 bmc_bits(float f)
{
    union
    {
        u32 u;
        float f;
    } v;
    v.f = f;
    return v.u;
}
static int bmc_finite(float f)
{
    return f >= -100000.f && f <= 100000.f;
}
static int bmc_eq(const u32* a, const u32* b, u32 n)
{
    u32 i;
    for (i = 0; i < n; i++)
        if (a[i] != b[i])
            return 0;
    return 1;
}
static void bmc_copy(u32* a, const u32* b, u32 n)
{
    u32 i;
    for (i = 0; i < n; i++)
        ((volatile u32*)a)[i] = b[i];
}
#include "material_bezier.h"
static int bmc_inside(u32 flags, float lo, float hi, float t)
{
    u32 mode = flags & 0x1f0000u;
    return !(flags & 0x40u) && (mode == 0x10000u || mode == 0x20000u || mode == 0x40000u) && bmc_finite(lo) &&
           bmc_finite(hi) && t >= lo && t < hi;
}
/* 73D530 scalar and 73F020 pair: type 2 is linear, 4 is stepped.
   Only interior linear segments are accepted. No wrap or key extrapolation. */
static int bmc_linear(const u32* k, u32 n, u32 channels, float t, u32* out)
{
    u32 i, j, stride = channels + 1u;
    float lo, hi;
    double p, v;
    if (n < 2 || n > BMC_MAX_KEYS || (channels != 1 && channels != 2) || !bmc_finite(t))
        return 0;
    lo = bmc_float(k[0]);
    if (!bmc_finite(lo) || t < lo)
        return 0;
    for (i = 0; i < n; i++)
    {
        hi = bmc_float(k[i * stride]);
        if (!bmc_finite(hi) || (i && hi <= lo))
            return 0;
        lo = hi;
        for (j = 1; j < stride; j++)
            if (!bmc_finite(bmc_float(k[i * stride + j])))
                return 0;
    }
    if (t >= lo)
        return 0;
    for (i = 1; i < n; i++)
        if (t < bmc_float(k[i * stride]))
            break;
    lo = bmc_float(k[(i - 1) * stride]);
    hi = bmc_float(k[i * stride]);
    p = ((double)t - lo) / ((double)hi - lo);
    for (j = 0; j < channels; j++)
    {
        v = (1 - p) * bmc_float(k[(i - 1) * stride + j + 1]) + p * bmc_float(k[i * stride + j + 1]);
        if (!bmc_finite((float)v))
            return 0;
        out[j] = bmc_bits((float)v);
    }
    return 1;
}
/* Stepped 73D3C0/73EFD0 and scalar Hermite 73EC00. The latter
   has 16-byte keys: time, value, incoming slope, outgoing slope.
   Bound all reads and require increasing finite key times. */
static int bmc_curve(const u32* k, u32 n, u32 channels, u32 kind, float t, u32* out)
{
    u32 i, j, stride;
    float lo, hi;
    double p, h, v, a, b, c, d;
    if (kind == 2u)
        return bmc_linear(k, n, channels, t, out);
    if ((kind != 4u && kind != 16u && kind != 32u) || !n || n > BMC_MAX_KEYS || (channels != 1u && channels != 2u) ||
        ((kind == 16u || kind == 32u) && channels != 1u) || !bmc_finite(t))
        return 0;
    stride = kind == 16u ? 6u : kind == 32u ? 4u : channels + 1u;
    lo = bmc_float(k[0]);
    if (!bmc_finite(lo) || t < lo)
        return 0;
    for (i = 0; i < n; i++)
    {
        hi = bmc_float(k[i * stride]);
        if (!bmc_finite(hi) || (i && hi <= lo))
            return 0;
        lo = hi;
        for (j = 1; j < stride; j++)
            if (!bmc_finite(bmc_float(k[i * stride + j])))
                return 0;
    }
    if (kind == 4u)
    {
        for (i = 1; i < n; i++)
            if (t < bmc_float(k[i * stride]))
                break;
        for (j = 0; j < channels; j++)
            out[j] = k[(i - 1u) * stride + j + 1u];
        return 1;
    }
    if (n == 1u || t >= lo)
    {
        out[0] = k[(n - 1u) * stride + 1u];
        return 1;
    }
    for (i = 1; i < n; i++)
        if (t < bmc_float(k[i * stride]))
            break;
    k += (i - 1u) * stride;
    if (kind == 16u)
        return bmc_bezier_segment(k, t, out);
    lo = bmc_float(k[0]);
    hi = bmc_float(k[4]);
    h = (double)hi - lo;
    p = ((double)t - lo) / h;
    d = bmc_float(k[1]);
    v = (double)bmc_float(k[5]) - d;
    c = h * bmc_float(k[3]);
    a = c + h * bmc_float(k[6]) - 2 * v;
    b = 3 * v - 2 * c - h * bmc_float(k[6]);
    v = ((a * p + b) * p + c) * p + d;
    if (!bmc_finite((float)v))
        return 0;
    out[0] = bmc_bits((float)v);
    return 1;
}
/* The RGB/alpha dispatches 72BC90/72BDE0 exclusively write the
   color child, not texture records. Skip only exact independent flags. */
static int bmc_color_only(u32 flags)
{
    return flags == 0x200u || flags == 0x400u || flags == 0x800u || flags == 0xe00u || flags == 0x1000u;
}
/* The 40-byte track header uses signed 16-bit material/stage indices for
   UV tracks. Only the 32-byte stock texture format is eligible. */
static int bmc_sample(BMCRead read, const u32* clip, const u32* tracks, u32 index, u32 stages, const u32* base, float t,
                      u32* out)
{
    u32 i, j, mask, stage, first, channels, kind, stride, claimed = 0;
    const u32 *tr, *keys;
    float lo, hi;
    if (!stages || stages > BMC_MAX_STAGES || !clip[3] || clip[3] > BMC_MAX_TRACKS || !(clip[0] & 0x10u) ||
        !bmc_inside(clip[0], bmc_float(clip[1]), bmc_float(clip[2]), t))
        return 0;
    bmc_copy(out, base, stages * 8u);
    for (i = 0; i < clip[3]; i++)
    {
        tr = tracks + i * 10u;
        mask = tr[0] & 0x01800000u;
        /* Independent RGB/alpha tracks need not block UV evaluation. They
           stay at the ordinary native value. Other channels still reject. */
        if (bmc_color_only(tr[0]))
            continue;
        kind = tr[1] & 0xe77u;
        if (!mask || (tr[0] & ~0x01800000u) || (kind != 2u && kind != 4u && kind != 16u && kind != 32u) ||
            (tr[2] & 0x80008000u))
            return 0;
        if ((tr[2] & 0xffffu) != index)
            continue;
        stage = tr[2] >> 16;
        if (stage >= stages)
            return 0;
        lo = bmc_float(tr[3]);
        hi = bmc_float(tr[4]);
        if (!bmc_inside(tr[1], lo, hi, t) || !bmc_inside(tr[1], bmc_float(tr[5]), bmc_float(tr[6]), t))
            return 0;
        first = mask == 0x01000000u ? 3u : 2u;
        channels = mask == 0x01800000u ? 2u : 1u;
        if (!tr[7] || tr[7] > BMC_MAX_KEYS || (kind == 2u && tr[7] < 2u) ||
            ((kind == 16u || kind == 32u) && channels != 1u))
            return 0;
        stride = kind == 16u ? 6u : kind == 32u ? 4u : channels + 1u;
        for (j = 0; j < channels; j++)
        {
            u32 bit = 1u << (stage * 2u + first + j - 2u);
            if (claimed & bit)
                return 0;
            claimed |= bit;
        }
        keys = read(tr[9], tr[7] * stride * 4u);
        if (!keys || !bmc_curve(keys, tr[7], channels, kind, t, out + stage * 8u + first))
            return 0;
        out[stage * 8u] &= ~0x40000000u;
    }
    return claimed != 0;
}
static void bmc_clear(BMCClock* h, BMCDraw* d)
{
    u32 i;
    for (i = 0; i < BMC_CLOCK_CAP; i++)
        h[i].frame = 0;
    for (i = 0; i < BMC_DRAW_CAP; i++)
        d[i].frame = 0;
}
static float bmc_step(BMCClock* h, u32 dest, u32 base, u32 clip, u32 root, u32 frame, float time)
{
    BMCClock* s = h + (((dest >> 4) ^ (dest >> 12)) & (BMC_CLOCK_CAP - 1u));
    float step = 0;
    if (!frame || !dest || !base || !clip || !root || !bmc_finite(time))
        return 0;
    if (s->frame == frame)
    {
        s->bad = 1;
        return 0;
    }
    if (s->frame && frame - s->frame == 1u && !s->bad && s->dest == dest && s->base == base && s->clip == clip &&
        s->root == root)
    {
        step = time - s->time;
        if (!(step > 0 && step <= 4.f))
            step = 0;
    }
    s->dest = dest;
    s->base = base;
    s->clip = clip;
    s->root = root;
    s->frame = frame;
    s->time = time;
    s->bad = 0;
    return step;
}
static BMCDraw* bmc_draw(BMCDraw* d, u32 source)
{
    return d + (((source >> 4) ^ (source >> 12)) & (BMC_DRAW_CAP - 1u));
}
static void bmc_invalidate(BMCDraw* d, u32 frame, u32 source)
{
    BMCDraw* s = bmc_draw(d, source);
    if (s->frame == frame)
        s->state = 0;
}
static void bmc_invalidate_owner(BMCDraw* d, u32 frame, u32 owner)
{
    u32 i;
    for (i = 0; i < BMC_DRAW_CAP; i++)
        if (d[i].frame == frame && d[i].owner == owner)
            d[i].state = 0;
}
static int bmc_publish(BMCDraw* d, u32 frame, u32 owner, u32 pair, u32 source, u32 count, u32 slots, const u32* base,
                       const u32 poses[BMC_SLOTS][BMC_WORDS])
{
    BMCDraw* s = bmc_draw(d, source);
    u32 i;
    if (!frame || !owner || !pair || !source || !count || count > BMC_MAX_STAGES || !slots || slots > BMC_SLOTS)
        return 0;
    if (s->frame == frame)
    {
        s->state = 0;
        return 0;
    }
    s->frame = frame;
    s->owner = owner;
    s->pair = pair;
    s->source = source;
    s->count = count;
    s->slots = slots;
    s->state = 1;
    s->model = 0;
    bmc_copy(s->baseline, base, count * 8u);
    for (i = 0; i < slots; i++)
        bmc_copy(s->pose[i], poses[i], count * 8u);
    return 1;
}
static int bmc_observe(BMCDraw* d, u32 frame, u32 pair, u32 source, u32 count, u32 model, const u32* base)
{
    BMCDraw* s = bmc_draw(d, source);
    if (s->frame != frame || !s->state)
        return 0;
    if (!model || s->pair != pair || s->source != source || s->count != count || (s->state == 2 && s->model != model) ||
        !bmc_eq(s->baseline, base, count * 8u))
    {
        s->state = 0;
        return 0;
    }
    s->model = model;
    s->state = 2;
    return 1;
}
static const u32* bmc_replay(BMCDraw* d, u32 frame, u32 pair, u32 source, u32 count, u32 model, u32 slot,
                             const u32* base)
{
    BMCDraw* s = bmc_draw(d, source);
    if (s->frame != frame || s->state != 2 || !slot || slot > s->slots)
        return 0;
    if (s->pair != pair || s->source != source || s->count != count || s->model != model ||
        !bmc_eq(s->baseline, base, count * 8u))
    {
        s->state = 0;
        return 0;
    }
    return s->pose[slot - 1];
}
