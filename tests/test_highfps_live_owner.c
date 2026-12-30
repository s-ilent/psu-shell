/* Mock the owner boundary, executing the real live_controls.inc. */
#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "../core/highfps_controls.h"
typedef uint32_t u32;
#include "../modules/highfps/perf_window.h"
static BPerfWindow b_perf;
#include "../modules/highfps/particle_audit.h"
#include "../modules/highfps/particle_move.h"
#include "../modules/highfps/particle_clock.h"
static BPCEntry bpc_history[BPC_CAP];
static u32 bpc_verified, bpc_unverified;
static int b_particle_move;
static BPMEntry bpm_history[BPM_CAP];
static u32 bpm_applied, bpm_rejected;
static int b_particle_audit;
static BPAEntry bpa_history[BPA_CAP];
static BPAStats bpa_counts;
#define PSU_WITH_IMGUI 1
static unsigned int b_control_pending;
#include "../modules/highfps/replay_budget.h"
static BReplayBudget b_replay_budget;
static u32 b_budget_skipped, b_budget_overruns;
static int bcs_research_requested;
static volatile u32 bcs_runtime;
static u32 b_config_rate = 120, b_owner = 1, b_warm = 3;
static int b_config_camera = 1, b_config_lod_pose, b_config_model, b_config_native, b_config_native_smooth,
           b_config_native_audit, b_config_lod_world, b_config_material;
static int b_registered = 1, b_active, b_armed = 1, b_failed;
static const char* b_failure_reason;
static u32 b_completed, b_late, b_guard, b_pose_ok, b_pose_reject, b_pose_bones, b_batches, b_model_bones;
static u32 bn_matched, bn_used, bn_reused, bn_published, bn_draw_count;
static u32 lw_observed, lw_applied, lw_rejected, b_grid_native_late, b_grid_extra_late;
static u32 bcsh_pass, bcsh_reject, bcsh_changed, bcsv_applied, bcsv_reject;
static u32 bcsa_pass, bcsa_reject, bcsa_replay_match, bcsa_replay_miss, bcsa_delta_pass, bcsa_unmapped;
static u32 bcsg_linked, bcsg_reject, bcsg_quads, bcsg_no_delta;
static u32 bcs_clock_pass, bcs_clock_reject, bcs_channel_pass, bcs_channel_reject, bcs_draw_native, bcs_draw_extra,
    bcs_draw_reject, bcs_fraction_pass, bcs_fraction_reject, bcs_replay_updates;
static u32 b_ord_camera_ok, b_ord_camera_interrupted, b_ord_camera_reject;
static u32 b_ord_pose_ok, b_ord_world_ok, b_ord_curve_ok, b_ord_uv_ok, b_ord_model_ok[2], b_ord_native_ok,
    b_ord_particle_ok;
static void lw_begin(int reset)
{
    (void)reset;
}
#include "../modules/highfps/material_curve.h"
static BMCClock bmc_clocks[BMC_CLOCK_CAP];
static BMCDraw bmc_draws[BMC_DRAW_CAP];
static u32 bmc_verified, bmc_mismatch, bmc_applied;
static u32 buv_observed, buv_applied, buv_rejected, buv_history[1];
static void buv_clear(u32* h)
{
    *h = 0;
}
static u32 b_model_observed[2], b_model_applied[2], b_model_rejected[2];
static u32 bn_attempt[3], bn_pass[3], bn_changed[3], bn_reject[3], bn_mismatch[3];
static struct
{
    u32 count;
} b_prev, b_curr;
static struct
{
    u32 valid;
} b_font;
static struct
{
    u32 state;
} b_lod;
static u32 b_model_history[1], bn_clocks[1], thread = 1, cleared, logs;
static u32 mock_thread(void)
{
    return thread;
}
static u32 (*b_thread_id)(void) = mock_thread;
#define PSU_B_RATE 0
#define B_U32(a) 60u
static void bm_clear(u32* p)
{
    *p = 0;
    ++cleared;
}
static void bn_clock_clear(u32* p)
{
    *p = 0;
    ++cleared;
}
static void bn_clear(void)
{
    ++cleared;
}
static void b_log_counts(void)
{
    ++logs;
}
static char* put(char* p, const char* e, const char* s)
{
    (void)e;
    (void)s;
    return p;
}
static char* dec(char* p, const char* e, u32 v)
{
    (void)e;
    (void)v;
    return p;
}
static char* hex(char* p, const char* e, u32 v)
{
    return dec(p, e, v);
}
static void emit(const char* area, char* a, char* b, u32 n)
{
    (void)area;
    (void)a;
    (void)b;
    (void)n;
}
#include "../modules/highfps/live_controls.inc"
int main(void)
{
    PsuHighFPSDebug s = {0};
    bcs_clock_pass = bcs_clock_reject = bcs_channel_pass = bcs_channel_reject = bcs_draw_native = bcs_draw_extra =
        bcs_draw_reject = bcs_fraction_pass = bcs_fraction_reject = bcs_replay_updates = 77;
    b_completed = 77;
    b_curr.count = b_prev.count = b_font.valid = b_lod.state = 1;
    thread = 2;
    b_debug_request(B_CTL_RATE);
    HOST_CHECK(!b_control_pending);
    thread = 1;
    b_active = 1;
    b_debug_request(B_CTL_RATE);
    b_debug_request(B_CTL_MODEL);
    HOST_CHECK(b_control_pending == 1 && b_config_rate == 120 && b_completed == 77 && b_armed);
    b_debug_snapshot(&s);
    HOST_CHECK(s.pending == 1 && s.requested_rate == 120 && s.completed == 77);
    b_active = 0;
    b_control_at_frame();
    HOST_CHECK(!b_control_pending && b_config_rate == 144 && !b_armed && !b_warm && !b_completed && !b_prev.count &&
           !b_curr.count && !b_font.valid && !b_lod.state && cleared == 3 && logs == 2);
    HOST_CHECK(!(bcs_clock_pass | bcs_clock_reject | bcs_channel_pass | bcs_channel_reject | bcs_draw_native |
             bcs_draw_extra | bcs_draw_reject | bcs_fraction_pass | bcs_fraction_reject | bcs_replay_updates));
    b_debug_request(B_CTL_NATIVE);
    b_control_at_frame();
    HOST_CHECK(b_config_native_smooth && b_config_native && !b_config_native_audit);
    b_debug_request(B_CTL_AUDIT);
    b_control_at_frame();
    HOST_CHECK(b_config_native_smooth && b_config_native && b_config_native_audit);
    b_debug_request(B_CTL_NATIVE);
    b_control_at_frame();
    HOST_CHECK(!b_config_native_smooth && b_config_native && b_config_native_audit);
    b_debug_request(B_CTL_AUDIT);
    b_control_at_frame();
    HOST_CHECK(!b_config_native && !b_config_native_audit);
    b_debug_request(B_CTL_LOD_WORLD);
    b_control_at_frame();
    HOST_CHECK(b_config_lod_world);
    lw_applied = 12;
    lw_rejected = 3;
    b_ord_camera_ok = b_ord_camera_interrupted = b_ord_camera_reject = 2;
    b_ord_pose_ok = 7;
    b_ord_world_ok = 9;
    b_ord_curve_ok = b_ord_uv_ok = b_ord_model_ok[0] = b_ord_model_ok[1] = b_ord_native_ok = b_ord_particle_ok = 5;
    b_debug_snapshot(&s);
    HOST_CHECK((s.flags & B_OPT_LOD_WORLD) && s.lod_world_applied == 12 && s.lod_world_rejected == 3);
    b_debug_request(B_CTL_LOD_WORLD);
    b_control_at_frame();
    HOST_CHECK(!b_config_lod_world && !lw_applied && !lw_rejected && !b_ord_camera_ok && !b_ord_camera_interrupted &&
           !b_ord_camera_reject && !b_ord_pose_ok && !b_ord_world_ok && !b_ord_curve_ok && !b_ord_uv_ok &&
           !b_ord_model_ok[0] && !b_ord_model_ok[1] && !b_ord_native_ok && !b_ord_particle_ok);
    b_debug_request(B_CTL_MATERIAL);
    b_control_at_frame();
    HOST_CHECK(b_config_material);
    buv_applied = 2;
    b_debug_snapshot(&s);
    HOST_CHECK(s.material_uv_applied == 2 && (s.flags & B_OPT_MATERIAL));
    b_debug_request(B_CTL_MATERIAL);
    b_control_at_frame();
    HOST_CHECK(!b_config_material && !buv_applied);
    b_debug_request(B_CTL_RATE);
    b_control_at_frame();
    HOST_CHECK(b_config_rate == 165);
    b_debug_request(B_CTL_RATE);
    b_control_at_frame();
    HOST_CHECK(b_config_rate == 180);
    b_debug_request(B_CTL_RATE);
    b_control_at_frame();
    HOST_CHECK(b_config_rate == 240);
    b_debug_request(B_CTL_RATE);
    b_control_at_frame();
    HOST_CHECK(b_config_rate == 60);
    b_debug_snapshot(&s);
    HOST_CHECK(s.state == B_STATUS_NATIVE && s.native_rate == 60);
    HOST_CHECK(!(s.flags & B_OPT_CSD_RESEARCH) && !bcs_research_requested);
    b_debug_request(B_CTL_CSD_RESEARCH);
    b_control_at_frame();
    HOST_CHECK(bcs_research_requested && !bcs_runtime);
    b_debug_snapshot(&s);
    HOST_CHECK(s.flags & B_OPT_CSD_RESEARCH);
    bcs_runtime = 1;
    b_replay_budget.frequency = 1000000;
    b_replay_budget.estimate = 5000;
    b_budget_skipped = b_budget_overruns = 10;
    b_debug_request(B_CTL_CSD_RESEARCH);
    b_control_at_frame();
    HOST_CHECK(!bcs_research_requested && !bcs_runtime && !b_replay_budget.frequency && !b_replay_budget.estimate &&
           !b_budget_skipped && !b_budget_overruns);
    b_failed = 1;
    b_failure_reason = "font restore";
    b_completed = 42;
    u32 old = cleared;
    b_debug_request(B_CTL_RESET);
    b_control_at_frame();
    HOST_CHECK(b_failed && !b_completed && cleared == old);
    b_debug_snapshot(&s);
    HOST_CHECK(s.state == B_STATUS_FAILED && !strcmp(s.failure, "font restore"));
    b_registered = 0;
    b_debug_request(B_CTL_RATE);
    HOST_CHECK(!b_control_pending);
    b_control_at_frame();
    HOST_CHECK(b_config_rate == 60 && b_failed);
    b_debug_snapshot(&s);
    HOST_CHECK(!s.available && !s.live && !s.native_rate);
    puts("Live owner: queued vs committed state, audit dependency, reset epochs, hard failure latch and unavailable "
         "gate PASS");
    return 0;
}
