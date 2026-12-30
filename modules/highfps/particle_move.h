/* Conservative coherent translation of final XYZ/color[/UV] particle batches.
   No inference of individual particle identities from array ordinals. */
#define BPM_CAP 128u
#define BPM_MAX 128u
#define BPM_WORDS (BPM_MAX * 6u)
typedef struct
{
    BPAKey effect;
    u32 renderer, source, count, start, step, stride;
} BPMKey;
typedef struct
{
    BPMKey key;
    u32 frame, clock, bad, valid;
    double delta[3];
    u32 curr[BPM_WORDS];
} BPMEntry;
static int bpm_key(const BPMKey* a, const BPMKey* b)
{
    return bpa_key(&a->effect, &b->effect) && a->renderer == b->renderer && a->source == b->source &&
           a->count == b->count && a->start == b->start && a->step == b->step && a->stride == b->stride;
}
static int bpm_same(const u32* a, const u32* b, u32 n)
{
    u32 i;
    for (i = 0; i < n; i++)
        if (a[i] != b[i])
            return 0;
    return 1;
}
static void bpm_copy(u32* a, const u32* b, u32 n)
{
    u32 i;
    for (i = 0; i < n; i++)
        ((volatile u32*)a)[i] = b[i];
}
static int bpm_finite(float f)
{
    return f >= -100000.f && f <= 100000.f;
}
static float bpm_float(u32 v)
{
    union
    {
        u32 u;
        float f;
    } x;
    x.u = v;
    return x.f;
}
static u32 bpm_bits(float v)
{
    union
    {
        u32 u;
        float f;
    } x;
    x.f = v;
    return x.u;
}
static int bpm_valid(const BPMKey* k)
{
    return k->effect.emitter && k->effect.effect && k->effect.descriptor && k->effect.root && k->renderer &&
           k->source && k->count >= 2u && k->count <= BPM_MAX && k->step && k->step <= 65536u &&
           (k->stride == 4u || k->stride == 6u);
}
static BPMEntry* bpm_find(BPMEntry* h, const BPMKey* k)
{
    return h + (((k->source >> 4) ^ (k->effect.effect >> 5) ^ k->effect.site ^ (k->effect.pass << 4)) & (BPM_CAP - 1u));
}
static void bpm_clear(BPMEntry* h)
{
    u32 i;
    for (i = 0; i < BPM_CAP; i++)
        h[i].frame = 0;
}
/* Require all vertices to share one displacement, including unchanged color and UVs.
   A change of shape, order, count, clock step or renderer is not supported. */
static int bpm_delta(const u32* a, const u32* b, u32 count, u32 stride, double* d)
{
    u32 i, j;
    double len = 0, v;
    for (j = 0; j < 3; j++)
    {
        if (!bpm_finite(bpm_float(a[j])) || !bpm_finite(bpm_float(b[j])))
            return 0;
        d[j] = (double)bpm_float(b[j]) - bpm_float(a[j]);
        len += d[j] * d[j];
    }
    if (!(len > 1e-12 && len <= 25.0))
        return 0;
    for (i = 0; i < count; i++)
    {
        for (j = 3; j < stride; j++)
            if (a[stride * i + j] != b[stride * i + j])
                return 0;
        for (j = 0; j < 3; j++)
        {
            float p = bpm_float(a[stride * i + j]), q = bpm_float(b[stride * i + j]);
            if (!bpm_finite(p) || !bpm_finite(q))
                return 0;
            v = (double)q - p - d[j];
            if (v < -.0005 || v > .0005)
                return 0;
        }
    }
    return 1;
}
static int bpm_observe(BPMEntry* h, const BPMKey* k, u32 frame, u32 clock, const u32* data)
{
    BPMEntry* s;
    u32 n;
    if (!frame || !bpm_valid(k) || clock > 0x7fffffffu)
        return 0;
    s = bpm_find(h, k);
    n = k->count * k->stride;
    if (s->frame == frame)
    {
        s->bad = 1;
        return 0;
    }
    s->valid = s->frame && frame - s->frame == 1u && !s->bad && bpm_key(&s->key, k) && clock > s->clock &&
               clock - s->clock == k->step && bpm_delta(s->curr, data, k->count, k->stride, s->delta);
    bpm_copy(s->curr, data, n);
    s->key = *k;
    s->frame = frame;
    s->clock = clock;
    s->bad = 0;
    return s->valid;
}
static int bpm_predict(BPMEntry* h, const BPMKey* k, u32 frame, u32 clock, const u32* data, double phase, u32* out)
{
    BPMEntry* s;
    u32 i, j;
    float v;
    if (!frame || !bpm_valid(k) || !(phase > 0 && phase < 1))
        return 0;
    s = bpm_find(h, k);
    if (s->frame != frame || !s->valid || s->bad || !bpm_key(&s->key, k) || s->clock != clock ||
        !bpm_same(s->curr, data, k->count * k->stride))
        return 0;
    /* The live adapter supplies a private scratch buffer. Write each XYZ
       once and copy only the untouched payload; failed output is not used.
       Keep the original floating-point expression for each component. */
    for (i = 0; i < k->count; i++)
    {
        const u32* src = data + i * k->stride;
        u32* dst = out + i * k->stride;
        for (j = 0; j < 3; j++)
        {
            v = (float)(bpm_float(src[j]) + phase * s->delta[j]);
            if (!bpm_finite(v))
                return 0;
            dst[j] = bpm_bits(v);
        }
        for (j = 3; j < k->stride; j++)
            dst[j] = src[j];
    }
    return 1;
}
