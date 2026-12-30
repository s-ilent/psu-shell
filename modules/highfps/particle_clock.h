/* Native update receipts: no draw-time pending-increment inference. */
#define BPC_CAP 256u
typedef struct
{
    u32 emitter, effect, descriptor, renderer, start, root;
} BPCKey;
typedef struct
{
    BPCKey key;
    u32 frame, before, pending, clock, valid, bad;
} BPCEntry;
static int bpc_same(const BPCKey* a, const BPCKey* b)
{
    return a->emitter == b->emitter && a->effect == b->effect && a->descriptor == b->descriptor &&
           a->renderer == b->renderer && a->start == b->start && a->root == b->root;
}
static BPCEntry* bpc_find(BPCEntry* h, u32 effect)
{
    return h + (((effect >> 4) ^ (effect >> 13)) & (BPC_CAP - 1u));
}
static void bpc_clear(BPCEntry* h)
{
    u32 i;
    for (i = 0; i < BPC_CAP; i++)
        h[i].frame = 0;
}
/* Begin invalidates any old receipt, including an ambiguous second update. */
static int bpc_begin(BPCEntry* h, const BPCKey* k, u32 frame, u32 clock, u32 pending)
{
    BPCEntry* e;
    if (!frame || !k->effect)
        return 0;
    e = bpc_find(h, k->effect);
    if (e->frame == frame)
    {
        e->bad = 1;
        e->valid = 0;
        return 0;
    }
    e->key = *k;
    e->frame = frame;
    e->valid = 0;
    e->bad = 0;
    e->before = clock;
    e->pending = pending;
    return k->emitter && k->descriptor && k->renderer && k->root && pending && pending <= 65536u &&
           clock <= 0x7fffffffu - pending;
}
static int bpc_finish(BPCEntry* h, const BPCKey* k, u32 frame, u32 clock, u32 remaining)
{
    BPCEntry* e = bpc_find(h, k->effect);
    if (e->frame != frame || e->bad || !bpc_same(&e->key, k) || !e->pending || e->pending > 65536u ||
        e->before > 0x7fffffffu - e->pending || remaining || clock != e->before + e->pending)
        return 0;
    e->clock = clock;
    e->valid = 1;
    return 1;
}
static u32 bpc_step(BPCEntry* h, const BPCKey* k, u32 frame, u32 clock)
{
    BPCEntry* e = bpc_find(h, k->effect);
    return e->frame == frame && e->valid && !e->bad && bpc_same(&e->key, k) && e->clock == clock ? e->pending : 0;
}
