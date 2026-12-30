/* Scope private colour quads to one native scene renderer call. The native
   785650 consumer copies the borrowed source synchronously into its own
   CPU/locked-VB storage. Keep a separate scratch quad for each invocation. */
static u32 bcsv_depth, bcsv_enabled;
static unsigned bcsv_scratch[20];
static void bcsv_frame(void)
{
    bcsv_depth = bcsv_enabled = 0;
}
static int bcsv_enter(void)
{
    bcsv_enabled = 0;
    bcsh_stage.count = 0;
    return ++bcsv_depth == 1;
}
static void bcsv_leave(void)
{
    bcsv_enabled = 0;
    bcsh_stage.count = 0;
    if (bcsv_depth)
        --bcsv_depth;
}
static int bcsv_renderer(void)
{
    return B_U32(0xa715b4u) == 0xa715f0u && B_U32(0xa715f0u) == 0x85a8dcu && B_U32(0x85a8f0u) == 0x785650u &&
           B_U32(0x85a8fcu) == 0x785650u;
}
static void bcsv_vertex(u32 id, const u32* saved)
{
    u32 cast, index, stride, source = saved[6], i, table, bytes, offset;
    const BCSHNode* n;
    const BCSGeometry* g;
    BCSDerived live;
    if (!bcsv_enabled || bcsv_depth != 1 || !b_armed || b_failed || !bcsh_stage.count || bcsh_stage.frame != b_frame ||
        bcsh_stage.generation != render_generation || bcs_receipts.root != B_U32(PSU_B_ROOT) ||
        B_U32(PSU_B_TICK) - bcs_receipts.tick != (u32)(b_active != 0))
        return;
    if (!bcsv_renderer() || saved[7] != 0xa715f0u || saved[5] != 0x85a8dcu)
        goto reject;
    if (id == 88 || id == 89)
    {
        cast = saved[1];
        index = 0;
        stride = id == 88 ? 20 : 12;
    }
    else
    {
        cast = saved[0];
        index = saved[2];
        stride = id == 90 ? 20 : 12;
        if (index >= BCSD_QUADS_MAX || saved[1] != index * 80u)
            goto reject;
    }
    if (B_U32(0x9affd0u) != (stride == 12 ? 1u : 2u))
        goto reject;
    for (i = 0; i < bcsh_stage.count; i++)
        if (bcsh_stage.node[i].cast == cast)
            break;
    if (i == bcsh_stage.count || !b_pose_readable(cast, 0x140))
        goto reject;
    n = bcsh_input + i;
    g = &bcsh_stage.node[i].geom;
    bcsh_read_derived(cast, &live);
    if (n->cast != cast || !bcsd_derived_equal(&live, &n->geom.native) || B_U32(cast + 0x84) != g->count ||
        B_U32(cast + 0x8c) != (u32)n->geom.draw || index >= g->count)
        goto reject;
    table = B_U32(cast + 0x90);
    if ((table ? 20u : 12u) != g->stride)
        goto reject;
    if (id <= 89)
    {
        if (g->count != 1 || stride != g->stride)
            goto reject;
    }
    else if (!table || !b_pose_readable(table, g->count * 4) || ((int)B_U32(table + index * 4) < 0) != (id == 91))
        goto reject;
    if (id == 88 && (!b_pose_readable(table, 4) || (int)B_U32(table) < 0))
        goto reject;
    bytes = g->count * g->stride * 4;
    offset = index * g->stride * 4;
    if (!b_pose_readable((u32)n->geom.draw, bytes) || !b_pose_readable(source, stride * 4))
        goto reject;
    if (id == 91)
    {
        if (source != saved[3] + 4 + 0x18)
            goto reject;
    }
    else if (source != (u32)n->geom.draw + offset)
        goto reject;
    if (bcsv_quad(n, g, index, stride, (const unsigned*)source, bcsv_scratch))
    {
        ((u32*)saved)[6] = (u32)bcsv_scratch;
        ++bcsv_applied;
    }
    return;
reject:
    bcsv_enabled = 0;
    ++bcsv_reject;
}
