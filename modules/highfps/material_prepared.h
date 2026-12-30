/* Callback-local material plan. Borrowed keys are immutable during the
   read-only observer; never retain this plan across native calls. */
typedef struct
{
    const u32 *keys, *track;
    u32 count, channels, kind, stride, stage, first;
} BMCPreparedTrack;
typedef struct
{
    u32 count, stages;
    const u32* clip;
    BMCPreparedTrack tracks[BMC_MAX_STAGES * 2u];
} BMCPrepared;
static int bmc_prepare_keys(const u32* keys, u32 n, u32 stride)
{
    u32 i, j;
    float lo = 0, hi;
    for (i = 0; i < n; i++)
    {
        hi = bmc_float(keys[i * stride]);
        if (!bmc_finite(hi) || (i && hi <= lo))
            return 0;
        lo = hi;
        for (j = 1; j < stride; j++)
            if (!bmc_finite(bmc_float(keys[i * stride + j])))
                return 0;
    }
    return 1;
}
static int bmc_prepare(BMCPrepared* p, BMCRead read, const u32* clip, const u32* tracks, u32 index, u32 stages)
{
    u32 i, j, mask, kind, stage, first, channels, stride, claimed = 0;
    const u32 *tr, *keys;
    BMCPreparedTrack* d;
    p->count = 0;
    p->stages = stages;
    p->clip = clip;
    if (!stages || stages > BMC_MAX_STAGES || !clip[3] || clip[3] > BMC_MAX_TRACKS || !(clip[0] & 0x10u))
        return 0;
    for (i = 0; i < clip[3]; i++)
    {
        tr = tracks + i * 10u;
        mask = tr[0] & 0x01800000u;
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
        if (!keys || !bmc_prepare_keys(keys, tr[7], stride))
            return 0;
        if (p->count >= BMC_MAX_STAGES * 2u)
            return 0;
        d = p->tracks + p->count++;
        d->keys = keys;
        d->track = tr;
        d->count = tr[7];
        d->channels = channels;
        d->kind = kind;
        d->stride = stride;
        d->stage = stage;
        d->first = first;
    }
    return claimed != 0;
}
static int bmc_prepared_curve(const BMCPreparedTrack* d, float t, u32* out)
{
    const u32* k = d->keys;
    u32 n = d->count, stride = d->stride, kind = d->kind, channels = d->channels, i, j, l = 1, r = n;
    float lo, hi;
    double p, h, v, a, b, c, z;
    if (!bmc_finite(t) || t < bmc_float(k[0]))
        return 0;
    if (t >= bmc_float(k[(n - 1u) * stride]))
    {
        if (kind == 2u)
            return 0;
        for (j = 0; j < channels; j++)
            out[j] = k[(n - 1u) * stride + j + 1u];
        return 1;
    }
    /* Upper bound: exact key times select the segment beginning at that key. */
    while (l < r)
    {
        i = l + (r - l) / 2u;
        if (t < bmc_float(k[i * stride]))
            r = i;
        else
            l = i + 1u;
    }
    k += (l - 1u) * stride;
    if (kind == 4u)
    {
        for (j = 0; j < channels; j++)
            out[j] = k[j + 1u];
        return 1;
    }
    if (kind == 16u)
        return bmc_bezier_segment(k, t, out);
    if (kind == 2u)
    {
        lo = bmc_float(k[0]);
        hi = bmc_float(k[stride]);
        p = ((double)t - lo) / ((double)hi - lo);
        for (j = 0; j < channels; j++)
        {
            v = (1 - p) * bmc_float(k[j + 1u]) + p * bmc_float(k[stride + j + 1u]);
            if (!bmc_finite((float)v))
                return 0;
            out[j] = bmc_bits((float)v);
        }
        return 1;
    }
    lo = bmc_float(k[0]);
    hi = bmc_float(k[4]);
    h = (double)hi - lo;
    p = ((double)t - lo) / h;
    z = bmc_float(k[1]);
    v = (double)bmc_float(k[5]) - z;
    c = h * bmc_float(k[3]);
    a = c + h * bmc_float(k[6]) - 2 * v;
    b = 3 * v - 2 * c - h * bmc_float(k[6]);
    v = ((a * p + b) * p + c) * p + z;
    if (!bmc_finite((float)v))
        return 0;
    out[0] = bmc_bits((float)v);
    return 1;
}
static int bmc_prepared_sample(const BMCPrepared* p, const u32* base, float t, u32* out)
{
    u32 i;
    const u32 *clip = p->clip, *tr;
    const BMCPreparedTrack* d;
    if (!p->count || !bmc_inside(clip[0], bmc_float(clip[1]), bmc_float(clip[2]), t))
        return 0;
    bmc_copy(out, base, p->stages * 8u);
    for (i = 0; i < p->count; i++)
    {
        d = p->tracks + i;
        tr = d->track;
        if (!bmc_inside(tr[1], bmc_float(tr[3]), bmc_float(tr[4]), t) ||
            !bmc_inside(tr[1], bmc_float(tr[5]), bmc_float(tr[6]), t))
            return 0;
        if (!bmc_prepared_curve(d, t, out + d->stage * 8u + d->first))
            return 0;
        out[d->stage * 8u] &= ~0x40000000u;
    }
    return 1;
}
