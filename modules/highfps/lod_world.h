/* Actor-owned position history, not recycled draw-array slot history. */
#define LW_HIST 256u
typedef struct
{
    u32 actor, vtable, model, root;
} LWKey;
typedef struct
{
    LWKey key;
    u32 frame, valid, bad;
    float prev[3], curr[3];
    u32 hint;
} LWHistory;
typedef struct
{
    u32 frame, child, base, hist;
    u8 record[B_LOD_STRIDE];
} LWBinding;
static int lw_same_key(const LWKey* a, const LWKey* b)
{
    return a->actor == b->actor && a->vtable == b->vtable && a->model == b->model && a->root == b->root;
}
static int lw_finite(float x)
{
    return x >= -1e7f && x <= 1e7f;
}
static void lw_clear(LWHistory* h)
{
    u32 i;
    for (i = 0; i < LW_HIST; i++)
    {
        h[i].frame = 0;
        h[i].hint = 0;
    }
}
static u32 lw_bucket(u32 actor)
{
    u32 x = actor ^ (actor >> 11);
    x *= 0x7feb352du;
    return (x ^ (x >> 16)) & (LW_HIST - 1u);
}
static u32 lw_observe(LWHistory* h, const LWKey* k, u32 frame, const float* pos)
{
    u32 i, j = LW_HIST, free_slot = LW_HIST, bucket, index;
    LWHistory* s;
    if (!frame || !k->actor || !k->vtable || !k->root)
        return LW_HIST;
    bucket = lw_bucket(k->actor);
    index = h[bucket].hint;
    if (index && index <= LW_HIST && h[index - 1u].frame && h[index - 1u].key.actor == k->actor)
        j = index - 1u;
    if (j == LW_HIST)
        for (i = 0; i < LW_HIST; i++)
        {
            if (h[i].frame && h[i].key.actor == k->actor)
            {
                j = i;
                break;
            }
            if (free_slot == LW_HIST && (!h[i].frame || frame - h[i].frame > 1u))
                free_slot = i;
        }
    if (j == LW_HIST)
        j = free_slot;
    if (j == LW_HIST)
        return j;
    s = h + j;
    h[bucket].hint = j + 1u;
    if (s->frame == frame)
    {
        s->bad = 1;
        return LW_HIST;
    }
    for (i = 0; i < 3; i++)
        if (!lw_finite(pos[i]))
        {
            s->frame = 0;
            return LW_HIST;
        }
    s->valid = s->frame && frame - s->frame == 1u && !s->bad && lw_same_key(&s->key, k);
    for (i = 0; i < 3; i++)
    {
        s->prev[i] = s->curr[i];
        s->curr[i] = pos[i];
    }
    s->key = *k;
    s->frame = frame;
    s->bad = 0;
    return j;
}
static int lw_bind(LWBinding* b, u32 frame, u32 child, u32 base, u32 hist, const u8* rec)
{
    u32 i;
    if (hist >= LW_HIST || !child || !base || !frame)
        return 0;
    if (b->frame == frame)
    {
        b->hist = LW_HIST;
        return 0;
    }
    b->frame = frame;
    b->child = child;
    b->base = base;
    b->hist = hist;
    for (i = 0; i < B_LOD_STRIDE; i++)
        b->record[i] = rec[i];
    return 1;
}
/* Only translation changes. Nonuniform scales and basis are preserved.
   Require the actual borrowed world matrix to use the recorded actor
   position; reject alternate coordinate spaces instead of guessing. */
static int lw_predict(const LWHistory* h, const LWBinding* b, u32 frame, u32 child, u32 base, u32 root, const u8* rec,
                      const float* world, double phase, float* out)
{
    const LWHistory* s;
    u32 i;
    double len = 0, d[3];
    if (b->frame != frame || b->child != child || b->base != base || b->hist >= LW_HIST || !(phase > 0 && phase < 1))
        return 0;
    s = h + b->hist;
    if (s->frame != frame || !s->valid || s->bad || s->key.root != root)
        return 0;
    if (!b_lod_equal_records(rec, b->record, 1, 1))
        return 0;
    for (i = 0; i < 16; i++)
        if (!lw_finite(world[i]))
            return 0;
    if (world[3] != 0 || world[7] != 0 || world[11] != 0 || world[15] != 1)
        return 0;
    for (i = 0; i < 3; i++)
    {
        /* Read via the byte representation, preserving strict aliasing. */
        union
        {
            float f;
            u8 b[4];
        } p;
        u32 j;
        for (j = 0; j < 4; j++)
            p.b[j] = rec[0x30 + 4 * i + j];
        if (p.f != s->curr[i] || world[12 + i] != p.f)
            return 0;
        d[i] = (double)s->curr[i] - s->prev[i];
        len += d[i] * d[i];
    }
    if (!(len > 0 && len <= 25))
        return 0;
    for (i = 0; i < 16; i++)
        out[i] = world[i];
    for (i = 0; i < 3; i++)
    {
        out[12 + i] = (float)(world[12 + i] + phase * d[i]);
        if (!lw_finite(out[12 + i]))
            return 0;
    }
    return 1;
}
