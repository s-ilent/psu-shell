/* Scene census and candidate generation only. Never replace a native draw
   pointer until text/icon ownership and renderer consumption are proven. */
static BCSHNode bcsh_nodes[BCSH_MAX], bcsh_input[BCSH_MAX];
static u32 bcsh_scenes[BCSH_MAX], bcsh_assets[BCSH_MAX], bcsh_count, bcsh_pending;
static BCSHScene bcsh_stage;
static BCSGeometry bcsh_scratch;
static u32 bcsh_pass, bcsh_reject, bcsh_changed;
static void bcsh_frame(void)
{
    bcsh_count = bcsh_pending = bcsh_stage.count = 0;
}
static void bcsh_read_derived(u32 address, BCSDerived* d)
{
    u32 i;
    for (i = 0; i < 6; i++)
        d->m[i] = bcsd_value(B_U32(address + 4 * i));
    d->tint = B_U32(address + 0x24);
}
static void bcsh_cast(u32 id, const u32* saved)
{
    u32 i, cast = saved[7], asset, parent, mp, motion, res, flags, over;
    const u32* st = (const u32*)saved[3] + 1;
    BCSHNode* n;
    BCSScene* p;
    BCSDerived root = {{1, 0, 0, 0, 1, 0}, 0xffffffffu};
    if (!b_armed || b_failed || b_active || !bcs_receipts.scope)
        return;
    p = bcs_receipts.scene + bcs_receipts.scope - 1;
    if (p->state != 1)
        return;
    if (id == 85)
    {
        bcsh_pending = 0;
        if (bcsh_count == BCSH_MAX || !b_pose_readable((u32)st, 32))
            return;
        asset = st[1];
        motion = st[2];
        parent = st[4];
        res = st[5];
        mp = B_U32(0xa71708u);
        if (res != p->clock.resource || !b_pose_readable(cast, 0x140) || B_U32(0xa7170cu) != cast ||
            !b_pose_readable(asset, 0x38) || !b_pose_readable(mp, 0x28) || mp == cast || (parent && parent != mp) ||
            !b_pose_readable(res, 0x44) || (motion && !b_pose_readable(motion, 8)))
            return;
        for (i = 0; i < bcsh_count; i++)
            if (bcsh_scenes[i] == p->clock.scene && bcsh_nodes[i].cast == cast)
            {
                p->state = 4;
                return;
            }
        flags = B_U32(asset + 0x34);
        over = B_U32(cast + 0x70);
        if ((flags & 7) != 7 || (over & ~BCSH_CHANNEL_MASK))
            return;
        n = bcsh_nodes + bcsh_count;
        n->cast = n->geom.cast = cast;
        n->parent = parent;
        n->matrix_parent = mp;
        n->motion_mask = motion ? B_U32(motion) : 0;
        n->override_mask = over;
        n->geom.flags = flags;
        if (n->motion_mask & ~BCSH_CHANNEL_MASK)
            return;
        bcsh_read_derived(mp, &n->parent_native);
        if (!parent)
        {
            n->parent_native.tint = 0xffffffffu;
            if (!bcsd_derived_equal(&root, &n->parent_native))
                return;
        }
        n->geom.canvas.width = bcsd_value(B_U32(0xa715fcu));
        n->geom.canvas.height = bcsd_value(B_U32(0xa71600u));
        n->geom.canvas.aspect = bcsd_value(B_U32(0xa71630u));
        n->geom.canvas.resource_aspect = B_U32(res) >= 1 ? bcsd_value(B_U32(res + 0x40)) : bcsd_value(0x3faaa993u);
        n->geom.canvas.origin_x = (float)((double)bcsd_value(B_U32(0xa7160cu)) * n->geom.canvas.width);
        n->geom.canvas.origin_y = (float)((double)bcsd_value(B_U32(0xa71610u)) * n->geom.canvas.height);
        if (!bcsd_canvas_valid(&n->geom.canvas))
            return;
        bcsh_assets[bcsh_count] = asset;
        bcsh_scenes[bcsh_count] = p->clock.scene;
        bcsh_pending = bcsh_count + 1;
        return;
    }
    if (!bcsh_pending)
        return;
    bcsh_pending = 0;
    n = bcsh_nodes + bcsh_count;
    cast = saved[0]; /* EDI at 78876B */
    if (cast != n->cast || !b_pose_readable(cast, 0x140) || B_U32(cast + 0x70) != n->override_mask)
        return;
    bcsh_read_derived(cast, &n->geom.native);
    for (i = 0; i < BCSD_CHANNELS; i++)
        n->words[i] = B_U32(cast + 0x28 + 4 * i);
    n->geom.count = B_U32(cast + 0x84);
    n->geom.stride = B_U32(cast + 0x90) ? 20 : 12;
    n->geom.base = (const unsigned*)B_U32(cast + 0x88);
    n->geom.draw = (const unsigned*)B_U32(cast + 0x8c);
    if (n->geom.count > BCSD_QUADS_MAX)
        return;
    ++bcsh_count;
}
static int bcsh_prepare(const BCSScene* p, double phase)
{
    u32 i, j, k, n = 0, g, rg, wg, rc, wc, cast, asset, words, sz, found = 0;
    const BCSHNode* v;
    BCSDerived d;
    BReadScope scope;
    b_read_begin(&scope);
    bcsh_stage.count = 0;
    if (!b_pose_scoped(&scope, p->clock.resource, 0x44) || !b_pose_scoped(&scope, p->clock.workspace, 0x38))
        return 0;
    g = B_U32(p->clock.resource + 0x24);
    rg = B_U32(p->clock.resource + 0x28);
    wg = B_U32(p->clock.workspace + 4);
    if (!g || g > BCSH_MAX || !b_pose_scoped(&scope, rg, g * 16) || !b_pose_scoped(&scope, wg, g * 16))
        return 0;
    for (i = 0; i < g; i++)
    {
        rc = B_U32(rg + i * 16);
        wc = B_U32(wg + i * 16 + 4);
        asset = B_U32(rg + i * 16 + 4);
        if (rc > BCSH_MAX - n ||
            (rc && (!b_pose_scoped(&scope, wc, rc * 0x140) || !b_pose_scoped(&scope, asset, rc * 4))))
            return 0;
        for (j = 0; j < rc; j++)
        {
            cast = wc + j * 0x140;
            for (k = 0; k < bcsh_count; k++)
                if (bcsh_scenes[k] == p->clock.scene && bcsh_nodes[k].cast == cast)
                    break;
            if (k == bcsh_count || (found & (1u << k)) || bcsh_assets[k] != B_U32(asset + j * 4))
                return 0;
            found |= 1u << k;
            v = bcsh_nodes + k;
            bcsh_read_derived(cast, &d);
            if (!b_pose_scoped(&scope, bcsh_assets[k], 0x38) || B_U32(bcsh_assets[k] + 0x34) != v->geom.flags ||
                !bcsd_derived_equal(&d, &v->geom.native) || B_U32(cast + 0x70) != v->override_mask ||
                B_U32(cast + 0x84) != v->geom.count || (B_U32(cast + 0x90) ? 20u : 12u) != v->geom.stride ||
                B_U32(cast + 0x88) != (u32)v->geom.base || B_U32(cast + 0x8c) != (u32)v->geom.draw)
                return 0;
            for (words = 0; words < BCSD_CHANNELS; words++)
                if (B_U32(cast + 0x28 + 4 * words) != v->words[words])
                    return 0;
            sz = v->geom.count * v->geom.stride * 4;
            if (sz && (!b_pose_scoped(&scope, (u32)v->geom.base, sz) || !b_pose_scoped(&scope, (u32)v->geom.draw, sz)))
                return 0;
            ++n;
        }
    }
    /* Native recursion is parent-first; draw enumeration need not be. */
    n = 0;
    for (k = 0; k < bcsh_count; k++)
        if (bcsh_scenes[k] == p->clock.scene)
        {
            unsigned i;
            const unsigned char* src = (const unsigned char*)(bcsh_nodes + k);
            volatile unsigned char* dst = (volatile unsigned char*)(bcsh_input + n);
            if (!(found & (1u << k)))
                return 0;
            /* Bounded copy of a private node, not of engine memory. No CRT. */
            for (i = 0; i < sizeof(BCSHNode); i++)
                dst[i] = src[i];
            ++n;
        }
    return bcsh_build(&bcs_receipts, p, bcsh_input, n, phase, &bcsh_scratch, &bcsh_stage);
}
