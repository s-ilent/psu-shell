/* Texture-stage records are read by the stock NN texture-state builder.
   A direct-mapped cache deliberately loses colliding identities rather than
   walking an unbounded table in every draw. Only UV words may differ. */
#define B_UV_CACHE 512u
#define B_UV_WORDS 32u
#define B_UV_MAX_STAGES 4u
typedef struct
{
    u32 source, material, model, root, flags, count, type;
} BUVKey;
typedef struct
{
    BUVKey key;
    u32 frame, valid, bad;
    u32 prev[B_UV_WORDS], curr[B_UV_WORDS];
} BUVHistory;
static int buv_key(const BUVKey* a, const BUVKey* b)
{
    return a->source == b->source && a->material == b->material && a->model == b->model && a->root == b->root &&
           a->flags == b->flags && a->count == b->count && a->type == b->type;
}
static int buv_finite(float f)
{
    return f >= -100000.f && f <= 100000.f;
}
static int buv_compatible(const u32* a, const u32* b, u32 count, int same)
{
    u32 i;
    for (i = 0; i < count * 8u; i++)
        if ((same || (i % 8u != 2u && i % 8u != 3u)) && a[i] != b[i])
            return 0;
    return 1;
}
static void buv_copy(u32* a, const u32* b, u32 n)
{
    u32 i;
    for (i = 0; i < n; i++)
        ((volatile u32*)a)[i] = b[i];
}
static void buv_clear(BUVHistory* h)
{
    u32 i;
    for (i = 0; i < B_UV_CACHE; i++)
        h[i].frame = 0;
}
static BUVHistory* buv_lookup(BUVHistory* h, const BUVKey* k)
{
    return h + (((k->source >> 5) ^ (k->source >> 14) ^ (k->material >> 3) ^ (k->model >> 4)) & (B_UV_CACHE - 1u));
}
static int buv_valid(const BUVKey* k)
{
    return k->source && k->material && k->model && k->root && k->count && k->count <= B_UV_MAX_STAGES &&
           !(k->type & 0xf0u);
}
static int buv_observe(BUVHistory* h, const BUVKey* k, u32 frame, const u32* data)
{
    BUVHistory* s;
    u32 n;
    if (!frame || !buv_valid(k))
        return 0;
    s = buv_lookup(h, k);
    n = k->count * 8u;
    if (s->frame == frame)
    {
        if (!buv_key(&s->key, k) || !buv_compatible(s->curr, data, k->count, 1))
            s->bad = 1;
        return !s->bad;
    }
    s->valid = s->frame && frame - s->frame == 1u && !s->bad && buv_key(&s->key, k) &&
               buv_compatible(s->curr, data, k->count, 0);
    if (s->valid)
        buv_copy(s->prev, s->curr, n);
    buv_copy(s->curr, data, n);
    s->key = *k;
    s->frame = frame;
    s->bad = 0;
    return 1;
}
static int buv_predict(BUVHistory* h, const BUVKey* k, u32 frame, const u32* data, double phase, u32* out)
{
    BUVHistory* s;
    u32 i, j, changed = 0;
    if (!frame || !buv_valid(k) || !(phase > 0 && phase < 1))
        return 0;
    s = buv_lookup(h, k);
    if (s->frame != frame || !s->valid || s->bad || !buv_key(&s->key, k) || !buv_compatible(s->curr, data, k->count, 1))
        return 0;
    buv_copy(out, data, k->count * 8u);
    for (i = 0; i < k->count; i++)
    {
        /* Bit 30 is the native no-offset path. Do not alter that stage. */
        if (data[i * 8u] & 0x40000000u)
            continue;
        for (j = 2; j < 4; j++)
        {
            u32 idx = i * 8u + j;
            union
            {
                u32 u;
                float f;
            } a, b, p;
            double d;
            a.u = s->prev[idx];
            b.u = data[idx];
            if (!buv_finite(a.f) || !buv_finite(b.f))
                return 0;
            d = (double)b.f - a.f;
            if (d < -.25 || d > .25)
                return 0;
            p.f = (float)(b.f + phase * d);
            if (!buv_finite(p.f))
                return 0;
            out[idx] = p.u;
            changed += p.u != b.u;
        }
    }
    return changed != 0;
}
