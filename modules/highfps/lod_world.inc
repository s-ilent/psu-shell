/* Observe dynamic NPC producer 5355FF, where EDI is the actor, rather
   than assigning actor identity by the ordinal in a reused LOD queue. */
static struct
{
    u32 valid, frame, owner;
    LWKey key;
    float pos[3];
    BLodView views[B_LOD_N];
} lw_pending;
static void lw_begin(int reset)
{
    lw_pending.valid = 0;
    if (reset)
        lw_clear(lw_history);
}
static int lw_safe_views(u32 owner, BLodView* v)
{
    /* Fresh scope for each before/after producer callback. The native
       producer runs between these calls, never inside this scope. */
    BReadScope scope;
    u32 i;
    b_read_begin(&scope);
    if (!b_pose_scoped(&scope, owner, 0x44))
        return 0;
    for (i = 0; i < B_LOD_N; i++)
        if (!b_pose_scoped(&scope, B_U32(owner + 0x2c + 4 * i), 0x20))
            return 0;
    return b_lod_views(owner, v);
}
static void lw_producer(u32 id, const u32* saved)
{
    u32 i, j, total = 0, h, actor = saved[0], owner = saved[4];
    const u32* stack = (const u32*)saved[3];
    BLodView v[B_LOD_N];
    if (id == 68)
    {
        lw_pending.valid = 0;
        if (!b_config_lod_world || !b_armed || b_active || b_failed || b_lod.state || !b_pose_readable(actor, 0x1b8))
            return;
        if (saved[7] != actor + 0x194 || saved[5] != actor + 0x1a0 || stack[2] != B_U32(actor + 0x18c) ||
            stack[3] != B_U32(actor + 0x190) || stack[4] != actor + 0x1ac || stack[5] != actor + 0x1b2 ||
            owner != B_U32(PSU_B_LOD_OWNER) || !lw_safe_views(owner, lw_pending.views))
            return;
        lw_pending.key.actor = actor;
        lw_pending.key.vtable = B_U32(actor);
        lw_pending.key.model = B_U32(actor + 0x160);
        lw_pending.key.root = b_root;
        for (i = 0; i < 3; i++)
            lw_pending.pos[i] = ((const float*)(actor + 0x194))[i];
        lw_pending.frame = b_frame;
        lw_pending.owner = owner;
        lw_pending.valid = 1;
        return;
    }
    if (!lw_pending.valid)
        return;
    lw_pending.valid = 0;
    if (!b_armed || b_active || b_failed || b_lod.state || lw_pending.frame != b_frame || owner != lw_pending.owner ||
        actor != lw_pending.key.actor || owner != B_U32(PSU_B_LOD_OWNER) || !lw_safe_views(owner, v))
        goto reject;
    for (i = 0; i < B_LOD_N; i++)
    {
        BLodView *a = lw_pending.views + i, *b = v + i;
        if (a->identity != b->identity || a->base != b->base || a->capacity != b->capacity || b->count < a->count ||
            b->count - a->count > 1u)
            goto reject;
        if (b->count != a->count)
        {
            const u8* rec = b->data + a->count * B_LOD_STRIDE;
            total++;
            if (!b_pose_readable((u32)rec, B_LOD_STRIDE))
                goto reject;
            for (j = 0; j < 3; j++)
                if (((const float*)(rec + 0x30))[j] != lw_pending.pos[j])
                    goto reject;
        }
    }
    if (!total)
        return;
    if (total > 2)
        goto reject;
    h = lw_observe(lw_history, &lw_pending.key, b_frame, lw_pending.pos);
    if (h >= LW_HIST)
        goto reject;
    for (i = 0; i < B_LOD_N; i++)
        if (v[i].count != lw_pending.views[i].count)
        {
            j = lw_pending.views[i].count;
            if (!lw_bind(&lw_bindings[i][j], b_frame, v[i].identity, v[i].base, h, v[i].data + j * B_LOD_STRIDE))
                goto reject;
        }
    ++lw_observed;
    return;
reject:
    ++lw_rejected;
}
static int lw_draw(u32* stack, u32 child_index, u32 child, u32 off, const u8* rec, double phase)
{
    u32 world = stack[3];
    if (!b_config_lod_world)
        return 0;
    if (!b_pose_readable(world, 64) ||
        !lw_predict(lw_history, &lw_bindings[child_index][off / B_LOD_STRIDE], b_frame, child,
                    b_lod.a[child_index].base, b_root, rec, (const float*)world, phase, lw_world_scratch))
    {
        ++lw_rejected;
        return 0;
    }
    stack[3] = (u32)lw_world_scratch;
    ++lw_applied;
    return 1;
}
