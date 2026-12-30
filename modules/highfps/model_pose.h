/* Render-only direct NN model palette history. Identity is the source pointer,
   model resource, auxiliary argument, route, group and field root. No native
   state is written. Repeated differing samples poison that key for the frame. */
#define B_MODEL_SLOTS 128u
#define B_MODEL_BONES 256u
#define B_MODEL_WORDS (B_MODEL_BONES * 16u)
typedef struct
{
    u32 model, source, aux, route, group, root, n;
} BModelKey;
typedef struct
{
    BModelKey key;
    u32 frame, prev_frame, bad, prev_valid, prepared;
    u32 hints[4];
    unsigned char moving[B_MODEL_BONES];
    float prev[B_MODEL_WORDS], curr[B_MODEL_WORDS], scratch[B_MODEL_WORDS];
} BModelHistory;
static int bm_key_equal(const BModelKey* a, const BModelKey* b)
{
    return a->model == b->model && a->source == b->source && a->aux == b->aux && a->route == b->route &&
           a->group == b->group && a->root == b->root && a->n == b->n;
}
static int bm_same(const float* a, const float* b, u32 n)
{
    u32 i;
    for (i = 0; i < n; i++)
        if (a[i] != b[i])
            return 0;
    return 1;
}
static void bm_copy(volatile float* a, const volatile float* b, u32 n)
{
    u32 i;
    for (i = 0; i < n; i++)
        a[i] = b[i];
}
/* Phase-dependent math still executes for every presentation. Inputs are
   private, immutable history snapshots, not borrowed native pointers. */
static int bm_predict_basis(const double a[3][3], const double b[3][3], const double d[3], const float* curr,
                            float* out, double phase)
{
    double c[3][3], dot;
    int i, j;
    for (i = 0; i < 2; i++)
        for (j = 0; j < 3; j++)
            c[i][j] = b[i][j] + phase * (b[i][j] - a[i][j]);
    if (!bca_normalize(c[0]))
        return 0;
    dot = bca_dot(c[0], c[1]);
    for (j = 0; j < 3; j++)
        c[1][j] -= dot * c[0][j];
    if (!bca_normalize(c[1]))
        return 0;
    c[2][0] = c[0][1] * c[1][2] - c[0][2] * c[1][1];
    c[2][1] = c[0][2] * c[1][0] - c[0][0] * c[1][2];
    c[2][2] = c[0][0] * c[1][1] - c[0][1] * c[1][0];
    for (i = 0; i < 16; i++)
        out[i] = 0;
    for (i = 0; i < 3; i++)
    {
        for (j = 0; j < 3; j++)
            out[4 * i + j] = (float)c[i][j];
        out[12 + i] = (float)(curr[12 + i] + phase * d[i]);
    }
    out[15] = 1;
    return 1;
}
static int bm_predict_matrix_at(const float* prev, const float* curr, float* out, double phase)
{
    double a[3][3], b[3][3], p[3], q[3], d[3], trace = 0;
    int i;
    if (!(phase > 0 && phase < 1) || !bca_decode(prev, a, p) || !bca_decode(curr, b, q))
        return 0;
    for (i = 0; i < 3; i++)
    {
        d[i] = (double)curr[12 + i] - prev[12 + i];
        trace += bca_dot(a[i], b[i]);
    }
    /* Provisional discontinuity guards: 5 world units, 15 degrees per tick. */
    if (bca_dot(d, d) > 25 || trace < 2.931851653)
        return 0;
    return bm_predict_basis(a, b, d, curr, out, phase);
}
static int bm_predict_validated_at(const float* prev, const float* curr, float* out, double phase)
{
    double a[3][3], b[3][3], d[3];
    int i, j;
    if (!(phase > 0 && phase < 1))
        return 0;
    for (i = 0; i < 2; i++)
        for (j = 0; j < 3; j++)
        {
            a[i][j] = prev[4 * i + j];
            b[i][j] = curr[4 * i + j];
        }
    for (i = 0; i < 3; i++)
        d[i] = (double)curr[12 + i] - prev[12 + i];
    return bm_predict_basis(a, b, d, curr, out, phase);
}
/* Non-owning four-way lookup hints. A hit must still match the full key
   and a live history slot. Misses retain the original first-free/old-slot
   policy; collisions never evict history. Hints belong to this table. */
static u32 bm_hint_bucket(const BModelKey* k)
{
    u32 x = k->source ^ (k->model >> 3) ^ (k->aux >> 7) ^ k->route ^ (k->group << 16) ^ (k->root >> 4) ^ k->n;
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    return x & (B_MODEL_SLOTS - 1u);
}
static void bm_hint_put(volatile u32* hints, u32 index)
{
    u32 i;
    for (i = 0; i < 3u && hints[i] != index; i++)
    {
    }
    for (; i > 0; i--)
        hints[i] = hints[i - 1u];
    hints[0] = index;
}
static void bm_clear(BModelHistory* h)
{
    u32 i, j;
    for (i = 0; i < B_MODEL_SLOTS; i++)
    {
        h[i].frame = 0;
        for (j = 0; j < 4u; j++)
            h[i].hints[j] = 0;
    }
}
static BModelHistory* bm_find(BModelHistory* h, const BModelKey* k, u32 frame, int create)
{
    u32 i, index, *hints;
    BModelHistory* free_slot = 0;
    if (!frame || !k->model || !k->source || !k->root || !k->n || k->n > B_MODEL_BONES)
        return 0;
    hints = h[bm_hint_bucket(k)].hints;
    for (i = 0; i < 4u; i++)
    {
        index = hints[i];
        if (index && index <= B_MODEL_SLOTS && h[index - 1u].frame && bm_key_equal(&h[index - 1u].key, k))
        {
            bm_hint_put(hints, index);
            return h + index - 1u;
        }
    }
    for (i = 0; i < B_MODEL_SLOTS; i++)
    {
        if (h[i].frame && bm_key_equal(&h[i].key, k))
        {
            bm_hint_put(hints, i + 1u);
            return h + i;
        }
        if (!free_slot && (!h[i].frame || frame - h[i].frame > 1u))
            free_slot = h + i;
    }
    if (!create || !free_slot)
        return 0;
    free_slot->key = *k;
    free_slot->frame = 0;
    free_slot->prev_valid = 0;
    free_slot->bad = 0;
    bm_hint_put(hints, (u32)(free_slot - h) + 1u);
    return free_slot;
}
static int bm_observe(BModelHistory* h, const BModelKey* k, u32 frame, const float* m)
{
    BModelHistory* s = bm_find(h, k, frame, 1);
    u32 n = k->n * 16u;
    if (!s)
        return 0;
    if (s->frame == frame)
    {
        if (!bm_same(s->curr, m, n))
            s->bad = 1;
        return !s->bad;
    }
    s->prev_valid = s->frame && frame - s->frame == 1u && !s->bad;
    s->prev_frame = s->frame;
    if (s->prev_valid)
        bm_copy(s->prev, s->curr, n);
    bm_copy(s->curr, m, n);
    s->frame = frame;
    s->bad = 0;
    s->prepared = 0;
    return 1;
}
static float* bm_replay_at(BModelHistory* h, const BModelKey* k, u32 frame, const float* m, double phase)
{
    BModelHistory* s = bm_find(h, k, frame, 0);
    u32 i;
    if (!s || s->frame != frame || !s->prev_valid || s->bad || frame - s->prev_frame != 1u ||
        !bm_same(s->curr, m, k->n * 16u))
        return 0;
    /* Reuse phase-independent admission only after every bone succeeded.
       A phase-specific failure must not poison the next phase. Always recheck
       the live source above; observation resets preparation on each new tick. */
    for (i = 0; i < k->n; i++)
    {
        const float *prev = s->prev + 16 * i, *curr = s->curr + 16 * i;
        float* out = s->scratch + 16 * i;
        if (!s->prepared)
        {
            s->moving[i] = !bm_same(prev, curr, 16);
            if (!s->moving[i])
            {
                double r[3][3], p[3];
                if (!bca_decode(curr, r, p))
                    return 0;
            }
            else if (!bm_predict_matrix_at(prev, curr, out, phase))
                return 0;
        }
        else if (s->moving[i] && !bm_predict_validated_at(prev, curr, out, phase))
            return 0;
        if (!s->moving[i])
            bm_copy(out, curr, 16);
    }
    s->prepared = 1;
    return s->scratch;
}

static float* bm_replay(BModelHistory* h, const BModelKey* k, u32 frame, const float* m)
{
    return bm_replay_at(h, k, frame, m, .5);
}
