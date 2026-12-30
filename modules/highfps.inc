/* B3.4 replay core port, 120/180/240 Hz candidate.
   Never call the native update/maintenance or change the simulation rate.
   The existing timing owner calls us before native pace; the render owner
   supplies Present results and device generation. No duplicate COM hooks. */
#ifndef HOST_TEST
#include "highfps/font_replay.h"
#include "highfps/glyph_tags.h"
#include "highfps/lod_replay.h"
#include "highfps/lod_world.h"
#include "highfps/camera_predict.h"
#include "highfps/camera_scope.h"
#include "highfps/schedule.h"
#include "highfps/replay_budget.h"
#include "highfps/perf_window.h"
#include "highfps/ordinary_phase.h"
#include "highfps/csd_submit.h"
#include "highfps/csd_glyph.h"
#include "highfps/lod_pose.h"
#include "highfps/model_pose.h"
#include "highfps/material_uv.h"
#include "highfps/material_curve.h"
#include "highfps/particle_audit.h"
#include "highfps/particle_move.h"
#include "highfps/particle_clock.h"
#include "../core/highfps_controls.h"
#define B_U32(a) (*(volatile u32*)(a))
#define B_U8(a) (*(volatile u8*)(a))
#define B_NATIVE(a) ((void(__cdecl*)(void))(a))()
#include "highfps/post_owner.h"
typedef u32(WIN* BThreadId)(void);
typedef BOOL(WIN* BClock)(TimingTick*);
typedef void(WIN* BSleep)(u32);
static BThreadId b_thread_id;
static BClock b_clock;
static BPerfWindow b_perf;
static BSleep b_sleep;
static u32 b_owner, b_frame, b_tick, b_root, b_generation, b_camera, b_warm;
static u32 b_draw_a, b_draw_b, b_presents, b_good, b_extra, b_extra_good, b_font_flushes, b_font_status, b_lod_status;
static int b_registered, b_armed, b_active, b_consumed, b_failed, b_restoring, b_pace_scope;
static u32 b_group_id, b_completed, b_late, b_guard, b_pose_ok, b_pose_reject, b_pose_bones, b_batches;
static double b_phase;
static u32 b_slot;
static unsigned int b_control_pending;
static const char* b_failure_reason;
static void b_control_at_frame(void);
static u32 b_model_observed[2], b_model_applied[2], b_model_rejected[2], b_model_bones;
static __declspec(align(16)) BModelHistory b_model_history[B_MODEL_SLOTS];
static __declspec(align(16)) float b_pose_scratch[B_POSE_MAX * 16];
static BPoseCache b_pose_cache[B_POSE_CACHE_CAP];
static TimingTick b_freq, b_counter, b_grid_anchor, b_grid_frequency;
static u32 b_grid_frame, b_grid_ready, b_grid_native_late, b_grid_extra_late;
static BOrdinaryPhase b_ordinary;
static BReplayBudget b_replay_budget;
static u32 b_budget_skipped, b_budget_overruns;
static unsigned b_budget_grid_wait;
/* Experimental CSD is a session-only research policy, off by default. */
static int bcs_research_requested;
static BCSReceipts bcs_receipts;
static u32 bcs_clock_pass, bcs_clock_reject, bcs_channel_pass, bcs_channel_reject, bcs_draw_native, bcs_draw_extra,
    bcs_draw_reject, bcs_fraction_pass, bcs_fraction_reject, bcs_replay_updates;
static void bcs_frame(void);
static u32 bcsh_pass, bcsh_reject, bcsh_changed, bcsv_applied, bcsv_reject;
static u32 bcsa_pass, bcsa_reject, bcsa_replay_match, bcsa_replay_miss, bcsa_delta_pass, bcsa_unmapped;
static u32 bcsg_linked, bcsg_reject, bcsg_quads, bcsg_no_delta;
static void bcsg_replay_begin(void);
static BCameraScope b_cam_scope;
static u32 b_camera_attempted, b_ord_camera_ok, b_ord_camera_interrupted, b_ord_camera_reject;
static void b_ordinary_camera_end(int interrupted);
static u32 b_ord_pose_ok, b_ord_world_ok, b_ord_curve_ok, b_ord_uv_ok, b_ord_model_ok[2], b_ord_native_ok,
    b_ord_particle_ok;
static BFontSnapshot b_font;
static BLodSnapshot b_lod;
static LWHistory lw_history[LW_HIST];
static LWBinding lw_bindings[B_LOD_N][B_LOD_MAX];
static __declspec(align(16)) float lw_world_scratch[16];
static u32 lw_observed, lw_applied, lw_rejected;
static BUVHistory buv_history[B_UV_CACHE];
static __declspec(align(16)) u32 buv_scratch[B_UV_WORDS];
static u32 buv_observed, buv_applied, buv_rejected;
static BMCClock bmc_clocks[BMC_CLOCK_CAP];
static __declspec(align(16)) BMCDraw bmc_draws[BMC_DRAW_CAP];
static u32 bmc_attempts, bmc_verified, bmc_mismatch, bmc_applied;
static BPAEntry bpa_history[BPA_CAP];
static BPAStats bpa_counts;
static BPMEntry bpm_history[BPM_CAP];
static __declspec(align(16)) u32 bpm_scratch[BPM_WORDS];
static u32 bpm_applied, bpm_rejected, bpm_depth, bpm_scope_valid, bpm_clock;
static BPMKey bpm_context;
static BPCEntry bpc_history[BPC_CAP];
static BPCKey bpc_pending;
static u32 bpc_depth, bpc_pending_valid, bpc_verified, bpc_unverified;
static void lw_begin(int reset);
/* Glyph lookup metadata is owned by the UI feature. We only compare the
   snapshots; never replace tags or reuse a changed pool. */
#define B_TAG_WORDS ((sizeof(GlyphTag) + 3u) / 4u)
static unsigned b_glyph_tags[B_GLYPH_CAP * B_TAG_WORDS];
static int b_tags(int save)
{
    u32 i;
    if (!feature_enabled(FEATURE_UI))
        return 1;
    if (b_font.count > B_GLYPH_CAP)
        return 0;
    if (save)
    {
        for (i = 0; i < b_font.count; i++)
        {
            const u8* src = (const u8*)&glyph_tags[glyph_hash(b_font.base + i * B_GLYPH_BYTES)];
            b_tag_save(b_glyph_tags + i * B_TAG_WORDS, src, sizeof(GlyphTag));
        }
    }
    else
    {
        for (i = 0; i < b_font.count; i++)
        {
            const u8* src = (const u8*)&glyph_tags[glyph_hash(b_font.base + i * B_GLYPH_BYTES)];
            if (!b_tag_equal(b_glyph_tags + i * B_TAG_WORDS, src, sizeof(GlyphTag)))
                return 0;
        }
    }
    return 1;
}
static void bn_begin(void);
static void bn_log(LogBatch* batch);
static void b_log_counts(void)
{
    LogBatch batch;
    char line[240], *p = line;
    const char* end = line + sizeof(line) - 3;
    batch.used = 0;
    p = put(p, end, "highfps rate=");
    p = dec(p, end, b_config_rate);
    p = put(p, end, " good=");
    p = dec(p, end, b_completed);
    p = put(p, end, " late=");
    p = dec(p, end, b_late);
    p = put(p, end, " guard=");
    p = dec(p, end, b_guard);
    p = put(p, end, " pose_ok=");
    p = dec(p, end, b_pose_ok);
    p = put(p, end, " pose_reject=");
    p = dec(p, end, b_pose_reject);
    p = put(p, end, " pose_bones=");
    p = dec(p, end, b_pose_bones);
    log_batch_line("highfps", &batch, line, p, sizeof(line));
    if (b_config_model)
    {
        p = line;
        p = put(p, end, "highfps model observed=");
        p = dec(p, end, b_model_observed[0]);
        p = put_char(p, end, ',');
        p = dec(p, end, b_model_observed[1]);
        p = put(p, end, " applied=");
        p = dec(p, end, b_model_applied[0]);
        p = put_char(p, end, ',');
        p = dec(p, end, b_model_applied[1]);
        p = put(p, end, " rejected=");
        p = dec(p, end, b_model_rejected[0]);
        p = put_char(p, end, ',');
        p = dec(p, end, b_model_rejected[1]);
        p = put(p, end, " matrices=");
        p = dec(p, end, b_model_bones);
        log_batch_line("highfps", &batch, line, p, sizeof(line));
    }
    if (b_config_lod_world)
    {
        p = line;
        p = put(p, end, "highfps LOD world observed=");
        p = dec(p, end, lw_observed);
        p = put(p, end, " applied=");
        p = dec(p, end, lw_applied);
        p = put(p, end, " rejected=");
        p = dec(p, end, lw_rejected);
        log_batch_line("highfps", &batch, line, p, sizeof(line));
    }
    if (b_cadence_fractional(b_config_rate))
    {
        p = line;
        p = put(p, end, "highfps cadence late native=");
        p = dec(p, end, b_grid_native_late);
        p = put(p, end, " extra=");
        p = dec(p, end, b_grid_extra_late);
        log_batch_line("highfps", &batch, line, p, sizeof(line));
    }
    if (b_config_material)
    {
        p = line;
        p = put(p, end, "highfps material UV observed=");
        p = dec(p, end, buv_observed);
        p = put(p, end, " applied=");
        p = dec(p, end, buv_applied);
        p = put(p, end, " rejected=");
        p = dec(p, end, buv_rejected);
        p = put(p, end, " curve verified=");
        p = dec(p, end, bmc_verified);
        p = put(p, end, " mismatch=");
        p = dec(p, end, bmc_mismatch);
        p = put(p, end, " applied=");
        p = dec(p, end, bmc_applied);
        log_batch_line("highfps", &batch, line, p, sizeof(line));
    }
    if (b_particle_audit)
    {
        p = line;
        p = put(p, end, "highfps particle draw native=");
        p = dec(p, end, bpa_counts.ordinary);
        p = put(p, end, " extra=");
        p = dec(p, end, bpa_counts.extra);
        p = put(p, end, " matched=");
        p = dec(p, end, bpa_counts.matched);
        p = put(p, end, " changed=");
        p = dec(p, end, bpa_counts.changed);
        p = put(p, end, " unknown=");
        p = dec(p, end, bpa_counts.unknown);
        log_batch_line("highfps", &batch, line, p, sizeof(line));
    }
    if (b_particle_move)
    {
        p = line;
        p = put(p, end, "highfps particle translation applied=");
        p = dec(p, end, bpm_applied);
        p = put(p, end, " rejected=");
        p = dec(p, end, bpm_rejected);
        p = put(p, end, " verified updates=");
        p = dec(p, end, bpc_verified);
        p = put(p, end, " unverified draw scopes=");
        p = dec(p, end, bpc_unverified);
        log_batch_line("highfps", &batch, line, p, sizeof(line));
    }
    if (b_cadence_fractional(b_config_rate))
    {
        p = line;
        p = put(p, end, "highfps ordinary LOD pose=");
        p = dec(p, end, b_ord_pose_ok);
        p = put(p, end, " world=");
        p = dec(p, end, b_ord_world_ok);
        log_batch_line("highfps", &batch, line, p, sizeof(line));
        p = line;
        p = put(p, end, "highfps ordinary material curve=");
        p = dec(p, end, b_ord_curve_ok);
        p = put(p, end, " UV=");
        p = dec(p, end, b_ord_uv_ok);
        p = put(p, end, " rigid=");
        p = dec(p, end, b_ord_model_ok[0]);
        p = put(p, end, " palette=");
        p = dec(p, end, b_ord_model_ok[1]);
        p = put(p, end, " native=");
        p = dec(p, end, b_ord_native_ok);
        p = put(p, end, " particle=");
        p = dec(p, end, b_ord_particle_ok);
        log_batch_line("highfps", &batch, line, p, sizeof(line));
    }
    if (b_cadence_fractional(b_config_rate))
    {
        p = line;
        p = put(p, end, "highfps ordinary camera complete=");
        p = dec(p, end, b_ord_camera_ok);
        p = put(p, end, " interrupted=");
        p = dec(p, end, b_ord_camera_interrupted);
        p = put(p, end, " rejected=");
        p = dec(p, end, b_ord_camera_reject);
        log_batch_line("highfps", &batch, line, p, sizeof(line));
    }
    p = line;
    p = put(p, end, "highfps budget skipped=");
    p = dec(p, end, b_budget_skipped);
    p = put(p, end, " overrun=");
    p = dec(p, end, b_budget_overruns);
    p = put(p, end, " estimate_qpc=");
    p = dec(p, end, b_replay_budget.estimate);
    p = put(p, end, " frequency=");
    p = dec(p, end, b_replay_budget.frequency);
    log_batch_line("highfps", &batch, line, p, sizeof(line));
    if (bcs_research_requested)
    {
        p = line;
        p = put(p, end, "highfps CSD clock=");
        p = dec(p, end, bcs_clock_pass);
        p = put_char(p, end, ',');
        p = dec(p, end, bcs_clock_reject);
        p = put(p, end, " channel=");
        p = dec(p, end, bcs_channel_pass);
        p = put_char(p, end, ',');
        p = dec(p, end, bcs_channel_reject);
        p = put(p, end, " draw=");
        p = dec(p, end, bcs_draw_native);
        p = put_char(p, end, ',');
        p = dec(p, end, bcs_draw_extra);
        p = put_char(p, end, ',');
        p = dec(p, end, bcs_draw_reject);
        p = put(p, end, " fraction=");
        p = dec(p, end, bcs_fraction_pass);
        p = put_char(p, end, ',');
        p = dec(p, end, bcs_fraction_reject);
        p = put(p, end, " replay_updates=");
        p = dec(p, end, bcs_replay_updates);
        log_batch_line("highfps", &batch, line, p, sizeof(line));
        p = line;
        p = put(p, end, "highfps CSD hierarchy pass=");
        p = dec(p, end, bcsh_pass);
        p = put(p, end, " reject=");
        p = dec(p, end, bcsh_reject);
        p = put(p, end, " changed_casts=");
        p = dec(p, end, bcsh_changed);
        log_batch_line("highfps", &batch, line, p, sizeof(line));
        p = line;
        p = put(p, end, "highfps CSD colour quads applied=");
        p = dec(p, end, bcsv_applied);
        p = put(p, end, " route reject=");
        p = dec(p, end, bcsv_reject);
        log_batch_line("highfps", &batch, line, p, sizeof(line));
        p = line;
        p = put(p, end, "highfps CSD attachment parity=");
        p = dec(p, end, bcsa_pass);
        p = put_char(p, end, ',');
        p = dec(p, end, bcsa_reject);
        p = put(p, end, " replay=");
        p = dec(p, end, bcsa_replay_match);
        p = put_char(p, end, ',');
        p = dec(p, end, bcsa_replay_miss);
        p = put(p, end, " delta=");
        p = dec(p, end, bcsa_delta_pass);
        p = put(p, end, " unmapped=");
        p = dec(p, end, bcsa_unmapped);
        log_batch_line("highfps", &batch, line, p, sizeof(line));
        p = line;
        p = put(p, end, "highfps CSD glyph linked=");
        p = dec(p, end, bcsg_linked);
        p = put(p, end, " candidate=");
        p = dec(p, end, bcsg_quads);
        p = put(p, end, " no_delta=");
        p = dec(p, end, bcsg_no_delta);
        p = put(p, end, " reject=");
        p = dec(p, end, bcsg_reject);
        log_batch_line("highfps", &batch, line, p, sizeof(line));
    }
    bn_log(&batch);
    log_batch_flush(&batch);
}
typedef struct
{
    u32 camera, root, tick, frame, count;
    float view[16], projection[16];
} BCameraSample;
static BCameraSample b_prev, b_curr;
static void b_copy(float* d, const volatile float* s, u32 n)
{
    u32 i;
    for (i = 0; i < n; i++)
        d[i] = s[i];
}
static int b_equal(const volatile float* a, const float* b, u32 n)
{
    u32 i;
    for (i = 0; i < n; i++)
        if (a[i] != b[i])
            return 0;
    return 1;
}
static void b_store(volatile float* d, const float* s, u32 n)
{
    u32 i;
    for (i = 0; i < n; i++)
        d[i] = s[i];
}
static void b_fail(const char* why)
{
    if (!b_failed)
    {
        b_failure_reason = why;
        char line[128], *p = line;
        p = put(p, line + sizeof(line) - 3, "high_fps fallback: ");
        p = put(p, line + sizeof(line) - 3, why);
        emit("highfps", line, p, sizeof(line));
    }
    b_failed = 1;
}
static int b_resolve(void)
{
    HANDLE k;
    if (b_thread_id && b_clock && b_sleep)
        return 1;
    k = GetModuleHandleA("kernel32.dll");
    if (!k)
        return 0;
    b_thread_id = (BThreadId)GetProcAddress(k, "GetCurrentThreadId");
    b_clock = (BClock)GetProcAddress(k, "QueryPerformanceCounter");
    b_sleep = (BSleep)GetProcAddress(k, "Sleep");
    return b_thread_id && b_clock && b_sleep;
}
static int b_device_ok(void)
{
    return render_ready && render_device == (void*)B_U32(PSU_RENDER_DEVICE_PTR) && render_device != 0;
}
static int b_focus(void)
{
    return input_has_focus(*(HANDLE volatile*)PSU_GAME_HWND);
}
static int b_turbo(void)
{
    return feature_enabled(FEATURE_TURBO) && input_foreground_key(*(HANDLE volatile*)PSU_GAME_HWND, 0x78);
}
static int gp_capture_blocks_replay(void);
static int b_eligible(void)
{
    return !gp_capture_blocks_replay() && b_config_rate > 60u &&
           b_shared_eligible(B_U32(PSU_B_RATE), B_U32(PSU_B_STATE) == 5, b_focus(), b_device_ok(), b_turbo(), b_failed);
}
/* Ordinary sampling may only borrow render data while draw A is running.
   The native tick increments after draw B, unlike replay preflight. */
static void b_ordinary_begin(void)
{
    b_ord_begin(&b_ordinary, b_config_rate, b_frame, b_grid_frame, b_root, b_generation, b_tick, B_U32(PSU_B_TICK),
                b_draw_a == 1u && !b_draw_b && !b_presents && !b_grid_ready && b_warm >= 3u && b_eligible() &&
                    render_scene_open && render_generation == b_generation && B_U32(PSU_B_ROOT) == b_root &&
                    !B_U32(PSU_B_TRANSITION));
}
static double b_visual_phase(void)
{
    if (b_active)
        return b_phase;
    if (!b_armed || b_failed || b_draw_a != 1u || b_draw_b || b_presents || !render_scene_open || !render_ready ||
        B_U32(PSU_B_STATE) != 5u || B_U32(PSU_B_TRANSITION))
        return 0;
    return b_ord_fraction(&b_ordinary, b_config_rate, b_frame, B_U32(PSU_B_ROOT), render_generation, B_U32(PSU_B_TICK));
}
static int b_lod_views(u32 owner, BLodView* v)
{
    u32 i;
    const u32* p = (const u32*)owner;
    if (!owner || p[0] != PSU_B_LOD_VTABLE)
        return 0;
    for (i = 0; i < B_LOD_N; i++)
    {
        u32 id = p[0x2c / 4 + i];
        const u32* q = (const u32*)id;
        const unsigned short* w = (const unsigned short*)id;
        if (!id || q[0] != PSU_B_LOD_CHILD_VTABLE)
            return 0;
        v[i].identity = id;
        v[i].base = q[2];
        v[i].capacity = w[3];
        v[i].count = w[6];
        v[i].data = (u8*)q[2];
        v[i].live_count = (unsigned short*)(id + 0x0c);
        if (!b_lod_valid_view(v + i))
            return 0;
    }
    return 1;
}
static void b_lod_group(u32 group)
{
    u32 owner = B_U32(PSU_B_LOD_OWNER);
    BLodView v[B_LOD_N];
    if (group == 11)
    {
        if (!b_active)
        {
            b_lod.state = 0;
            b_lod_status = 0;
            if (!owner)
            {
                b_lod_status = 6;
                return;
            }
            b_lod_status = b_lod_views(owner, v) && b_lod_save(&b_lod, owner, v) ? 1 : 7;
        }
        else if (b_lod.state == 2)
        {
            if (b_lod_views(owner, v) && b_lod_restore(&b_lod, owner, v))
                b_lod_status = 3;
            else
            {
                b_lod_status = 8;
                b_fail("LOD restore");
            }
        }
        else if (owner)
        {
            b_lod_status = 8;
            b_fail("LOD unexpected owner");
        }
    }
    else if (group == 21)
    {
        if (!b_active && b_lod.state == 1)
            b_lod_status = b_lod_views(owner, v) && b_lod_seal(&b_lod, owner, v) ? 2 : 7;
        else if (b_active && b_lod.state == 3)
        {
            if (b_lod_views(owner, v) && b_lod_finish(&b_lod, owner, v))
                b_lod_status = 4;
            else
            {
                b_lod_status = 9;
                b_fail("LOD finish");
            }
        }
    }
}
static int b_lod_preflight(void)
{
    BLodView v[B_LOD_N];
    u32 owner = B_U32(PSU_B_LOD_OWNER);
    if (!owner)
        return b_lod_status == 6;
    return (b_lod_status == 2 || b_lod_status == 4) && b_lod_views(owner, v) && b_lod_rearm(&b_lod, owner, v);
}
static void b_begin_frame(void)
{
    int was = b_armed;
    b_ordinary_camera_end(1);
    b_camera_attempted = 0;
    b_ord_clear(&b_ordinary);
    b_control_at_frame();
    if (!b_armed)
        was = 0;
    ++b_frame;
    b_armed = b_registered && b_eligible();
    b_active = 0;
    b_consumed = 0;
    b_pace_scope = 0;
    b_group_id = 64;
    b_grid_ready = 0;
    bn_begin();
    bpm_scope_valid = bpm_depth = bpc_depth = bpc_pending_valid = 0;
    if (b_particle_move && (!was || !b_armed || B_U32(PSU_B_TICK) - b_tick != 1u || B_U32(PSU_B_ROOT) != b_root ||
                            render_generation != b_generation))
    {
        bpm_clear(bpm_history);
        bpc_clear(bpc_history);
    }
    bmc_attempts = 0;
    if (b_config_material && (!was || !b_armed || B_U32(PSU_B_TICK) - b_tick != 1u || B_U32(PSU_B_ROOT) != b_root ||
                              render_generation != b_generation))
    {
        buv_clear(buv_history);
        bmc_clear(bmc_clocks, bmc_draws);
    }
    if (b_config_lod_world)
        lw_begin(!was || !b_armed || B_U32(PSU_B_TICK) - b_tick != 1u || B_U32(PSU_B_ROOT) != b_root ||
                 render_generation != b_generation);
    bcs_runtime = b_armed && bcs_research_requested;
    if (!was || !b_armed || B_U32(PSU_B_ROOT) != b_root || render_generation != b_generation)
        b_budget_reset(&b_replay_budget);
    if (!b_armed)
    {
        bcs_frame();
        b_warm = 0;
        b_prev.count = b_curr.count = 0;
        if (was && b_config_model)
            bm_clear(b_model_history);
        return;
    }
    if (!was)
    {
        b_warm = 0;
        b_prev.count = b_curr.count = 0;
        if (b_config_model)
            bm_clear(b_model_history);
    }
    if (b_config_model && was &&
        (B_U32(PSU_B_TICK) - b_tick != 1u || B_U32(PSU_B_ROOT) != b_root || render_generation != b_generation))
        bm_clear(b_model_history);
    if (b_warm < 3)
        ++b_warm;
    b_prev.camera = b_curr.camera;
    b_prev.root = b_curr.root;
    b_prev.tick = b_curr.tick;
    b_prev.frame = b_curr.frame;
    b_prev.count = b_curr.count;
    b_copy(b_prev.view, b_curr.view, 16);
    b_copy(b_prev.projection, b_curr.projection, 16);
    b_curr.count = 0;
    b_tick = B_U32(PSU_B_TICK);
    b_root = B_U32(PSU_B_ROOT);
    b_generation = render_generation;
    b_camera = b_draw_a = b_draw_b = b_presents = b_good = b_extra = b_extra_good = b_font_flushes = b_font_status =
        b_lod_status = 0;
    b_font.valid = b_lod.state = 0;
    bcs_frame();
}
static int b_camera_identity(u32 index, u32 entry, u32 camera)
{
    return index < 10 && B_U32(PSU_B_CAMERA_INDEX) == index && ((volatile u32*)PSU_B_CAMERA_TABLE)[index] == entry &&
           entry && B_U32(entry + 4) == camera;
}
static volatile u32 b_cam_target = PSU_B_CAMERA;
static __declspec(naked) void __cdecl b_submit_camera(u32 camera)
{
    __asm {push esi}
    __asm
    {
        mov esi, [esp + 8]
    }
    __asm {call dword ptr [b_cam_target]}
    __asm
    {
        pop esi
    }
    __asm {ret}
}
static int b_preflight_basic(void)
{
    const u32 *a = *(const u32**)PSU_B_QUEUE_A, *b = *(const u32**)PSU_B_QUEUE_B;
    return b_eligible() && render_generation == b_generation && !render_scene_open &&
           B_U32(PSU_B_TICK) - b_tick == 1u && b_root && B_U32(PSU_B_ROOT) == b_root && b_presents == 1 &&
           b_good == 1 && b_draw_a == 1 && b_draw_b == 1 && B_U32(PSU_B_RENDER_OWNER) && !B_U8(PSU_B_SCENE_FLAG) &&
           B_U8(PSU_B_RENDER_MODE) == 1 && B_U8(PSU_B_RENDER_ENABLE) && !B_U32(PSU_B_TRANSITION) &&
           !(a && (a[0] || a[1])) && !(b && (b[0] || b[1])) && !(B_U32(PSU_B_QUEUE_FLAGS) & 1) && b_font_flushes == 1 &&
           b_font.valid;
}
/* Do not scan the same immutable queue snapshots twice around the slot wait.
   Still validate all bytes and LOD identity immediately before replay, and
   revalidate at the actual native restore/flush boundary. */
static int b_preflight(void)
{
    return b_preflight_basic() && b_tags(0) && b_lod_preflight();
}
/* Profile only frame/slot boundaries; no QPC in individual draw hooks. */
static void b_perf_checkpoint(unsigned stage, TimingTick* stamp)
{
    TimingTick now;
    if (!b_perf.collect)
        return;
    if (!b_clock(&now) || !bperf_span(&b_perf, stage, *stamp, now))
    {
        bperf_reset(&b_perf);
        return;
    }
    *stamp = now;
}
static int b_replay_one(u32 slot)
{
    u32 index, entry, camera, offset, tolerance;
    TimingTick now, deadline, previous, started, perf_stamp = 0;
    float ov[16], oi[16], od[6], pv[16], pi[16], pd[6];
    int predicted = 0;
    if (!b_armed || b_active || b_failed || b_warm < 3 || !b_preflight_basic())
        return 0;
    index = B_U32(PSU_B_CAMERA_INDEX);
    if (index >= 10)
        return 0;
    entry = ((volatile u32*)PSU_B_CAMERA_TABLE)[index];
    if (!entry)
        return 0;
    camera = B_U32(entry + 4);
    if (!camera || camera != b_camera)
        return 0;
    if (b_freq > 0xffffffffu || b_freq < b_config_rate || !b_clock(&now) || now < b_counter)
        return 0;
    offset = b_cadence_offset((u32)b_freq, b_config_rate, b_frame, slot);
    tolerance = b_cadence_late((u32)b_freq, b_config_rate, b_frame, slot);
    if (!offset || b_counter > ~0ULL - offset)
        return 0;
    if (now - b_counter > offset + tolerance)
        return 2;
    if (!b_budget_allow(&b_replay_budget, offset, (u32)(now - b_counter)))
        return 4;
    deadline = b_counter + offset;
    while (!b_cadence_fractional(b_config_rate) && now < deadline)
    {
        previous = now;
        b_sleep(0);
        if (!b_clock(&now) || now < previous)
            return 0;
    }
    if (now - b_counter > offset + tolerance)
        return 2;
    started = now;
    if (b_perf.collect)
        perf_stamp = now;
    if (!b_preflight() || !b_camera_identity(index, entry, camera) || !b_clock(&now) || now < started)
        return 0;
    if (now - b_counter > offset + tolerance)
        return 2;
    if (!b_budget_allow(&b_replay_budget, offset, (u32)(now - b_counter)))
        return 4;
#ifdef PSU_PERF_TRACE
    b_perf.trace.slot = slot;
#endif
    b_slot = slot;
    b_phase = b_cadence_fraction(b_config_rate, b_frame, slot);
    if (b_config_camera && b_prev.count == 1 && b_curr.count == 1 && b_prev.camera == camera &&
        b_curr.camera == camera && b_prev.root == b_root && b_curr.root == b_root && b_curr.tick - b_prev.tick == 1 &&
        b_curr.frame - b_prev.frame == 1 && b_curr.tick == b_tick &&
        b_equal(b_curr.projection, b_prev.projection, 16) &&
        b_equal((const float*)(camera + 0x90), b_curr.projection, 16) &&
        b_equal((const float*)(camera + 0x10), b_curr.view, 16) && !B_U32(camera + 0x130))
    {
        b_copy(ov, (const float*)(camera + 0x10), 16);
        b_copy(oi, (const float*)(camera + 0x50), 16);
        b_copy(od, (const float*)(camera + 0xd0), 6);
        predicted = bca_consistent(ov, oi, od) && bca_predict_at(b_prev.view, ov, pv, pi, pd, b_phase);
    }
    b_budget_grid_wait = 0;
    b_extra = b_extra_good = b_font_status = 0;
    if (bcs_runtime)
        bcsg_replay_begin();
    b_active = 1;
    B_NATIVE(PSU_B_BEGIN);
    B_NATIVE(PSU_B_TARGETS);
    if (predicted &&
        (!b_equal((const float*)(camera + 0x10), ov, 16) || !b_equal((const float*)(camera + 0x50), oi, 16) ||
         !b_equal((const float*)(camera + 0xd0), od, 6)))
        predicted = 0;
    if (predicted)
    {
        b_store((float*)(camera + 0x10), pv, 16);
        b_store((float*)(camera + 0x50), pi, 16);
        b_store((float*)(camera + 0xd0), pd, 6);
    }
    b_submit_camera(camera);
    b_perf_checkpoint(BP_SETUP, &perf_stamp);
    B_NATIVE(PSU_B_DRAW_A);
    if (b_lod.state == 3)
    {
        BLodView v[B_LOD_N];
        u32 owner = B_U32(PSU_B_LOD_OWNER);
        if (b_lod_views(owner, v))
            b_lod_finish(&b_lod, owner, v);
        b_lod_status = 9;
        b_fail("LOD group completion");
    }
    b_perf_checkpoint(BP_DRAW_A, &perf_stamp);
    B_NATIVE(PSU_B_DRAW_B);
    if (b_lod_status != 4 && b_lod_status != 6)
        b_fail("LOD lifecycle");
    b_perf_checkpoint(BP_DRAW_B, &perf_stamp);
    B_NATIVE(PSU_B_RESET);
    b_replay_scene_post();
    B_NATIVE(PSU_B_PRESENT);
    b_perf_checkpoint(BP_PRESENT, &perf_stamp);
    if (predicted)
    {
        if (B_U32(PSU_B_ROOT) == b_root && B_U32(PSU_B_STATE) == 5 && b_camera_identity(index, entry, camera))
        {
            int unchanged = b_equal((const float*)(camera + 0x10), pv, 16) &&
                            b_equal((const float*)(camera + 0x50), pi, 16) &&
                            b_equal((const float*)(camera + 0xd0), pd, 6);
            b_store((float*)(camera + 0x10), ov, 16);
            b_store((float*)(camera + 0x50), oi, 16);
            b_store((float*)(camera + 0xd0), od, 6);
            b_restoring = 1;
            b_submit_camera(camera);
            b_restoring = 0;
            if (!unchanged || !b_equal((const float*)PSU_B_VIEW_GLOBAL, ov, 16))
                b_fail("camera restore");
        }
        else
            b_fail("camera identity changed");
    }
    b_active = 0;
    if (b_extra != 1 || b_extra_good != 1 || b_font_status != 1 || B_U32(PSU_B_TICK) - b_tick != 1u ||
        B_U32(PSU_B_STATE) != 5 || !b_device_ok() || render_generation != b_generation || render_scene_open ||
        B_U8(PSU_B_SCENE_FLAG))
        b_fail("replay completion");
    b_perf_checkpoint(BP_RESTORE, &perf_stamp);
    if (b_clock(&now) && now >= started)
    {
        u32 tick = (u32)b_freq / 60u;
        b_budget_observe_work(&b_replay_budget, now - started, b_budget_grid_wait);
        if (now - b_counter > tick - (u32)b_freq / 1000u)
            ++b_budget_overruns;
    }
    else
        b_budget_observe(&b_replay_budget, (u32)b_freq / 60u);
    return b_failed ? 3 : 1;
}
static __declspec(noinline) void b_replay(void)
{
    u32 slot, n;
    int result;
    TimingTick now;
    if (!b_armed || b_active || b_consumed || b_failed)
        return;
    b_consumed = 1;
    n = b_cadence_slots(b_config_rate, b_frame);
    if (!n)
        return;
    if (b_freq > 0xffffffffu || !b_clock(&now) || now < b_counter)
    {
        b_guard += n;
        return;
    }
    b_budget_begin(&b_replay_budget, (u32)b_freq, now - b_counter > 0xffffffffu ? 0xffffffffu : (u32)(now - b_counter));
    for (slot = 1; slot <= n; slot++)
    {
        result = b_replay_one(slot);
        if (result == 4)
        {
            b_budget_skipped += n - slot + 1;
            b_guard += n - slot + 1;
            break;
        }
        if (result == 1)
            ++b_completed;
        else if (result == 2)
            ++b_late;
        else
            ++b_guard;
        if (b_failed)
        {
            b_guard += n - slot;
            break;
        }
    }
    if (b_failed || ++b_batches % 120u == 0)
        b_log_counts();
}
/* VirtualQuery is resolved lazily on the game thread. Reject unsupported or
   non-contiguous memory instead of following unchecked resource pointers. */
#include "highfps/read_scope.h"
typedef u32(WIN* BPoseQuery)(const void*, BPoseMem*, u32);
static int b_pose_query_region(unsigned a, BPoseMem* m)
{
    static BPoseQuery query;
    HANDLE k;
    if (!query)
    {
        k = GetModuleHandleA("kernel32.dll");
        if (!k)
            return 0;
        query = (BPoseQuery)GetProcAddress(k, "VirtualQuery");
        if (!query)
            return 0;
    }
    bperf_query(&b_perf);
    return query((void*)a, m, sizeof *m) == sizeof *m;
}
static int b_pose_access(u32 a, u32 n, int write)
{
    BPoseMem m;
    return b_read_span(a, n) && b_pose_query_region(a, &m) && b_read_access(&m, a, n, write);
}
static int b_pose_scoped(BReadScope* s, u32 a, u32 n)
{
    return b_read_scoped(s, b_pose_query_region, a, n);
}
static int b_pose_readable(u32 a, u32 n)
{
    return b_pose_access(a, n, 0);
}
#include "highfps/ordinary_camera.inc"
#include "highfps/csd_hierarchy_live.inc"
#include "highfps/csd_submit_live.inc"
#define BCSD_GLYPH_BRIDGE 1
static void bcsg_getter_clear(void);
static void bcsg_getter_accept(const BCSAnchor* a, u32 output);
static void bcsg_candidate_delta(u32 index, const float* delta);
#include "highfps/csd_attachment_live.inc"
#include "highfps/csd_glyph_live.inc"
#undef BCSD_GLYPH_BRIDGE
#include "highfps/csd_receipt_live.inc"
#include "highfps/lod_world.inc"
/* The verified calls use EBX=child, EDI=record byte offset and four cdecl
   arguments. The destination/source matrix arrays are not retained by the
   native multiply loop. Replace just the borrowed source pointer. */
static void b_pose_select(const u32* saved)
{
    u32 child = saved[4], off = saved[0], *stack = (u32*)saved[3], n, clip, table, frames, src, next, i;
    int frame, count, k;
    const u8* rec;
    const u32* c;
    double phase;
    if ((!b_config_lod_pose && !b_config_lod_world) || !b_armed || b_failed || b_lod.state != (b_active ? 3u : 1u) ||
        (b_group_id != 11 && b_group_id != 20))
        return;
    phase = b_visual_phase();
    if (!(phase > 0 && phase < 1))
        return;
    for (i = 0; i < B_LOD_N; i++)
        if (b_lod.a[i].identity == child)
            break;
    if (i == B_LOD_N || off % B_LOD_STRIDE || off / B_LOD_STRIDE >= b_lod.a[i].count)
        goto reject;
    if (!b_pose_readable(child, 0x20))
        goto reject;
    c = (const u32*)child;
    if (c[2] != b_lod.a[i].base || c[2] + off < c[2] || !b_pose_readable(c[2] + off, B_LOD_STRIDE))
        goto reject;
    rec = (const u8*)(c[2] + off);
    if (!b_active && (((const unsigned short*)child)[3] != b_lod.a[i].capacity ||
                      !b_ord_lod_record(&b_lod, B_U32(PSU_B_LOD_OWNER), child, c[2], i, off, rec)))
        goto reject;
    if (lw_draw(stack, i, child, off, rec, phase) && !b_active)
        ++b_ord_world_ok;
    if (!b_config_lod_pose)
        return;
    clip = rec[0x20];
    if (clip >= 128u || clip >= (u32) * (const unsigned short*)(child + 0x14))
        goto reject;
    frame = *(const short*)(rec + 0x22);
    table = c[0x1c / 4];
    if (!table || table + clip * 12u < table || !b_pose_readable(table + clip * 12u, 12))
        goto reject;
    table += clip * 12u;
    count = *(const signed char*)(table + 8);
    k = b_pose_next(frame, count);
    if (k < 0)
        goto reject;
    frames = *(const u32*)(table + 4);
    if (!b_pose_readable(frames, (u32)count * 4u))
        goto reject;
    src = ((const u32*)frames)[frame];
    next = ((const u32*)frames)[k];
    n = stack[5];
    if (src != stack[4] || !n || n > B_POSE_MAX || !b_pose_readable(src, n * 64u) || !b_pose_readable(next, n * 64u))
        goto reject;
    if (!b_pose_cached_at(b_pose_cache, b_frame, src, next, (const float*)src, (const float*)next, b_pose_scratch, n,
                          phase))
        goto reject;
    stack[4] = (u32)b_pose_scratch;
    ++b_pose_ok;
    b_pose_bones += n;
    if (!b_active)
        ++b_ord_pose_ok;
    return;
reject:
    if (b_config_lod_pose)
        ++b_pose_reject;
    if (b_config_lod_world)
        ++lw_rejected;
}
#include "highfps/native_probe.inc"
#include "highfps/live_controls.inc"
/* Original NN calls borrow the source pointer for this draw only.
   A duplicate with differing pose invalidates that identity for this tick. */
static void b_model_select(const u32* saved)
{
    u32 *stack = (u32*)saved[3], site = stack[1] - 5u, type, n;
    BModelKey key;
    const float* m;
    float* prediction;
    double phase;
    int observed = 1;
    if (!b_armed || b_failed || (!b_config_model && !b_config_native_smooth) || b_group_id >= 64u)
        return;
    if (site == PSU_B_MODEL_PALETTE_A_SITE || site == PSU_B_MODEL_PALETTE_B_SITE)
        type = 1;
    else if (site == PSU_B_MODEL_RIGID_A_SITE || site == PSU_B_MODEL_RIGID_B_SITE)
        type = 0;
    else
        return;
    key.model = stack[2];
    key.source = stack[3];
    key.aux = stack[4];
    key.route = site;
    key.group = b_group_id;
    key.root = b_root;
    BReadScope scope;
    b_read_begin(&scope);
    if (!b_pose_scoped(&scope, key.model, 0x38u))
        goto reject;
    n = type ? *(const u32*)(key.model + 0x34) : 1u;
    key.n = n;
    if (!n || n > B_MODEL_BONES || !b_pose_scoped(&scope, key.source, n * 64u))
        goto reject;
    phase = b_visual_phase();
    m = (const float*)key.source;
    /* Observe authoritative bytes before selecting any private palette,
       including when the native curve path will take precedence. */
    if (!b_active && b_config_model)
    {
        observed = bm_observe(b_model_history, &key, b_frame, m);
        if (observed)
            ++b_model_observed[type];
        else
            ++b_model_rejected[type];
    }
    if (type && bn_draw_select(&key, stack, phase))
        return;
    if (!b_config_model || !observed || !(phase > 0 && phase < 1))
        return;
    prediction = bm_replay_at(b_model_history, &key, b_frame, m, phase);
    if (!prediction)
        goto reject;
    if (!bm_same(m, prediction, n * 16u))
    {
        stack[3] = (u32)prediction;
        ++b_model_applied[type];
        b_model_bones += n;
        if (!b_active)
            ++b_ord_model_ok[type];
    }
    return;
reject:
    ++b_model_rejected[type];
}
/* Stock material texture upload borrows a synchronous cdecl array.
   Require the default material callback and matching current material pair. */
#include "highfps/material_curve.inc"
static void b_material_select(const u32* saved)
{
    u32 *stack = (u32*)saved[3], pair = B_U32(PSU_B_MATERIAL_PAIR), model = B_U32(PSU_B_MATERIAL_MODEL), mat;
    BUVKey k;
    const u32* curve;
    double phase;
    u32 slot;
    int observed = 1, curve_observed = 1;
    if (!b_config_material || !b_armed || b_failed || b_group_id >= 64u || B_U32(PSU_B_MATERIAL_CALLBACK))
        return;
    k.count = stack[2];
    k.flags = stack[3];
    k.source = stack[4];
    k.type = stack[5];
    k.material = pair;
    k.model = model;
    k.root = b_root;
    BReadScope scope;
    b_read_begin(&scope);
    if (!buv_valid(&k) || !b_pose_scoped(&scope, pair, 8) || !b_pose_scoped(&scope, model, 0x18) ||
        !b_pose_scoped(&scope, k.source, k.count * 32u))
        goto reject;
    mat = B_U32(pair + 4);
    if (!b_pose_scoped(&scope, mat, 0x20) || B_U32(mat + 0x10) != k.source || B_U32(mat) != k.flags ||
        B_U32(pair) != k.type || (k.type & 15u) != k.count)
        goto reject;
    phase = b_visual_phase();
    if (!b_active)
    {
        curve_observed = bmc_observe(bmc_draws, b_frame, pair, k.source, k.count, model, (const u32*)k.source);
        observed = buv_observe(buv_history, &k, b_frame, (const u32*)k.source);
        if (observed)
            ++buv_observed;
        else
            ++buv_rejected;
    }
    if (!(phase > 0 && phase < 1))
        return;
    slot = b_active ? b_slot : b_visual_ordinary_slot(b_config_rate, b_frame);
    curve =
        curve_observed ? bmc_replay(bmc_draws, b_frame, pair, k.source, k.count, model, slot, (const u32*)k.source) : 0;
    if (curve)
    {
        if (!bmc_eq(curve, (const u32*)k.source, k.count * 8u))
        {
            stack[4] = (u32)curve;
            ++bmc_applied;
            if (!b_active)
                ++b_ord_curve_ok;
        }
        return;
    }
    if (!observed)
        return;
    if (buv_predict(buv_history, &k, b_frame, (const u32*)k.source, phase, buv_scratch))
    {
        stack[4] = (u32)buv_scratch;
        ++buv_applied;
        if (!b_active)
            ++b_ord_uv_ok;
        return;
    }
reject:
    ++buv_rejected;
}
/* The update call has ECX=effect and EBP=emitter; EBP survives RET 4.
   Capture the pending increment before the callee consumes it. */
static int b_particle_update_key(BPCKey* k, u32 emitter, u32 effect)
{
    BReadScope scope;
    b_read_begin(&scope);
    if (!b_pose_scoped(&scope, emitter, 0x28) || !b_pose_scoped(&scope, effect, 0x118) ||
        B_U32(emitter + 0x20) != effect)
        return 0;
    k->emitter = emitter;
    k->effect = effect;
    k->descriptor = B_U32(emitter + 0x24);
    k->renderer = B_U32(effect + 0x108);
    k->start = B_U32(effect + 0xf0);
    k->root = b_root;
    return 1;
}
static void b_particle_update(u32 id, const u32* saved)
{
    BPCKey k;
    if (id == 74)
    {
        ++bpc_depth;
        if (bpc_depth != 1u)
        {
            bpc_pending_valid = 0;
            return;
        }
        bpc_pending_valid = 0;
        if (!b_particle_move || !b_armed || b_failed)
            return;
        if (b_active)
        {
            b_fail("particle update during replay");
            return;
        }
        if (!b_particle_update_key(&k, saved[2], saved[6]))
            return;
        bpc_pending = k;
        bpc_pending_valid = bpc_begin(bpc_history, &k, b_frame, B_U32(k.effect + 0x104), B_U32(k.effect + 0xf8));
        return;
    }
    if (bpc_depth == 1u && bpc_pending_valid && b_particle_update_key(&k, saved[2], bpc_pending.effect) &&
        bpc_same(&k, &bpc_pending) &&
        bpc_finish(bpc_history, &k, b_frame, B_U32(k.effect + 0x104), B_U32(k.effect + 0xf8)))
        ++bpc_verified;
    bpc_pending_valid = 0;
    if (bpc_depth)
        --bpc_depth;
}
static void b_particle_record(const u32* saved)
{
    const u32* stack = (const u32*)saved[3];
    BPAKey k;
    u32 obj, state[BPA_WORDS];
    ++bpm_depth;
    bpm_scope_valid = 0;
    if (bpm_depth != 1u || (!b_particle_audit && !b_particle_move) || !b_armed || b_failed)
        return;
    k.emitter = saved[1];
    k.effect = saved[6];
    k.attachment = stack[2];
    k.pass = stack[3];
    k.site = stack[1] - 5u;
    k.root = b_root;
    k.descriptor = 0;
    BReadScope scope;
    b_read_begin(&scope);
    if (!b_pose_scoped(&scope, k.emitter, 0x58) || !b_pose_scoped(&scope, k.effect, 0x118) || k.attachment != saved[0])
        goto unknown;
    obj = k.emitter;
    if (k.site == PSU_B_PARTICLE_C_SITE)
    {
        obj = B_U32(obj + 0x54);
        if (!b_pose_scoped(&scope, obj, 0x28))
            goto unknown;
    }
    if (B_U32(obj + 0x20) != k.effect)
        goto unknown;
    k.descriptor = B_U32(obj + 0x24);
    state[0] = B_U32(k.effect + 0xf0);
    state[1] = B_U32(k.effect + 0x104);
    state[2] = B_U32(k.effect + 0x108);
    state[3] = B_U32(k.effect + 0x110);
    state[4] = B_U32(k.effect + 0x114);
    if (b_particle_audit)
        bpa_observe(bpa_history, &bpa_counts, &k, b_frame, b_active, state);
    if (b_particle_move && k.descriptor && k.pass <= 1u && state[2])
    {
        BPCKey update = {obj, k.effect, k.descriptor, state[2], state[0], b_root};
        u32 step = bpc_step(bpc_history, &update, b_frame, state[1]);
        if (!step)
        {
            ++bpc_unverified;
            return;
        }
        bpm_context.effect = k;
        bpm_context.renderer = state[2];
        bpm_context.start = state[0];
        bpm_context.step = step;
        bpm_clock = state[1];
        bpm_scope_valid = 1;
    }
    return;
unknown:
    if (b_particle_audit)
        bpa_observe(bpa_history, &bpa_counts, &k, b_frame, b_active, 0);
}
static void b_particle_end(void)
{
    if (bpm_depth)
        --bpm_depth;
    bpm_scope_valid = 0;
}
/* Modes 2/4 copy XYZ/color[/UV] records synchronously into native buffers.
   The stock callback chooses the layout; never modify its source storage. */
static void b_particle_vertices(const u32* saved)
{
    u32 *stack = (u32*)saved[3], mode;
    BPMKey k;
    double phase;
    if (!b_particle_move || !b_armed || b_failed || bpm_depth != 1u || !bpm_scope_valid)
        return;
    mode = B_U32(PSU_B_PARTICLE_VERTEX_MODE);
    if (stack[2] != 1u || (mode != 2u && mode != 4u))
        return;
    k = bpm_context;
    k.source = stack[3];
    k.count = stack[4];
    k.stride = mode == 2u ? 4u : 6u;
    if (!bpm_valid(&k) || !b_pose_readable(k.source, k.count * k.stride * 4u))
    {
        ++bpm_rejected;
        return;
    }
    phase = b_visual_phase();
    if (!b_active && !bpm_observe(bpm_history, &k, b_frame, bpm_clock, (const u32*)k.source))
        return;
    if (!(phase > 0 && phase < 1))
        return;
    if (bpm_predict(bpm_history, &k, b_frame, bpm_clock, (const u32*)k.source, phase, bpm_scratch))
    {
        stack[3] = (u32)bpm_scratch;
        ++bpm_applied;
        if (!b_active)
            ++b_ord_particle_ok;
        return;
    }
    ++bpm_rejected;
}
static __declspec(noinline) void __cdecl b_record(u32 id, const u32* saved)
{
    u32 err = GetLastError(), tid;
#ifdef PSU_PERF_TRACE
    BPHToken hook;
    TimingTick hook_start = 0, hook_end = 0;
    int hook_ok = 0;
    hook.outer = 0;
#endif
    if (id == 12 && !b_resolve())
        goto done;
    if (!b_thread_id)
        goto done;
    tid = b_thread_id();
    if (id == 12 && !b_owner)
        b_owner = tid;
    if (tid != b_owner || !b_owner || b_restoring)
        goto done;
#ifdef PSU_PERF_TRACE
    if (b_perf.trace.armed && b_perf.valid)
    {
        unsigned phase = b_perf.in_replay != 0;
        bph_enter(&b_perf.trace.hooks, &hook, id, phase, b_perf.queries[phase]);
        if (hook.sample)
        {
            hook_ok = b_clock(&hook_start) != 0;
            SetLastError(err);
        }
    }
#endif
    if (id == 12)
    {
        b_begin_frame();
        goto done;
    }
    if (id == 8)
    {
        b_replay();
        goto done;
    }
    if (id == 56)
    {
        b_pace_scope = 1;
        goto done;
    }
    if (id == 57)
    {
        b_pace_scope = 0;
        goto done;
    }
    if (id == 58)
    {
        b_pose_select(saved);
        goto done;
    }
    if (id == 59)
    {
        b_model_select(saved);
        goto done;
    }
    if (id >= 60 && id <= 67)
    {
        bn_record(id, saved);
        goto done;
    }
    if (id == 68 || id == 69)
    {
        lw_producer(id, saved);
        goto done;
    }
    if (id == 70)
    {
        b_material_select(saved);
        goto done;
    }
    if (id == 71)
    {
        b_particle_record(saved);
        goto done;
    }
    if (id == 72)
    {
        b_particle_end();
        goto done;
    }
    if (id == 73)
    {
        b_particle_vertices(saved);
        goto done;
    }
    if (id == 74 || id == 75)
    {
        b_particle_update(id, saved);
        goto done;
    }
    if (id == 76)
    {
        bmc_after((const u32*)saved[3] + 2);
        goto done;
    }
    if (id == 77)
    {
        b_ordinary_camera_end(1);
        goto done;
    }
    if (id == 78)
    {
        if (!b_active)
        {
            b_ordinary_camera_end(0);
            b_ord_clear(&b_ordinary);
        }
        goto done;
    }
    if (id >= 79 && id <= 84)
    {
        bcs_record(id, saved);
        goto done;
    }
    if (id == 85 || id == 86)
    {
        bcsh_cast(id, saved);
        goto done;
    }
    if (id == 87)
    {
        bcs_record(id, saved);
        goto done;
    }
    if (id >= 88 && id <= 91)
    {
        bcsv_vertex(id, saved);
        goto done;
    }
    if (id == 92 || id == 93)
    {
        bcsa_getter(id, saved);
        goto done;
    }
    if (!b_armed)
        goto done;
    if (id == 13 && !b_active)
    {
        b_ordinary_camera_end(1);
        b_camera = saved[1];
        if (b_camera)
        {
            ++b_curr.count;
            b_curr.camera = b_camera;
            b_curr.root = b_root;
            b_curr.tick = B_U32(PSU_B_TICK);
            b_curr.frame = b_frame;
            b_copy(b_curr.view, (const float*)(b_camera + 0x10), 16);
            b_copy(b_curr.projection, (const float*)(b_camera + 0x90), 16);
        }
    }
    else if (id == 16 && !b_active)
    {
        ++b_draw_a;
        b_ordinary_begin();
    }
    else if (id == 17 && !b_active)
    {
        b_ordinary_camera_end(1);
        b_ord_clear(&b_ordinary);
        ++b_draw_b;
    }
    else if (id == 20)
    {
        b_group_id = saved[0];
        b_ordinary_camera_group(b_group_id);
        if (b_group_id == 11 || b_group_id == 21)
            b_lod_group(b_group_id);
    }
    else if (id == 40 && (saved[7] & 0x80000000u))
        b_fail("native vertex lock");
    else if (id == 11)
    {
        u32* f = (u32*)saved[6];
        if (!b_active)
        {
            ++b_font_flushes;
            if (b_font_flushes == 1 && b_font_save(&b_font, (u32)f, f, (const u32*)f[18]))
                b_tags(1);
            else
                b_font.valid = 0;
        }
        else
        {
            if (b_font_status)
                b_font_status = 5;
            else if (!b_tags(0))
                b_font_status = 6;
            else
                b_font_status = b_font_restore(&b_font, (u32)f, f, (const u32*)f[18]);
            if (b_font_status != 1)
                b_fail("font restore");
        }
    }
done:
#ifdef PSU_PERF_TRACE
    if (hook.outer && hook.epoch == b_perf.trace.hooks.epoch && b_perf.trace.hooks.active)
    {
        if (hook.sample && hook_ok)
            hook_ok = b_clock(&hook_end) != 0;
        bph_leave(&b_perf.trace.hooks, &hook, b_perf.queries[hook.phase], hook_ok, hook_start, hook_end);
    }
#endif
    SetLastError(err);
}
/* All engine entry adapters preserve flags, integer regs, x87 and SSE.
   The shared timing observer is a C call, but its replay uses the same
   preserved-state wrapper as the original B3.4 upper pacing hook. */
#define B_SAVE(id)                                                                                                     \
    __asm {pushfd}                                                                                                     \
    __asm                                                                                                              \
    {                                                                                                                  \
        pushad                                                                                                         \
    }                                                                                                                  \
    __asm {mov ebx,esp}                                                                                                 \
    __asm {sub esp, 528} __asm {and esp, 0xfffffff0} __asm                                                             \
    {                                                                                                                  \
        fxsave[esp]                                                                                                    \
    }                                                                                                                  \
    __asm {cld}                                                                                                        \
    __asm                                                                                                              \
    {                                                                                                                  \
        push ebx                                                                                                       \
    }                                                                                                                  \
    __asm {push id}                                                                                                     \
    __asm                                                                                                              \
    {                                                                                                                  \
        call b_record                                                                                                  \
    }                                                                                                                  \
    __asm {add esp,8}                                                                                                   \
    __asm                                                                                                              \
    {                                                                                                                  \
        fxrstor[esp]                                                                                                   \
    }                                                                                                                  \
    __asm {mov esp,ebx}                                                                                                 \
    __asm                                                                                                              \
    {                                                                                                                  \
        popad                                                                                                          \
    }                                                                                                                  \
    __asm {popfd}
#define B_STUB(name, id, target)                                                                                       \
    static volatile u32 name##_target = target;                                                                        \
    static __declspec(naked) void name(void)                                                                           \
    {                                                                                                                  \
        B_SAVE(id) __asm                                                                                               \
        {                                                                                                              \
            jmp dword ptr[name##_target]                                                                               \
        }                                                                                                              \
    }
B_STUB(hook_highfps_frame, 12, PSU_B_FRAME)
static volatile u32 hook_highfps_camera_target = PSU_B_CAMERA;
static __declspec(naked) void hook_highfps_camera(void)
{
    __asm {
        pushfd
        cmp dword ptr [b_armed],0
        jne armed_path
        popfd
        jmp dword ptr [hook_highfps_camera_target]
    armed_path:
        popfd
    }
    B_SAVE(13) __asm
    {
        jmp dword ptr[hook_highfps_camera_target]
    }
}
/* Draw A takes no explicit arguments and returns with RET. Preserve both
   entry and return register/FPU/flags images while closing the visual lease. */
static volatile u32 b_draw_a_target = PSU_B_DRAW_A;
static __declspec(naked) void hook_highfps_draw_a(void)
{
    B_SAVE(16) __asm {call dword ptr[b_draw_a_target]} B_SAVE(78) __asm
    {
        ret
    }
}
/* Native view/projection writers take precedence. Displaced instructions
   must execute after restoring the lease, including pointer loads. */
static volatile u32 b_view_next = PSU_B_CAM_VIEW_SET + 5, b_proj_next = PSU_B_CAM_PROJ_SET + 5;
static __declspec(naked) void hook_highfps_view_set(void)
{
    B_SAVE(77)
    __asm {mov eax,[esp+4]}
    __asm
    {
        push eax
    }
    __asm {jmp dword ptr [b_view_next]}
}
static __declspec(naked) void hook_highfps_proj_set(void)
{
    B_SAVE(77)
    __asm {mov eax,dword ptr ds:[PSU_B_CAM_LIGHT_DEVICE]}
    __asm
    {
        jmp dword ptr[b_proj_next]
    }
}
static volatile u32 bcs_eval_target = PSU_B_CSD_EVAL, bcs_channel_target = PSU_B_CSD_CHANNEL,
                    bcs_join_next = PSU_B_CSD_CLOCK_JOIN + 6;
static __declspec(naked) void hook_highfps_csd_eval(void)
{
    __asm {
        pushfd
        cmp dword ptr [bcs_runtime],0
        jne csd_run
        popfd
        jmp dword ptr [bcs_eval_target]
    csd_run:
        popfd
    }
    B_SAVE(79)
    __asm {push dword ptr [esp+24]}
    __asm
    {
        push dword ptr[esp + 24]
    }
    __asm {push dword ptr [esp+24]}
    __asm
    {
        push dword ptr[esp + 24]
    }
    __asm {push dword ptr [esp+24]}
    __asm
    {
        push dword ptr[esp + 24]
    }
    __asm {call dword ptr [bcs_eval_target]}
    __asm {lea esp, [esp + 24]} B_SAVE(80) __asm
    {
        ret
    }
}
static __declspec(naked) void hook_highfps_csd_join(void)
{
    __asm {
        pushfd
        cmp dword ptr [bcs_runtime],0
        jne csd_run
        popfd
        mov eax,[esi+0xbc]
        jmp dword ptr [bcs_join_next]
    csd_run:
        popfd
    }
    B_SAVE(81)
    __asm {mov eax,[esi+0xbc]}
    __asm
    {
        jmp dword ptr[bcs_join_next]
    }
}
static volatile u32 bcs_draw_target = PSU_B_CSD_DRAW;
static __declspec(naked) void hook_highfps_csd_draw(void)
{
    __asm {
        pushfd
        cmp dword ptr [bcs_runtime],0
        jne csd_run
        popfd
        jmp dword ptr [bcs_draw_target]
    csd_run:
        popfd
    }
    B_SAVE(82)
    __asm {push dword ptr [esp+16]}
    __asm
    {
        push dword ptr[esp + 16]
    }
    __asm {push dword ptr [esp+16]}
    __asm
    {
        push dword ptr[esp + 16]
    }
    __asm {call dword ptr [bcs_draw_target]}
    __asm {lea esp, [esp + 16]} B_SAVE(87) __asm
    {
        ret
    }
}
static volatile u32 hook_highfps_csd_textured_next = PSU_B_CSD_SUBMIT_TEXTURED + 6;
static __declspec(naked) void hook_highfps_csd_textured(void)
{
    __asm {
        pushfd
        cmp dword ptr [bcsv_enabled],0
        jne enabled
        popfd
        push ecx
        mov ecx,eax
        call dword ptr [edx+0x14]
        jmp dword ptr [hook_highfps_csd_textured_next]
    enabled:
        popfd
    }
    B_SAVE(88)
    __asm {push ecx}
    __asm
    {
        mov ecx, eax
    }
    __asm {call dword ptr [edx+0x14]}
    __asm
    {
        jmp dword ptr[hook_highfps_csd_textured_next]
    }
}

static volatile u32 hook_highfps_csd_plain_next = PSU_B_CSD_SUBMIT_PLAIN + 6;
static __declspec(naked) void hook_highfps_csd_plain(void)
{
    __asm {
        pushfd
        cmp dword ptr [bcsv_enabled],0
        jne enabled
        popfd
        push ecx
        mov ecx,eax
        call dword ptr [edx+0x20]
        jmp dword ptr [hook_highfps_csd_plain_next]
    enabled:
        popfd
    }
    B_SAVE(89)
    __asm {push ecx}
    __asm
    {
        mov ecx, eax
    }
    __asm {call dword ptr [edx+0x20]}
    __asm
    {
        jmp dword ptr[hook_highfps_csd_plain_next]
    }
}

static volatile u32 hook_highfps_csd_multi_next = PSU_B_CSD_SUBMIT_MULTI + 6;
static __declspec(naked) void hook_highfps_csd_multi(void)
{
    __asm {
        pushfd
        cmp dword ptr [bcsv_enabled],0
        jne enabled
        popfd
        push ecx
        mov ecx,eax
        call dword ptr [edx+0x14]
        jmp dword ptr [hook_highfps_csd_multi_next]
    enabled:
        popfd
    }
    B_SAVE(90)
    __asm {push ecx}
    __asm
    {
        mov ecx, eax
    }
    __asm {call dword ptr [edx+0x14]}
    __asm
    {
        jmp dword ptr[hook_highfps_csd_multi_next]
    }
}

static volatile u32 hook_highfps_csd_compact_next = PSU_B_CSD_SUBMIT_COMPACT + 6;
static __declspec(naked) void hook_highfps_csd_compact(void)
{
    __asm {
        pushfd
        cmp dword ptr [bcsv_enabled],0
        jne enabled
        popfd
        push ecx
        mov ecx,eax
        call dword ptr [edx+0x20]
        jmp dword ptr [hook_highfps_csd_compact_next]
    enabled:
        popfd
    }
    B_SAVE(91)
    __asm {push ecx}
    __asm
    {
        mov ecx, eax
    }
    __asm {call dword ptr [edx+0x20]}
    __asm
    {
        jmp dword ptr[hook_highfps_csd_compact_next]
    }
}

static __declspec(naked) void hook_highfps_csd_channel(void)
{
    __asm {
        pushfd
        cmp dword ptr [bcs_channel_enabled],0
        jne csd_enabled
        popfd
        jmp dword ptr [bcs_channel_target]
    csd_enabled:
        popfd
    }
    B_SAVE(83)
    __asm {push dword ptr [esp+16]}
    __asm
    {
        push dword ptr[esp + 16]
    }
    __asm {push dword ptr [esp+16]}
    __asm
    {
        push dword ptr[esp + 16]
    }
    __asm {call dword ptr [bcs_channel_target]}
    __asm {lea esp, [esp + 16]} B_SAVE(84) __asm
    {
        ret
    }
}
static volatile u32 bcsh_target = PSU_B_CSD_CAST;
static __declspec(naked) void hook_highfps_csd_cast(void)
{
    __asm {
        pushfd
        cmp dword ptr [bcs_runtime],0
        jne csd_run
        popfd
        jmp dword ptr [bcsh_target]
    csd_run:
        popfd
    }
    B_SAVE(85)
    __asm {push dword ptr [esp+28]}
    __asm
    {
        push dword ptr[esp + 28]
    }
    __asm {push dword ptr [esp+28]}
    __asm
    {
        push dword ptr[esp + 28]
    }
    __asm {push dword ptr [esp+28]}
    __asm
    {
        push dword ptr[esp + 28]
    }
    __asm {push dword ptr [esp+28]}
    __asm
    {
        call dword ptr[bcsh_target]
    }
    __asm {lea esp,[esp+28]}
    B_SAVE(86) __asm
    {
        ret
    }
}
static volatile u32 bcsa_target = PSU_B_CSD_ANCHOR_INNER;
static __declspec(naked) void hook_highfps_csd_anchor(void)
{
    __asm {
        pushfd
        cmp dword ptr [bcs_runtime],0
        jne csd_run
        popfd
        jmp dword ptr [bcsa_target]
    csd_run:
        popfd
    }
    B_SAVE(92)
    __asm {push dword ptr [esp+4]}
    __asm {call dword ptr[bcsa_target]} B_SAVE(93) __asm {ret 4}
}
static volatile u32 hook_highfps_draw_b_target = PSU_B_DRAW_B;
static __declspec(naked) void hook_highfps_draw_b(void)
{
    __asm {
        pushfd
        cmp dword ptr [b_armed],0
        jne armed_path
        popfd
        jmp dword ptr [hook_highfps_draw_b_target]
    armed_path:
        popfd
    }
    B_SAVE(17) __asm
    {
        jmp dword ptr[hook_highfps_draw_b_target]
    }
}
static volatile u32 hook_highfps_font_target = PSU_B_FONT;
static __declspec(naked) void hook_highfps_font(void)
{
    __asm {
        pushfd
        cmp dword ptr [b_armed],0
        jne armed_path
        popfd
        jmp dword ptr [hook_highfps_font_target]
    armed_path:
        popfd
    }
    B_SAVE(11) __asm
    {
        jmp dword ptr[hook_highfps_font_target]
    }
}
static volatile u32 hook_highfps_lod_pose_target = PSU_B_LOD_PALETTE;
static __declspec(naked) void hook_highfps_lod_pose(void)
{
    __asm {
        pushfd
        cmp dword ptr [b_armed],0
        jne armed_path
        popfd
        jmp dword ptr [hook_highfps_lod_pose_target]
    armed_path:
        popfd
    }
    B_SAVE(58) __asm
    {
        jmp dword ptr[hook_highfps_lod_pose_target]
    }
}
static volatile u32 hook_highfps_model_palette_a_target = PSU_B_MODEL_PALETTE_A;
static __declspec(naked) void hook_highfps_model_palette_a(void)
{
    __asm {
        pushfd
        cmp dword ptr [b_armed],0
        jne armed_path
        popfd
        jmp dword ptr [hook_highfps_model_palette_a_target]
    armed_path:
        popfd
    }
    B_SAVE(59) __asm
    {
        jmp dword ptr[hook_highfps_model_palette_a_target]
    }
}
static volatile u32 hook_highfps_model_palette_b_target = PSU_B_MODEL_PALETTE_B;
static __declspec(naked) void hook_highfps_model_palette_b(void)
{
    __asm {
        pushfd
        cmp dword ptr [b_armed],0
        jne armed_path
        popfd
        jmp dword ptr [hook_highfps_model_palette_b_target]
    armed_path:
        popfd
    }
    B_SAVE(59) __asm
    {
        jmp dword ptr[hook_highfps_model_palette_b_target]
    }
}
static volatile u32 hook_highfps_model_rigid_a_target = PSU_B_MODEL_RIGID_A;
static __declspec(naked) void hook_highfps_model_rigid_a(void)
{
    __asm {
        pushfd
        cmp dword ptr [b_armed],0
        jne armed_path
        popfd
        jmp dword ptr [hook_highfps_model_rigid_a_target]
    armed_path:
        popfd
    }
    B_SAVE(59) __asm
    {
        jmp dword ptr[hook_highfps_model_rigid_a_target]
    }
}
static volatile u32 hook_highfps_model_rigid_b_target = PSU_B_MODEL_RIGID_B;
static __declspec(naked) void hook_highfps_model_rigid_b(void)
{
    __asm {
        pushfd
        cmp dword ptr [b_armed],0
        jne armed_path
        popfd
        jmp dword ptr [hook_highfps_model_rigid_b_target]
    armed_path:
        popfd
    }
    B_SAVE(59) __asm
    {
        jmp dword ptr[hook_highfps_model_rigid_b_target]
    }
}
static volatile u32 b_motion_eval_target = PSU_B_MOTION_EVAL;
static __declspec(naked) void hook_highfps_motion_eval(void)
{
    B_SAVE(60)
    __asm {
        pushfd
        cmp dword ptr [bn_eval_wrap],0
        jne probe_call
        popfd
        jmp dword ptr [b_motion_eval_target]
    probe_call:
        popfd
        push dword ptr [esp+16]
        push dword ptr [esp+16]
        push dword ptr [esp+16]
        push dword ptr [esp+16]
        call dword ptr [b_motion_eval_target]
        lea esp,[esp+16]
    }
    B_SAVE(61) __asm
    {
        ret
    }
}
static volatile u32 b_motion_build_target = PSU_B_MOTION_BUILD;
static __declspec(naked) void hook_highfps_motion_build(void)
{
    B_SAVE(63)
    __asm {
        pushfd
        cmp dword ptr [bn_build_wrap],0
        jne probe_call
        popfd
        jmp dword ptr [b_motion_build_target]
    probe_call:
        popfd
        push dword ptr [esp+16]
        push dword ptr [esp+16]
        push dword ptr [esp+16]
        push dword ptr [esp+16]
        call dword ptr [b_motion_build_target]
        lea esp,[esp+16]
    }
    B_SAVE(64) __asm
    {
        ret
    }
}
static volatile u32 b_motion_palette_target = PSU_B_MOTION_PALETTE;
static __declspec(naked) void hook_highfps_motion_palette(void)
{
    B_SAVE(66)
    __asm {
        pushfd
        cmp dword ptr [bn_palette_wrap],0
        jne probe_call
        popfd
        jmp dword ptr [b_motion_palette_target]
    probe_call:
        popfd
        push dword ptr [esp+16]
        push dword ptr [esp+16]
        push dword ptr [esp+16]
        push dword ptr [esp+16]
        call dword ptr [b_motion_palette_target]
        lea esp,[esp+16]
    }
    B_SAVE(67) __asm
    {
        ret
    }
}
B_STUB(hook_highfps_motion_work, 62, PSU_B_MOTION_WORK)
B_STUB(hook_highfps_motion_node, 62, PSU_B_MOTION_NODE)
B_STUB(hook_highfps_motion_alt, 65, PSU_B_MOTION_ALT)
static volatile u32 bmc_target = PSU_B_MATERIAL_EVAL;
static __declspec(naked) void hook_highfps_material_eval(void)
{
    __asm {
        pushfd
        cmp dword ptr [b_armed],0
        je disabled
        cmp dword ptr [b_config_material],0
        jne enabled
    disabled:
        popfd
        jmp dword ptr [bmc_target]
    enabled:
        popfd
        push dword ptr [esp+16]
        push dword ptr [esp+16]
        push dword ptr [esp+16]
        push dword ptr [esp+16]
        call dword ptr [bmc_target]
        lea esp,[esp+16]
    }
    B_SAVE(76) __asm
    {
        ret
    }
}
static volatile u32 buv_target = PSU_B_MATERIAL_TEXTURE;
static __declspec(naked) void hook_highfps_material(void)
{
    __asm {
        pushfd
        cmp dword ptr [b_armed],0
        je disabled
        cmp dword ptr [b_config_material],0
        jne enabled
    disabled:
        popfd
        jmp dword ptr [buv_target]
    enabled:
        popfd
    }
    B_SAVE(70) __asm
    {
        jmp dword ptr[buv_target]
    }
}
static volatile u32 bpa_target = PSU_B_PARTICLE_DRAW;
static __declspec(naked) void hook_highfps_particle(void)
{
    __asm {
        pushfd
        cmp dword ptr [b_particle_audit],0
        jne enabled
        cmp dword ptr [b_particle_move],0
        jne enabled
        popfd
        jmp dword ptr [bpa_target]
    enabled:
        popfd
    }
    B_SAVE(71)
    __asm {
        push dword ptr [esp+8]
        push dword ptr [esp+8]
        call dword ptr [bpa_target]
    }
    B_SAVE(72) __asm {ret 8}
}
static volatile u32 bpc_target = PSU_B_PARTICLE_UPDATE;
static __declspec(naked) void hook_highfps_particle_update(void)
{
    __asm {
        pushfd
        cmp dword ptr [b_particle_move],0
        jne enabled
        popfd
        jmp dword ptr [bpc_target]
    enabled:
        popfd
    }
    B_SAVE(74)
    __asm {
        push dword ptr [esp+4]
        call dword ptr [bpc_target]
    }
    B_SAVE(75) __asm {ret 4}
}
static volatile u32 bpm_target = PSU_B_PARTICLE_VERTEX_SUBMIT;
static __declspec(naked) void hook_highfps_particle_vertices(void)
{
    __asm {
        pushfd
        cmp dword ptr [b_particle_move],0
        jne enabled
        popfd
        jmp dword ptr [bpm_target]
    enabled:
        popfd
    }
    B_SAVE(73) __asm
    {
        jmp dword ptr[bpm_target]
    }
}
static volatile u32 lw_producer_target = PSU_B_LOD_ACTOR_PRODUCER;
static __declspec(naked) void hook_highfps_lod_actor(void)
{
    __asm {
        pushfd
        cmp dword ptr [b_config_lod_world],0
        je disabled
        cmp dword ptr [b_active],0
        je enabled
    disabled:
        popfd
        jmp dword ptr [lw_producer_target]
    enabled:
        popfd
    }
    B_SAVE(68)
    __asm {
        push dword ptr [esp+16]
        push dword ptr [esp+16]
        push dword ptr [esp+16]
        push dword ptr [esp+16]
        call dword ptr [lw_producer_target]
    }
    B_SAVE(69)
    __asm {ret 16}
}
static volatile u32 b_pace_target = PSU_B_PACE;
static __declspec(naked) void hook_highfps_pace_scope(void)
{
    B_SAVE(56) __asm {call dword ptr[b_pace_target]} B_SAVE(57) __asm
    {
        ret
    }
}
static volatile u32 b_group_fall = PSU_B_GROUP_FALL, b_group_taken = PSU_B_GROUP_TAKEN, b_lock_next = PSU_B_LOCK_NEXT;
static __declspec(naked) void hook_highfps_group(void)
{
    __asm {
        pushfd
        cmp dword ptr [b_armed],0
        jne armed_path
        popfd
        cmp edi,0x40
        jge inactive_taken
        jmp dword ptr [b_group_fall]
    inactive_taken:
        jmp dword ptr [b_group_taken]
    armed_path:
        popfd
    }
    B_SAVE(20)
    __asm {
        cmp edi,0x40
        jge taken
        jmp dword ptr [b_group_fall]
    taken:
        jmp dword ptr [b_group_taken]
    }
}
static __declspec(naked) void b_lock_fail(void)
{
    B_SAVE(40)
    __asm {mov eax,dword ptr ds:[PSU_B_VERTEX_CURSOR]}
    __asm
    {
        jmp dword ptr[b_lock_next]
    }
}
static void (*volatile b_lock_fail_target)(void) = b_lock_fail;
static __declspec(naked) void hook_highfps_lock(void)
{
    __asm {
        pushfd
        test eax,eax
        js failed_lock
        popfd
        mov eax,dword ptr ds:[PSU_B_VERTEX_CURSOR]
        jmp dword ptr [b_lock_next]
    failed_lock:
        popfd
        jmp dword ptr [b_lock_fail_target]
    }
}
static __declspec(naked) void b_replay_preserved(void)
{
    B_SAVE(8) __asm
    {
        ret
    }
}
#undef B_STUB
#undef B_SAVE
/* Wait at the existing D3D Present boundary, never during simulation or
   while an additional scene is still open. Late frames already rendered
   must present normally, not abandon a native render lifecycle. */
static int b_grid_wait(TimingTick anchor, u32 freq, u32 slot, unsigned* credit)
{
    TimingTick now, previous, target, first;
    int ok;
    u32 offset = b_cadence_offset(freq, b_config_rate, b_frame, slot),
        tol = b_cadence_late(freq, b_config_rate, b_frame, slot), spins = 0;
    if (credit)
        *credit = 0;
    if (anchor > ~0ULL - offset || !b_clock(&now) || now < anchor)
        return 0;
    target = anchor + offset;
    first = now;
    while (now < target)
    {
        previous = now;
        b_sleep(0);
        if (!b_clock(&now) || now < previous || ++spins == 100000u)
            return 0;
    }
    ok = now - anchor <= offset + tol;
    if (credit)
        *credit = b_budget_wait_credit(first, target, now, ok);
    return ok;
}
static void b_grid_present(const RenderEvent* e)
{
    u32 err;
    if (gp_capture_blocks_replay() || !b_cadence_fractional(b_config_rate) || !e->ready || e->scene_open ||
        e->device != render_device || e->generation != b_generation)
        return;
    err = GetLastError();
    if (b_active)
    {
        if (!b_extra)
        {
            unsigned credit;
            if (!b_grid_wait(b_counter, (u32)b_freq, b_slot, &credit))
                ++b_grid_extra_late;
            else if (!b_budget_grid_wait)
                b_budget_grid_wait = credit;
        }
    }
    else if (!b_presents && !b_grid_ready && b_warm >= 3 && b_grid_frame && b_frame - b_grid_frame == 1u &&
             b_eligible() && b_draw_a == 1 && b_draw_b == 1 && B_U32(PSU_B_TICK) - b_tick == 1u && b_root &&
             B_U32(PSU_B_ROOT) == b_root)
    {
        b_grid_ready = 1;
        if (!b_grid_wait(b_grid_anchor, (u32)b_grid_frequency, 0, 0))
            ++b_grid_native_late;
    }
    SetLastError(err);
}
static void b_on_render(const RenderEvent* e, void* ctx)
{
    (void)ctx;
    if (!b_armed || !b_thread_id || b_thread_id() != b_owner)
        return;
    if (e->event == RENDER_BEFORE_PRESENT)
    {
        if (!b_active)
        {
            b_ordinary_camera_end(1);
            b_ord_clear(&b_ordinary);
        }
        b_grid_present(e);
    }
    if (e->event == RENDER_PRESENT)
    {
        if (b_active)
        {
            ++b_extra;
            if (e->result >= 0)
                ++b_extra_good;
        }
        else
        {
            ++b_presents;
            if (e->result >= 0)
                ++b_good;
        }
    }
}
static void b_timing_policy_event(const TimingEvent* e)
{
    u32 interval;
    if (e->event == TIMING_AFTER_PACE)
    {
        b_grid_frame = 0;
        if (b_armed && !e->turbo_requested && e->selected_interval == e->native_interval && e->frequency >= 240u &&
            e->frequency <= 0xffffffffu && e->current_counter > e->previous_counter)
        {
            interval = (u32)e->frequency / 60u;
            if (e->native_interval >= interval - 1u && e->native_interval <= interval + 1u)
            {
                b_grid_anchor = e->current_counter;
                b_grid_frequency = e->frequency;
                b_grid_frame = b_frame;
            }
        }
        return;
    }
    if (e->event != TIMING_BEFORE_PACE || !b_armed || b_consumed)
        return;
    if (gp_capture_blocks_replay() || e->turbo_requested || e->selected_interval != e->native_interval)
    {
        b_warm = 0;
        b_prev.count = b_curr.count = 0;
        if (b_config_model)
            bm_clear(b_model_history);
        b_consumed = 1;
        return;
    }
    if (e->frequency < 120u || e->frequency > 0xffffffffu)
    {
        b_consumed = 1;
        return;
    }
    /* No 64-bit division helper in the freestanding x86 proxy. */
    interval = (u32)e->frequency / 60u;
    if (e->native_interval < interval - 1u || e->native_interval > interval + 1u)
    {
        b_consumed = 1;
        return;
    }
    if (b_cadence_fractional(b_config_rate) &&
        (!b_grid_ready || b_grid_anchor != e->previous_counter || b_grid_frequency != e->frequency))
    {
        b_consumed = 1;
        return;
    }
    b_freq = e->frequency;
    b_counter = e->previous_counter;
    b_replay_preserved();
}
/* Full 64-bit raw QPC totals, without division helpers or float formatting
   in the freestanding proxy. One report per 120 consecutive native intervals. */
static char* b_perf_ticks(char* p, const char* end, BPerfTick t)
{
    p = hex(p, end, (u32)(t >> 32));
    p = put_char(p, end, ',');
    return hex(p, end, (u32)t);
}
#ifdef PSU_PERF_TRACE
/* At most two summary lines per successful developer capture. Nested
   work is attributed to the outer callback; raw adapter cost is excluded. */
static void b_perf_hook_log(void)
{
    static const char* const names[BPH_COUNT] = {"camera", "group",    "font",     "lod", "model",
                                                 "motion", "material", "particle", "csd", "lock"};
    char line[1400], *p;
    const char* end = line + sizeof(line) - 3;
    unsigned phase, i;
    for (phase = 0; phase < 2; phase++)
    {
        p = line;
        p = put(p, end, "highfps hooks rate=");
        p = dec(p, end, b_perf.rate);
        p = put(p, end, " frequency=");
        p = dec(p, end, b_perf.freq);
        p = put(p, end, " end=");
        p = b_perf_ticks(p, end, b_perf.last);
        p = put(p, end, phase ? " phase=replay" : " phase=native");
        for (i = 0; i < BPH_COUNT; i++)
        {
            const BPHStats* s = &b_perf.trace.hooks.stats[phase][i];
            p = put_char(p, end, ' ');
            p = put(p, end, names[i]);
            p = put_char(p, end, '=');
            p = dec(p, end, s->calls);
            p = put_char(p, end, ',');
            p = dec(p, end, s->nested);
            p = put_char(p, end, ',');
            p = dec(p, end, s->queries);
            p = put_char(p, end, ',');
            p = dec(p, end, s->samples);
            p = put_char(p, end, ',');
            p = dec(p, end, s->missed);
            p = put_char(p, end, ',');
            p = b_perf_ticks(p, end, s->total);
            p = put_char(p, end, ',');
            p = b_perf_ticks(p, end, s->peak);
        }
        emit("highfps", line, p, sizeof(line));
    }
}
/* Explicit capture only. One bounded file write after the measured window;
   do not introduce an extra thread, CRT dependency or native hook. */
static void b_perf_dump_trace(void)
{
    unsigned h[BPT_HEADER];
    u32 written, bytes;
    HANDLE file;
    int ok = 0;
    BPerfTrace* t = &b_perf.trace;
    if (!t->armed)
        return;
    if (bpt_header(t, h, b_perf.freq, b_perf.rate, b_perf.intervals, b_perf.ticks, b_perf.queries[0], b_perf.queries[1],
                   b_perf.last, b_perf.elapsed))
    {
        bytes = t->count * sizeof t->rows[0];
        file = CreateFileA("psu-perf-trace.bin", 0x40000000u, 0, 0, 2, 0x80, 0); /* GENERIC_WRITE, CREATE_ALWAYS */
        if (file != (HANDLE)-1)
        {
            ok = WriteFile(file, h, sizeof h, &written, 0) && written == sizeof h &&
                 WriteFile(file, t->rows, bytes, &written, 0) && written == bytes;
            if (!CloseHandle(file))
                ok = 0;
        }
    }
    if (ok)
        b_perf_hook_log();
    bpt_arm(t, 0);
    {
        char line[128], *q = line;
        q = put(q, line + sizeof(line) - 3,
                ok ? "highfps timeline saved psu-perf-trace.bin"
                   : "highfps timeline failed; do not use old or partial capture");
        emit("highfps", line, q, sizeof(line));
    }
}
#endif
static void b_perf_log(void)
{
    static const char* const names[BP_STAGE_COUNT] = {"native_work", "replay_policy", "setup",   "draw_a",
                                                      "draw_b",      "present",       "restore", "native_pace"};
    char line[768], *p = line;
    const char* end = line + sizeof(line) - 3;
    unsigned i;
    p = put(p, end, "highfps perf rate=");
    p = dec(p, end, b_perf.rate);
    p = put(p, end, " frequency=");
    p = dec(p, end, b_perf.freq);
    p = put(p, end, " intervals=");
    p = dec(p, end, b_perf.intervals);
    p = put(p, end, " ticks=");
    p = dec(p, end, b_perf.ticks);
    p = put(p, end, " elapsed=");
    p = b_perf_ticks(p, end, b_perf.elapsed);
    p = put(p, end, " queries=");
    p = dec(p, end, b_perf.queries[0]);
    p = put_char(p, end, ',');
    p = dec(p, end, b_perf.queries[1]);
    for (i = 0; i < BP_STAGE_COUNT; i++)
    {
        const BPerfSpan* s = b_perf.stage + i;
        p = put_char(p, end, ' ');
        p = put(p, end, names[i]);
        p = put_char(p, end, '=');
        p = dec(p, end, s->n);
        p = put_char(p, end, ',');
        p = b_perf_ticks(p, end, s->total);
        p = put_char(p, end, ',');
        p = b_perf_ticks(p, end, s->peak);
    }
    emit("highfps", line, p, sizeof(line));
#ifdef PSU_PERF_TRACE
    b_perf_dump_trace();
#endif
    bperf_clear_stats(&b_perf);
}
static int b_perf_event_valid(const TimingEvent* e)
{
    u32 interval;
    if (!b_registered || B_U32(PSU_B_STATE) != 5 || B_U32(PSU_B_RATE) != 60 || gp_capture_blocks_replay() ||
        e->turbo_requested || e->selected_interval != e->native_interval || e->frequency < 240u ||
        e->frequency > 0xffffffffu)
        return 0;
    interval = (u32)e->frequency / 60u;
    return e->native_interval >= interval - 1u && e->native_interval <= interval + 1u;
}
static void b_on_timing(const TimingEvent* e, void* ctx)
{
    TimingTick now;
    u32 err;
    (void)ctx;
    if (!b_pace_scope || !b_thread_id || b_thread_id() != b_owner || b_active)
        return;
    err = GetLastError();
    if (!b_perf_event_valid(e) || !b_clock(&now))
    {
        bperf_reset(&b_perf);
        SetLastError(err);
        b_timing_policy_event(e);
        return;
    }
    if (e->event == TIMING_BEFORE_PACE)
    {
        bperf_before(&b_perf, b_frame, B_U32(PSU_B_TICK), B_U32(PSU_B_ROOT), render_generation, b_config_rate,
                     (u32)e->frequency, now);
        b_perf.in_replay = 1;
        SetLastError(err);
        b_timing_policy_event(e);
        err = GetLastError();
        b_perf.in_replay = 0;
        if (b_perf.pending)
        {
            if (b_clock(&now))
                bperf_replay_done(&b_perf, now);
            else
                bperf_reset(&b_perf);
        }
    }
    else
    {
        SetLastError(err);
        b_timing_policy_event(e);
        err = GetLastError();
        if (e->event == TIMING_AFTER_PACE && bperf_after(&b_perf, b_frame, B_U32(PSU_B_TICK), B_U32(PSU_B_ROOT),
                                                         render_generation, b_config_rate, (u32)e->frequency, now))
            b_perf_log();
    }
    SetLastError(err);
}
static void highfps_register(void)
{
    /* Registration is inert if either subscription fails. */
    b_registered = render_subscribe(b_on_render, 0) && timing_subscribe(b_on_timing, 0);
}
#undef B_NATIVE
#undef B_U8
#undef B_U32
#endif
