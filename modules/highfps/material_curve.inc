/* Included after b_pose_readable. No calls to the native evaluator here. */
#include "material_prepared.h"
static const u32* bmc_read(u32 a, u32 n)
{
    return !(a & 3u) && b_pose_readable(a, n) ? (const u32*)a : 0;
}
/* Cache only graph reads in this callback; the native evaluator has already
   returned. Curve key validation retains its independent read callback. */
static const u32* bmc_read_graph(BReadScope* scope, u32 a, u32 n)
{
    return !(a & 3u) && b_pose_scoped(scope, a, n) ? (const u32*)a : 0;
}
static void bmc_after(const u32* args)
{
    u32 dest = args[0], base = args[1], clipaddr = args[2], i, j, count, slots, pair, source, n, slot;
    float time = bmc_float(args[3]), step;
    const u32 *dh, *bh, *dp, *bp, *dm, *bm, *dtex, *btex, *clip, *tracks;
    u32 expected[BMC_WORDS], poses[BMC_SLOTS][BMC_WORDS];
    BMCPrepared plan;
    if (!b_config_material || !b_armed || b_failed)
        return;
    BReadScope graph;
    b_read_begin(&graph);
    bmc_invalidate_owner(bmc_draws, b_frame, dest);
    dh = bmc_read_graph(&graph, dest, 68);
    if (!dh || !dh[4] || dh[4] > BMC_MAX_MATERIALS)
    { /* Unknown producer may alias an existing result. */
        for (i = 0; i < BMC_DRAW_CAP; i++)
            bmc_draws[i].state = 0;
        return;
    }
    count = dh[4];
    dp = bmc_read_graph(&graph, dh[5], count * 8u);
    if (!dp)
    {
        for (i = 0; i < BMC_DRAW_CAP; i++)
            bmc_draws[i].state = 0;
        return;
    }
    /* Invalidate any same-frame result on every observed overwrite, even an
       unsupported clip or a replay-side native evaluator. */
    for (i = 0; i < count; i++)
    {
        dm = bmc_read_graph(&graph, dp[2 * i + 1], 32);
        if (!dm)
        {
            for (j = 0; j < BMC_DRAW_CAP; j++)
                bmc_draws[j].state = 0;
            return;
        }
        bmc_invalidate(bmc_draws, b_frame, dm[4]);
    }
    if (b_active)
        return;
    step = bmc_step(bmc_clocks, dest, base, clipaddr, b_root, b_frame, time);
    if (!(step > 0) || bmc_attempts >= 2u)
        return;
    ++bmc_attempts;
    bh = bmc_read_graph(&graph, base, 68);
    clip = bmc_read_graph(&graph, clipaddr, 20);
    if (!bh || !clip || dest == base || bh[4] != count || !clip[3] || clip[3] > BMC_MAX_TRACKS)
        return;
    bp = bmc_read_graph(&graph, bh[5], count * 8u);
    tracks = bmc_read_graph(&graph, clip[4], clip[3] * 40u);
    if (!bp || !tracks)
        return;
    /* Native dispatcher walks material indices in ascending order. */
    for (i = 0, j = 0; i < clip[3]; i++)
    {
        const u32* tr = tracks + i * 10u;
        u32 idx = bmc_color_only(tr[0]) ? tr[2] : tr[2] & 0xffffu;
        if (idx >= count || idx < j)
            return;
        j = idx;
    }
    slots = b_visual_slots(b_config_rate, b_frame);
    if (!slots || slots > BMC_SLOTS)
        return;
    for (i = 0; i < count; i++)
    {
        n = dp[2 * i];
        if (n != bp[2 * i] || !n || n > BMC_MAX_STAGES)
            continue;
        dm = bmc_read_graph(&graph, dp[2 * i + 1], 32);
        bm = bmc_read_graph(&graph, bp[2 * i + 1], 32);
        if (!dm || !bm || dm == bm)
            continue;
        source = dm[4];
        dtex = bmc_read_graph(&graph, source, n * 32u);
        btex = bmc_read_graph(&graph, bm[4], n * 32u);
        if (!dtex || !btex || dtex == btex)
            continue;
        /* Reject overlapping mutable source and baseline storage. */
        if (source < bm[4] + n * 32u && bm[4] < source + n * 32u)
            continue;
        if (!bmc_inside(clip[0], bmc_float(clip[1]), bmc_float(clip[2]), time) ||
            !bmc_prepare(&plan, bmc_read, clip, tracks, i, n) || !bmc_prepared_sample(&plan, btex, time, expected))
            continue;
        if (!bmc_eq(expected, dtex, n * 8u))
        {
            ++bmc_mismatch;
            continue;
        }
        for (slot = 0; slot < slots; slot++)
        {
            float next = time + (float)(step * b_visual_fraction(b_config_rate, b_frame, slot + 1));
            if (!(next > time) || !bmc_prepared_sample(&plan, btex, next, poses[slot]) ||
                !buv_compatible(expected, poses[slot], n, 0))
                break;
        }
        /* A failed appended ordinary sample must not discard the
           existing replay samples. Never publish partial replay slots. */
        if (!slot || (slot != slots && slot != b_cadence_slots(b_config_rate, b_frame)))
            continue;
        pair = dh[5] + i * 8u;
        if (bmc_publish(bmc_draws, b_frame, dest, pair, source, n, slot, expected, poses))
            ++bmc_verified;
    }
}
