/* Same-tick particle draw provenance. Read-only; no middleware callbacks. */
#define BPA_CAP 512u
#define BPA_WORDS 5u
typedef struct
{
    u32 emitter, effect, attachment, descriptor, site, pass, root;
} BPAKey;
typedef struct
{
    BPAKey key;
    u32 frame, bad, state[BPA_WORDS];
} BPAEntry;
typedef struct
{
    u32 ordinary, extra, matched, changed, unknown;
} BPAStats;
static int bpa_key(const BPAKey* a, const BPAKey* b)
{
    return a->emitter == b->emitter && a->effect == b->effect && a->attachment == b->attachment &&
           a->descriptor == b->descriptor && a->site == b->site && a->pass == b->pass && a->root == b->root;
}
static int bpa_state(const u32* a, const u32* b)
{
    u32 i;
    for (i = 0; i < BPA_WORDS; i++)
        if (a[i] != b[i])
            return 0;
    return 1;
}
static void bpa_clear(BPAEntry* h)
{
    u32 i;
    for (i = 0; i < BPA_CAP; i++)
        h[i].frame = 0;
}
static void bpa_observe(BPAEntry* h, BPAStats* s, const BPAKey* k, u32 frame, int replay, const u32* state)
{
    BPAEntry* e;
    u32 i;
    if (replay)
        ++s->extra;
    else
        ++s->ordinary;
    if (!frame || !k->emitter || !k->effect || !k->descriptor || !k->root || k->pass > 1 || !state)
    {
        ++s->unknown;
        return;
    }
    e = h + (((k->emitter >> 4) ^ (k->effect >> 6) ^ k->site ^ (k->pass << 5)) & (BPA_CAP - 1));
    if (replay)
    {
        if (e->frame != frame || e->bad || !bpa_key(&e->key, k))
        {
            ++s->unknown;
            return;
        }
        ++s->matched;
        if (!bpa_state(e->state, state))
            ++s->changed;
        return;
    }
    if (e->frame == frame)
    {
        if (!bpa_key(&e->key, k) || !bpa_state(e->state, state))
        {
            e->bad = 1;
            ++s->unknown;
        }
        return;
    }
    e->frame = frame;
    e->bad = 0;
    e->key = *k;
    for (i = 0; i < BPA_WORDS; i++)
        e->state[i] = state[i];
}
