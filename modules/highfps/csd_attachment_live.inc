/* Observe the shared inner getter at 785699. No cache, output or native
   cast changes. Calls from unclassified producers stay observation-only. */
static BCSAnchors bcsa_ordinary;
static BCSAnchor bcsa_pending;
static u32 bcsa_attempts, bcsa_open, bcsa_output;
static void bcsa_frame(void)
{
    bcsa_ordinary.count = bcsa_ordinary.overflow = bcsa_attempts = bcsa_open = 0;
}
static int bcsa_live_canvas(BCSAnchor* a)
{
    float w = bcsd_value(B_U32(0xa715fcu)), h = bcsd_value(B_U32(0xa71600u));
    if (!(w > 0 && w <= 16384 && h > 0 && h <= 16384))
        return 0;
    a->aspect = bcsd_value(B_U32(0xa71630u));
    a->origin[0] = (float)((double)bcsd_value(B_U32(0xa7160cu)) * w);
    a->origin[1] = (float)((double)bcsd_value(B_U32(0xa71610u)) * h);
    return 1;
}
static void bcsa_getter(u32 id, const u32* saved)
{
    BCSAnchor* a = &bcsa_pending;
    const u32* st = (const u32*)saved[3] + 1;
    u32 i, inner, cast, owner;
    float xy[2];
    if (id == 92)
    {
#ifdef BCSD_GLYPH_BRIDGE
        bcsg_getter_clear();
#endif
        bcsa_open = 0;
        if (!b_armed || b_failed || bcsa_attempts >= BCSA_MAX || b_generation != render_generation ||
            b_root != B_U32(PSU_B_ROOT) || B_U32(PSU_B_TICK) - b_tick != (u32)(b_active != 0))
            return;
        ++bcsa_attempts;
        if (!b_pose_readable((u32)st, 20) || st[0] != 0x78569eu || st[1] != saved[1] || st[1] != st[4] ||
            !b_pose_readable(st[1], 8))
            return;
        inner = saved[6];
        if (!b_pose_readable(inner, 0x18))
            return;
        cast = B_U32(inner + 8);
        if (!b_pose_readable(cast, 0x140))
            return;
        a->inner = inner;
        a->cast = cast;
        a->site = st[3];
        a->frame = b_frame;
        a->generation = b_generation;
        a->root = b_root;
        a->tick = b_tick;
        a->mode = bcsa_mode(a->site);
        a->cache_offset = bcsa_cache_offset(a->site);
        a->owner = a->owner_vtable = a->owner_project = 0;
        if (a->cache_offset)
        {
            owner = saved[0];
            if (!b_pose_readable(owner, 0x94) || owner + a->cache_offset < owner ||
                !b_pose_readable(owner + a->cache_offset, 8))
                return;
            a->owner = owner;
            a->owner_vtable = B_U32(owner);
            a->owner_project = B_U32(owner + 0x90);
            if (!a->owner_vtable || !a->owner_project)
                return;
        }
        a->numerator = bcsd_value(B_U32(inner + 0x14));
        if (!bcsa_live_canvas(a))
            return;
        for (i = 0; i < 6; i++)
            a->matrix[i] = bcsd_value(B_U32(cast + i * 4));
        bcsa_output = st[1];
        bcsa_open = 1;
        return;
    }
    if (!bcsa_open)
        return;
    bcsa_open = 0;
    if (!b_armed || b_failed || a->frame != b_frame || a->generation != render_generation ||
        a->root != B_U32(PSU_B_ROOT) || B_U32(PSU_B_TICK) - a->tick != (u32)(b_active != 0) ||
        saved[7] != bcsa_output || saved[1] != bcsa_output || !b_pose_readable(bcsa_output, 8) ||
        !b_pose_readable(a->inner, 0x18) || B_U32(a->inner + 8) != a->cast ||
        B_U32(a->inner + 0x14) != bcsd_bits(a->numerator) || !b_pose_readable(a->cast, 0x140))
        return;
    for (i = 0; i < 6; i++)
        if (B_U32(a->cast + i * 4) != bcsd_bits(a->matrix[i]))
            return;
    a->position[0] = bcsd_value(B_U32(bcsa_output));
    a->position[1] = bcsd_value(B_U32(bcsa_output + 4));
    if (!bcsa_position(a, a->matrix, xy) || bcsd_bits(xy[0]) != bcsd_bits(a->position[0]) ||
        bcsd_bits(xy[1]) != bcsd_bits(a->position[1]))
    {
        ++bcsa_reject;
        return;
    }
    if (b_active)
    {
        for (i = 0; i < bcsa_ordinary.count; i++)
            if (bcsa_ordinary.item[i].inner == a->inner && bcsa_ordinary.item[i].site == a->site &&
                bcsa_ordinary.item[i].valid && bcsa_same(bcsa_ordinary.item + i, a))
                break;
        if (i == bcsa_ordinary.count)
            ++bcsa_replay_miss;
        else
            ++bcsa_replay_match;
        return;
    }
    if (bcsa_record(&bcsa_ordinary, a))
    {
        ++bcsa_pass;
#ifdef BCSD_GLYPH_BRIDGE
        bcsg_getter_accept(a, bcsa_output);
#endif
    }
    else
        ++bcsa_reject;
}
static void bcsa_candidate(void)
{
    unsigned i, j, cache[2];
    const BCSAnchor* a;
    float delta[2];
    if (bcsa_ordinary.overflow || !bcsh_stage.count)
        return;
    for (i = 0; i < bcsa_ordinary.count; i++)
    {
        a = bcsa_ordinary.item + i;
        if (!a->valid)
            continue;
        for (j = 0; j < bcsh_stage.count; j++)
            if (bcsh_stage.node[j].cast == a->cast)
                break;
        if (j == bcsh_stage.count)
            continue;
        if (a->mode != BCSA_DIRECT && a->mode != BCSA_CACHED)
        {
            ++bcsa_unmapped;
            continue;
        }
        if (a->mode == BCSA_CACHED)
        {
            if (!b_pose_readable(a->owner, 0x94) || B_U32(a->owner) != a->owner_vtable ||
                B_U32(a->owner + 0x90) != a->owner_project || !b_pose_readable(a->owner + a->cache_offset, 8))
            {
                ++bcsa_unmapped;
                continue;
            }
            cache[0] = B_U32(a->owner + a->cache_offset);
            cache[1] = B_U32(a->owner + a->cache_offset + 4);
            if (!bcsa_cached_value(a, a->owner, a->cache_offset, cache))
            {
                ++bcsa_unmapped;
                continue;
            }
        }
        if (bcsa_delta(a, bcsh_input + j, bcsh_stage.node + j, b_frame, b_generation, b_root, b_tick, delta))
        {
#ifdef BCSD_GLYPH_BRIDGE
            if (a->mode == BCSA_DIRECT)
                bcsg_candidate_delta(i, delta);
#endif
            if (delta[0] != 0 || delta[1] != 0)
                ++bcsa_delta_pass;
        }
        else
            ++bcsa_unmapped;
    }
}
