/* Game thread owner. UI requests are consumed only at ordinary frame entry,
   never at EndScene or while a private palette/queue is installed. */
static u32 b_control_flags(void)
{
    return (b_config_camera ? B_OPT_CAMERA : 0) | (b_config_lod_pose ? B_OPT_LOD : 0) |
           (b_config_model ? B_OPT_MODEL : 0) | (b_config_native_audit ? B_OPT_AUDIT : 0) |
           (b_config_native_smooth ? B_OPT_NATIVE : 0) | (b_config_lod_world ? B_OPT_LOD_WORLD : 0) |
           (b_config_material ? B_OPT_MATERIAL : 0) | (b_particle_audit ? B_OPT_PARTICLE : 0) |
           (b_particle_move ? B_OPT_PARTICLE_MOVE : 0) | (bcs_research_requested ? B_OPT_CSD_RESEARCH : 0);
}
static void b_control_reset_counts(void)
{
    u32 i;
    bperf_reset(&b_perf);
    b_budget_skipped = b_budget_overruns = 0;
    bcsg_linked = bcsg_reject = bcsg_quads = bcsg_no_delta = 0;
    bcsa_pass = bcsa_reject = bcsa_replay_match = bcsa_replay_miss = bcsa_delta_pass = bcsa_unmapped = 0;
    bcsv_applied = bcsv_reject = 0;
    bcsh_pass = bcsh_reject = bcsh_changed = 0;
    bcs_clock_pass = bcs_clock_reject = bcs_channel_pass = bcs_channel_reject = bcs_draw_native = bcs_draw_extra =
        bcs_draw_reject = bcs_fraction_pass = bcs_fraction_reject = bcs_replay_updates = 0;
    b_ord_camera_ok = b_ord_camera_interrupted = b_ord_camera_reject = 0;
    b_ord_pose_ok = b_ord_world_ok = b_ord_curve_ok = b_ord_uv_ok = b_ord_model_ok[0] = b_ord_model_ok[1] =
        b_ord_native_ok = b_ord_particle_ok = 0;
    b_completed = b_late = b_guard = b_pose_ok = b_pose_reject = b_pose_bones = b_batches = bn_matched = bn_used =
        bn_reused = bn_published = 0;
    b_model_bones = lw_observed = lw_applied = lw_rejected = b_grid_native_late = b_grid_extra_late = buv_observed =
        buv_applied = buv_rejected = bmc_verified = bmc_mismatch = bmc_applied = 0;
    bpa_counts.ordinary = bpa_counts.extra = bpa_counts.matched = bpa_counts.changed = bpa_counts.unknown = 0;
    bpa_clear(bpa_history);
    bpm_applied = bpm_rejected = bpc_verified = bpc_unverified = 0;
    bpm_clear(bpm_history);
    bpc_clear(bpc_history);
    for (i = 0; i < 2; i++)
        b_model_observed[i] = b_model_applied[i] = b_model_rejected[i] = 0;
    for (i = 0; i < 3; i++)
        bn_attempt[i] = bn_pass[i] = bn_changed[i] = bn_reject[i] = bn_mismatch[i] = 0;
}
static u32 b_control_target_rate;
static void b_control_at_frame(void)
{
    BControl s;
    u32 action = b_control_pending, target = b_control_target_rate;
    int change;
    if (!action)
        return;
    b_control_pending = b_control_target_rate = 0;
    if (!b_registered || b_active || (b_failed && action != B_CTL_RESET + 1))
        return;
    s.rate = b_config_rate;
    s.flags = b_control_flags();
    change = b_control_apply(&s, action - 1);
    if (!change)
        return;
    if (action == B_CTL_RATE + 1 && target)
        s.rate = target;
    /* Emit the previous measurement before starting a fresh comparison. */
    b_log_counts();
    b_control_reset_counts();
#ifdef PSU_PERF_TRACE
    /* The existing Reset counters command arms one complete trace window.
       Any other settings action cancels the pending capture. */
    bpt_arm(&b_perf.trace, action == B_CTL_RESET + 1);
#endif
    if (change == 1)
    {
        b_config_rate = s.rate;
        b_config_camera = (s.flags & B_OPT_CAMERA) != 0;
        b_config_lod_pose = (s.flags & B_OPT_LOD) != 0;
        b_config_model = (s.flags & B_OPT_MODEL) != 0;
        b_config_native_audit = (s.flags & B_OPT_AUDIT) != 0;
        b_config_native_smooth = (s.flags & B_OPT_NATIVE) != 0;
        b_config_native = b_config_native_audit || b_config_native_smooth;
        b_config_lod_world = (s.flags & B_OPT_LOD_WORLD) != 0;
        lw_begin(1);
        b_config_material = (s.flags & B_OPT_MATERIAL) != 0;
        buv_clear(buv_history);
        bmc_clear(bmc_clocks, bmc_draws);
        b_particle_audit = (s.flags & B_OPT_PARTICLE) != 0;
        b_particle_move = (s.flags & B_OPT_PARTICLE_MOVE) != 0;
        bcs_research_requested = (s.flags & B_OPT_CSD_RESEARCH) != 0;
        bcs_runtime = 0;
        b_budget_reset(&b_replay_budget);
        b_armed = 0;
        b_warm = 0;
        b_prev.count = b_curr.count = 0;
        b_font.valid = b_lod.state = 0;
        bm_clear(b_model_history);
        bn_clock_clear(bn_clocks);
        bn_clear();
        bn_draw_count = 0;
    }
    {
        char line[160], *p = line;
        const char* end = line + sizeof(line) - 3;
        p = put(p, end, "highfps controls rate=");
        p = dec(p, end, b_config_rate);
        p = put(p, end, " flags=");
        p = hex(p, end, b_control_flags());
        p = put(p, end, " action=");
        p = dec(p, end, action - 1);
        emit("highfps", line, p, sizeof(line));
    }
    b_log_counts(); /* New settings/counter epoch. Failure latch is untouched. */
}
#ifdef PSU_WITH_IMGUI
static void b_debug_request(u32 row)
{
    if (b_control_queue(&b_control_pending, row,
                        b_registered && (!b_failed || row == B_CTL_RESET) && b_owner && b_thread_id &&
                            b_thread_id() == b_owner))
        b_control_target_rate = 0;
}
static void b_debug_request_rate(u32 rate)
{
    if (rate != 60 && rate != 90 && rate != 120 && rate != 144 && rate != 165 && rate != 180 && rate != 240)
        return;
    if (b_control_queue(&b_control_pending, B_CTL_RATE,
                        b_registered && !b_failed && b_owner && b_thread_id && b_thread_id() == b_owner))
        b_control_target_rate = rate;
}
static void b_debug_snapshot(PsuHighFPSDebug* s)
{
    u32 i;
    s->available = b_registered != 0;
    s->live = s->available;
    s->requested_rate = b_config_rate;
    s->flags = b_control_flags();
    s->pending = b_control_pending;
    s->native_rate = b_registered ? B_U32(PSU_B_RATE) : 0;
    s->state = !b_registered         ? B_STATUS_UNAVAILABLE
               : b_failed            ? B_STATUS_FAILED
               : b_config_rate == 60 ? B_STATUS_NATIVE
               : !b_armed            ? B_STATUS_SUSPENDED
               : b_warm < 3          ? B_STATUS_WARMUP
                                     : B_STATUS_ARMED;
    s->completed = b_completed;
    s->late = b_late;
    s->guard = b_guard;
    s->lod_applied = b_pose_ok;
    s->lod_rejected = b_pose_reject;
    s->lod_world_applied = lw_applied;
    s->lod_world_rejected = lw_rejected;
    s->cadence_native_late = b_grid_native_late;
    s->cadence_extra_late = b_grid_extra_late;
    s->material_uv_applied = buv_applied;
    s->material_uv_rejected = buv_rejected;
    s->material_curve_verified = bmc_verified;
    s->material_curve_mismatch = bmc_mismatch;
    s->material_curve_applied = bmc_applied;
    s->particle_ordinary = bpa_counts.ordinary;
    s->particle_extra = bpa_counts.extra;
    s->particle_matched = bpa_counts.matched;
    s->particle_changed = bpa_counts.changed;
    s->particle_unknown = bpa_counts.unknown;
    s->particle_move_applied = bpm_applied;
    s->particle_move_rejected = bpm_rejected;
    s->particle_verified_updates = bpc_verified;
    s->particle_unverified_scopes = bpc_unverified;
    s->model_rigid = b_model_applied[0];
    s->model_palette = b_model_applied[1];
    for (i = 0; i < 3; i++)
    {
        s->native_attempt[i] = bn_attempt[i];
        s->native_pass[i] = bn_pass[i];
        s->native_mismatch[i] = bn_mismatch[i];
    }
    s->native_published = bn_published;
    s->native_matched = bn_matched;
    s->native_used = bn_used;
    s->native_rebuilt = bn_reused;
    for (i = 0; i < sizeof(s->failure) - 1 && b_failure_reason && b_failure_reason[i]; i++)
        s->failure[i] = b_failure_reason[i];
    s->failure[i] = 0;
}
#endif
