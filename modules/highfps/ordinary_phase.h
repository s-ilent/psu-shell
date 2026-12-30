/* Ordinary visual phase is not replay. Lease only the first native draw
   traversal; clear before draw B. No update, Present or timing ownership. */
typedef struct
{
    u32 frame, root, generation, rate, tick;
    double fraction;
} BOrdinaryPhase;
static void b_ord_clear(BOrdinaryPhase* p)
{
    p->frame = p->root = p->generation = p->rate = p->tick = 0;
    p->fraction = 0;
}
static int b_ord_begin(BOrdinaryPhase* p, u32 rate, u32 frame, u32 grid_frame, u32 root, u32 generation, u32 tick,
                       u32 observed_tick, int ready)
{
    b_ord_clear(p);
    if (!ready || tick != observed_tick || !frame || !grid_frame || frame - grid_frame != 1u || !root || !generation ||
        !b_cadence_fractional(rate))
        return 0;
    p->fraction = b_cadence_fraction(rate, frame, 0);
    if (!(p->fraction > 0 && p->fraction < 1))
    {
        b_ord_clear(p);
        return 0;
    }
    p->frame = frame;
    p->root = root;
    p->generation = generation;
    p->rate = rate;
    p->tick = tick;
    return 1;
}
static double b_ord_fraction(const BOrdinaryPhase* p, u32 rate, u32 frame, u32 root, u32 generation, u32 tick)
{
    return p->frame && p->frame == frame && p->root == root && p->generation == generation && p->rate == rate &&
                   p->tick == tick
               ? p->fraction
               : 0;
}
/* Current native queue record must be the same ordinary snapshot entry.
   The game may advance its frame index and per-pass flag normally. */
static int b_ord_lod_record(const BLodSnapshot* s, u32 owner, u32 child, u32 base, u32 index, u32 off, const u8* rec)
{
    const BLodArray* a;
    u32 j;
    if (s->state != 1 || !owner || s->owner != owner || index >= B_LOD_N || !rec || off % B_LOD_STRIDE)
        return 0;
    a = s->a + index;
    if (!child || !base || a->identity != child || a->base != base || a->count > B_LOD_MAX ||
        off / B_LOD_STRIDE >= a->count)
        return 0;
    for (j = 0; j < B_LOD_STRIDE; j++)
        if (!b_lod_mutable(j) && a->before[off + j] != rec[j])
            return 0;
    return 1;
}
