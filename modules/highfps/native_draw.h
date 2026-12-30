/* A native result is usable only within the ordinary frame that produced it,
   and only at a draw which observed the exact same baseline and identity. */
#define BN_DRAW_CAP 4u
#define BN_CLOCK_CAP 128u
#define BN_PHASE_CAP 3u
#define BN_WORDS (B_NATIVE_BONES * 16u)
typedef struct
{
    u32 owner, model, clip, frame, bad, continuous;
    float time;
    u32 hint;
} BNClock;
typedef struct
{
    u32 model, source, aux, route, group, root, n;
} BNDrawKey;
typedef struct
{
    u32 owner, model, source, n, slots, state;
    BNDrawKey key;
    u32 pad[3];
    u32 base[BN_WORDS], pose[BN_PHASE_CAP][BN_WORDS];
} BNDraw;
static int bn_words_equal(const u32* a, const u32* b, u32 n)
{
    u32 i;
    for (i = 0; i < n; i++)
        if (a[i] != b[i])
            return 0;
    return 1;
}
static void bn_words_copy(u32* a, const u32* b, u32 n)
{
    u32 i;
    for (i = 0; i < n; i++)
        ((volatile u32*)a)[i] = b[i];
}
static int bn_key_equal(const BNDrawKey* a, const BNDrawKey* b)
{
    return a->model == b->model && a->source == b->source && a->aux == b->aux && a->route == b->route &&
           a->group == b->group && a->root == b->root && a->n == b->n;
}
static void bn_invalidate_owner(BNDraw* d, u32 count, u32 owner)
{
    u32 i;
    for (i = 0; i < count; i++)
        if (d[i].owner == owner)
            d[i].state = 0;
}
static void bn_invalidate_source(BNDraw* d, u32 count, u32 source)
{
    u32 i;
    for (i = 0; i < count; i++)
        if (d[i].source == source)
            d[i].state = 0;
}
/* Only the empirically observed half-unit clock step is eligible. A second
   different sample of the same motion unit in a tick invalidates its poses. */
static u32 bn_clock_bucket(u32 owner)
{
    u32 x = owner ^ (owner >> 11);
    x *= 0x7feb352du;
    return (x ^ (x >> 16)) & (BN_CLOCK_CAP - 1u);
}
static int bn_clock_step(BNClock* h, u32 owner, u32 model, u32 clip, u32 frame, float time)
{
    u32 i, bucket, index;
    BNClock *s = 0, *free_slot = 0;
    int ok;
    if (!owner || !model || !clip || !frame || !(time >= -1e7f && time <= 1e7f))
        return -1;
    bucket = bn_clock_bucket(owner);
    index = h[bucket].hint;
    if (index && index <= BN_CLOCK_CAP && h[index - 1u].frame && h[index - 1u].owner == owner)
        s = h + index - 1u;
    if (!s)
        for (i = 0; i < BN_CLOCK_CAP; i++)
        {
            if (h[i].frame && h[i].owner == owner)
            {
                s = h + i;
                break;
            }
            if (!free_slot && (!h[i].frame || frame - h[i].frame > 1u))
                free_slot = h + i;
        }
    if (!s)
    {
        s = free_slot;
        if (!s)
            return -1;
        s->frame = 0;
    }
    h[bucket].hint = (u32)(s - h) + 1u;
    if (s->frame == frame)
    {
        if (s->model != model || s->clip != clip || s->time != time)
            s->bad = 1;
        return s->bad ? -1 : 0;
    }
    ok = s->frame && frame - s->frame == 1u && !s->bad && s->model == model && s->clip == clip && time - s->time == .5f;
    s->owner = owner;
    s->model = model;
    s->clip = clip;
    s->frame = frame;
    s->time = time;
    s->bad = 0;
    s->continuous = ok;
    return ok;
}
static void bn_clock_clear(BNClock* h)
{
    u32 i;
    for (i = 0; i < BN_CLOCK_CAP; i++)
    {
        h[i].frame = 0;
        h[i].hint = 0;
    }
}
static int bn_draw_publish(BNDraw* d, u32* count, u32 owner, u32 model, u32 source, u32 n, u32 slots, const u32* base,
                           const u32 poses[BN_PHASE_CAP][BN_WORDS])
{
    u32 i;
    BNDraw* s;
    if (!owner || !model || !source || !n || n > B_NATIVE_BONES || !slots || slots > BN_PHASE_CAP)
        return 0;
    /* Even a numerically identical second producer is ambiguous. */
    for (i = 0; i < *count; i++)
        if (d[i].source == source)
        {
            d[i].state = 0;
            return 0;
        }
    if (*count >= BN_DRAW_CAP)
        return 0;
    s = d + (*count)++;
    s->owner = owner;
    s->model = model;
    s->source = source;
    s->n = n;
    s->slots = slots;
    s->state = 1;
    bn_words_copy(s->base, base, n * 16u);
    for (i = 0; i < slots; i++)
        bn_words_copy(s->pose[i], poses[i], n * 16u);
    return 1;
}
static int bn_draw_observe(BNDraw* d, u32 count, const BNDrawKey* key, const u32* base)
{
    u32 i;
    for (i = 0; i < count; i++)
        if (d[i].source == key->source)
        {
            BNDraw* s = d + i;
            if (!s->state)
                return 0;
            if (s->model != key->model || s->n != key->n || !bn_words_equal(s->base, base, s->n * 16u) ||
                (s->state == 2 && !bn_key_equal(&s->key, key)))
            {
                s->state = 0;
                return 0;
            }
            s->key = *key;
            s->state = 2;
            return 1;
        }
    return 0;
}
static const u32* bn_draw_replay(BNDraw* d, u32 count, const BNDrawKey* key, const u32* base, u32 slot)
{
    u32 i;
    for (i = 0; i < count; i++)
        if (d[i].source == key->source)
        {
            BNDraw* s = d + i;
            if (s->state != 2 || !slot || slot > s->slots)
                return 0;
            if (!bn_key_equal(&s->key, key) || !bn_words_equal(s->base, base, s->n * 16u))
            {
                s->state = 0;
                return 0;
            }
            return s->pose[slot - 1];
        }
    return 0;
}
