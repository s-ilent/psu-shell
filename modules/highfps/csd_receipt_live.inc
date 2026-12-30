/* Observational only. Called on the existing game-thread owner. Native
   scene callbacks, clock stores, draw arguments and cast bytes are untouched. */
static u32 bcs_eval_depth, bcs_channel_enabled, bcs_pending, bcs_attempts;
static struct
{
    u32 cast, channel, desc, output, keys, count;
    float time;
} bcs_ch;
static int bcs_resolve_scene(u32 scene, u32* resource, u32* workspace)
{
    BReadScope scope;
    u32 w, res, work;
    b_read_begin(&scope);
    if (!b_pose_scoped(&scope, scene, 0x94) || B_U32(scene) != PSU_B_CSD_SCENE_VTABLE)
        return 0;
    res = B_U32(scene + 8);
    w = B_U32(scene + 0x70);
    if (!b_pose_scoped(&scope, res, 0x44) || !b_pose_scoped(&scope, w, 12))
        return 0;
    work = B_U32(w + 8);
    if (!b_pose_scoped(&scope, work, 0x38))
        return 0;
    *resource = res;
    *workspace = work;
    return 1;
}
static int bcs_identity(u32 scene, u32 resource, u32 workspace)
{
    u32 res, work;
    return bcs_resolve_scene(scene, &res, &work) && res == resource && work == workspace;
}
static void bcs_frame(void)
{
    bcs_eval_depth = bcs_channel_enabled = bcs_pending = bcs_attempts = 0;
    bcsr_begin(&bcs_receipts, b_frame, b_generation, b_root, b_tick);
    bcsh_frame();
    bcsv_frame();
    bcsa_frame();
    bcsg_frame();
}
static void bcs_record(u32 id, const u32* saved)
{
    const u32* st = (const u32*)saved[3] + 1;
    u32 scene = saved[1], res, work;
    BCSScene* p;
    double phase;
    unsigned i, value;
    if (id == 87)
    {
        bcsv_leave();
        return;
    }
    if (id == 82 && !bcsv_enter())
        return;
    if (!b_armed || b_failed)
        return;
    if (id == 79)
    {
        if (b_active)
        {
            ++bcs_replay_updates;
            return;
        }
        ++bcs_eval_depth;
        if (bcs_eval_depth != 1)
        {
            if (bcs_receipts.scope)
                bcs_receipts.scene[bcs_receipts.scope - 1].state = 4;
            bcs_channel_enabled = 0;
            return;
        }
        bcs_channel_enabled = 0;
        bcs_pending = 0;
        if (!b_pose_readable((u32)st, 28) || !bcs_identity(scene, st[2], st[1]))
            return;
        if (B_U32(scene + 0x78) != st[5])
            return;
        if (bcsr_open(&bcs_receipts, scene, st[2], st[1], bcsd_value(st[5])))
            bcs_channel_enabled = bcs_attempts < BCSD_TRACKS;
        return;
    }
    if (id == 80)
    {
        if (b_active)
            return;
        if (bcs_eval_depth && !--bcs_eval_depth)
        {
            bcsr_close(&bcs_receipts, scene);
            bcs_channel_enabled = bcs_pending = 0;
        }
        return;
    }
    if (id == 83)
    {
        bcs_pending = 0;
        if (b_active || bcs_eval_depth != 1 || !bcs_channel_enabled)
            return;
        if (++bcs_attempts >= BCSD_TRACKS)
            bcs_channel_enabled = 0;
        if (!b_pose_readable((u32)st, 20) || st[3] != saved[0] || !b_pose_readable(saved[6], 12) ||
            !b_pose_readable(st[1], 4))
            return;
        bcs_ch.cast = scene;
        bcs_ch.channel = st[3];
        bcs_ch.desc = saved[6];
        bcs_ch.output = st[1];
        bcs_ch.time = bcsd_value(st[2]);
        bcs_ch.count = B_U32(bcs_ch.desc + 4);
        bcs_ch.keys = B_U32(bcs_ch.desc + 8);
        if (bcs_ch.count >= 2 && bcs_ch.count <= BCSD_SCAN_MAX && bcs_ch.channel < BCSD_CHANNELS &&
            b_pose_readable(bcs_ch.keys, bcs_ch.count * 24))
            bcs_pending = 1;
        return;
    }
    if (id == 84)
    {
        if (!bcs_pending)
            return;
        bcs_pending = 0;
        if (saved[7] != bcs_ch.output || scene != bcs_ch.cast || !b_pose_readable(bcs_ch.desc, 12) ||
            B_U32(bcs_ch.desc + 4) != bcs_ch.count || B_U32(bcs_ch.desc + 8) != bcs_ch.keys ||
            !b_pose_readable(bcs_ch.keys, bcs_ch.count * 24) || !b_pose_readable(bcs_ch.output, 4))
            return;
        if (bcsr_track(&bcs_receipts, bcs_ch.cast, bcs_ch.channel, (const BCSKey*)bcs_ch.keys, bcs_ch.count,
                       bcs_ch.time, B_U32(bcs_ch.output)))
            ++bcs_channel_pass;
        else
            ++bcs_channel_reject;
        return;
    }
    if (!bcs_resolve_scene(scene, &res, &work))
        return;
    if (id == 81)
    {
        if (b_active || bcs_eval_depth || !b_pose_readable((u32)st, 24))
            return;
        if (bcsr_seal(&bcs_receipts, scene, res, work, bcsd_value(B_U32(scene + 0x74)), bcsd_value(B_U32(scene + 0x78)),
                      bcsd_value(B_U32(scene + 0x80)), bcsd_value(B_U32(scene + 0x84)), bcsd_value(B_U32(scene + 0x7c)),
                      bcsd_value(B_U32(res + 8)), bcsd_value(st[5]), B_U32(scene + 0x90)))
            ++bcs_clock_pass;
        else
            ++bcs_clock_reject;
        return;
    }
    if (id != 82 || !b_pose_readable((u32)st, 20) || st[1] != res || st[4] != work)
        return;
    p = bcsr_draw(&bcs_receipts, scene, res, work, b_frame, render_generation, B_U32(PSU_B_ROOT), B_U32(PSU_B_TICK),
                  b_active, bcsd_value(B_U32(scene + 0x74)), bcsd_value(B_U32(scene + 0x78)), B_U32(scene + 0x90));
    if (!p)
    {
        ++bcs_draw_reject;
        return;
    }
    if (b_active)
        ++bcs_draw_extra;
    else
        ++bcs_draw_native;
    phase = b_visual_phase();
    if (!(phase > 0 && phase < 1))
        return;
    if (bcsh_prepare(p, phase))
    {
        ++bcsh_pass;
        bcsh_changed += bcsh_stage.changed;
        bcsa_candidate();
        bcsv_enabled = bcsv_renderer() && bcsv_colours_only(&bcsh_stage, bcsh_input, bcsh_stage.count);
        /* Complete hierarchy acceptance already proves every same-scene
           track passed bcsr_value. Do not sample them again for counters. */
        for (i = 0; i < bcs_receipts.tracks; i++)
            if (bcs_receipts.track[i].scene == scene)
                ++bcs_fraction_pass;
    }
    else
    {
        ++bcsh_reject;
        for (i = 0; i < bcs_receipts.tracks; i++)
            if (bcs_receipts.track[i].scene == scene)
            {
                if (bcsr_value(bcs_receipts.track + i, p, phase, &value))
                    ++bcs_fraction_pass;
                else
                    ++bcs_fraction_reject;
            }
    }
}
