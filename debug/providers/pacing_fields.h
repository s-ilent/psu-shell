#pragma once
/* Pacing window: frame-rate, camera/LOD, animation experiment and replay
   controls all use the shared contract and existing HighFPS command owners. */
#include "provider_util.h"

namespace psu_debug
{
inline const char* highfps_reason(const Runtime& r, uintptr_t)
{
    if (!r.snapshot)
        return "waiting for debug state";
    const PsuDebugSnapshot& s = *r.snapshot;
    if (!(s.features & (1u << FEATURE_HIGHFPS)))
        return "Requires HighFPS=1";
    if (s.graphics.capturing)
        return "Unavailable while graphics capture is active";
    return "HighFPS hooks unavailable (failed preflight or unsupported executable)";
}
inline unsigned b_row_flag(unsigned row)
{
    switch (row)
    {
    case B_CTL_MODEL: return B_OPT_MODEL;
    case B_CTL_AUDIT: return B_OPT_AUDIT;
    case B_CTL_NATIVE: return B_OPT_NATIVE;
    case B_CTL_LOD_WORLD: return B_OPT_LOD_WORLD;
    case B_CTL_MATERIAL: return B_OPT_MATERIAL;
    case B_CTL_PARTICLE: return B_OPT_PARTICLE;
    case B_CTL_PARTICLE_MOVE: return B_OPT_PARTICLE_MOVE;
    case B_CTL_CSD_RESEARCH: return B_OPT_CSD_RESEARCH;
    default: return 0;
    }
}
inline void register_pacing_fields(DebugCatalog& c)
{
    c.add_window("pacing", "PSU Debug - Pacing", "Game", false);
    c.add_section("pacing", "timing", "Timing");
    c.add_section("pacing", "framerate", "Rate");
    c.add_section("pacing", "motion", "Motion");
    c.add_section("pacing", "experiments", "Tests");
    c.add_section("pacing", "replay", "Replay");

    static const Choice rate_choices[] = {{"60", 60},   {"90", 90},   {"120", 120}, {"144", 144},
                                          {"165", 165}, {"180", 180}, {"240", 240}};
    auto snap = [](const Runtime& r, uintptr_t) -> bool { return r.snapshot != nullptr; };
    auto avail_live = [](const Runtime& r, uintptr_t mask) -> bool
    {
        return r.snapshot && (r.snapshot->live_available & (unsigned)mask) != 0;
    };
    auto avail_experiments = [](const Runtime& r, uintptr_t) -> bool
    {
        return r.snapshot && (r.snapshot->live_available & PSU_TEST_B_ACTION) != 0;
    };

    /* Timing readouts. */
    add_float(c, "pacing.timing.presents_per_sec", "Presents per second", "pacing", "timing", F_READ_ONLY, 0, 10000,
              [](const Runtime& r, uintptr_t, Value& v) -> bool
              {
                  if (!r.snapshot || !r.snapshot->present_sample_elapsed || !r.snapshot->present_sample_frequency)
                      return false;
                  v = Value::of((double)r.snapshot->present_sample_successes *
                                (double)r.snapshot->present_sample_frequency /
                                (double)r.snapshot->present_sample_elapsed);
                  return true;
              },
              nullptr, snap, 0, "core/debug_monitor.inc");
    add_u64(c, "pacing.timing.pacing_calls", "Pacing calls", "pacing", "timing", F_READ_ONLY, UINT64_MAX,
            PSU_DEBUG_READ(r.snapshot->pacing_calls), snap, 0, "core/timing.inc");
    add_u64(c, "pacing.timing.native_interval", "Native interval (QPC)", "pacing", "timing", F_READ_ONLY, UINT64_MAX,
            PSU_DEBUG_READ(r.snapshot->native_interval), snap, 0, "core/timing.inc");
    add_u64(c, "pacing.timing.selected_interval", "Selected interval (QPC)", "pacing", "timing", F_READ_ONLY,
            UINT64_MAX, PSU_DEBUG_READ(r.snapshot->selected_interval), snap, 0, "core/timing.inc");
    add_u64(c, "pacing.timing.frequency", "QPC frequency", "pacing", "timing", F_READ_ONLY, UINT64_MAX,
            PSU_DEBUG_READ(r.snapshot->frequency), snap, 0, "core/timing.inc");
    add_uint(c, "pacing.timing.history_count", "History samples", "pacing", "timing", F_READ_ONLY, PSU_DEBUG_HISTORY,
             PSU_DEBUG_READ(r.snapshot->history_count), nullptr, snap, 0, "core/debug_monitor.inc");

    /* Frame-rate control plus live HighFPS state. */
    add_uint(c, "pacing.framerate.rate", "Frame rate limit", "pacing", "framerate", 0, 240,
             PSU_DEBUG_READ(r.snapshot->live_rate),
             [](Runtime& r, uintptr_t, const Value& v) -> bool { return emit_rate(r, (unsigned)v.u); },
             avail_live, PSU_TEST_RATE, "modules/debug_overlay.inc", rate_choices, 7, highfps_reason);
    add_uint(c, "pacing.framerate.available", "HighFPS available", "pacing", "framerate", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ(r.snapshot->highfps.available), nullptr, snap, 0, "debug/highfps_debug.h");
    add_uint(c, "pacing.framerate.live", "HighFPS live", "pacing", "framerate", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ(r.snapshot->highfps.live), nullptr, snap, 0, "debug/highfps_debug.h");
    add_uint(c, "pacing.framerate.requested_rate", "Requested rate", "pacing", "framerate", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ(r.snapshot->highfps.requested_rate), nullptr, snap, 0, "debug/highfps_debug.h");
    add_uint(c, "pacing.framerate.native_rate", "Native rate", "pacing", "framerate", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ(r.snapshot->highfps.native_rate), nullptr, snap, 0, "debug/highfps_debug.h");
    add_uint(c, "pacing.framerate.state", "HighFPS state", "pacing", "framerate", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ(r.snapshot->highfps.state), nullptr, snap, 0, "debug/highfps_debug.h");
    add_uint(c, "pacing.framerate.flags", "HighFPS option flags", "pacing", "framerate", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ(r.snapshot->highfps.flags), nullptr, snap, 0, "debug/highfps_debug.h");
    add_uint(c, "pacing.framerate.pending", "HighFPS pending command", "pacing", "framerate", F_READ_ONLY,
             UINT32_MAX, PSU_DEBUG_READ(r.snapshot->highfps.pending), nullptr, snap, 0, "debug/highfps_debug.h");
    add_text(c, "pacing.framerate.failure", "HighFPS failure", "pacing", "framerate", F_READ_ONLY,
             PSU_DEBUG_READ(r.snapshot->highfps.failure), snap, 0, "debug/highfps_debug.h");

    /* Motion options. */
    add_bool(c, "pacing.motion.camera_smoothing", "Camera smoothing (Experimental)", "pacing", "motion", 0,
             PSU_DEBUG_READ(r.snapshot->live_camera != 0),
             [](Runtime& r, uintptr_t, const Value& v) -> bool { return emit_camera(r, v.b); }, avail_live,
             PSU_TEST_CAMERA, "modules/highfps.inc", highfps_reason);
    add_bool(c, "pacing.motion.lod_smoothing", "Baked LOD smoothing (Experimental)", "pacing", "motion", 0,
             PSU_DEBUG_READ(r.snapshot->live_lod != 0),
             [](Runtime& r, uintptr_t, const Value& v) -> bool { return emit_lod(r, v.b); }, avail_live, PSU_TEST_LOD,
             "modules/highfps.inc", highfps_reason);

    /* Animation experiment toggles. */
    static const char* const experiment_labels[] = {
        "Model prediction",   "Native pose audit",      "Native pose smoothing", "LOD movement",
        "Material UV smoothing", "Particle audit",      "Particle movement",     "CSD research (expensive)"};
    static const unsigned experiment_rows[] = {B_CTL_MODEL,      B_CTL_AUDIT,    B_CTL_NATIVE,        B_CTL_LOD_WORLD,
                                               B_CTL_MATERIAL,   B_CTL_PARTICLE, B_CTL_PARTICLE_MOVE, B_CTL_CSD_RESEARCH};
    static const char* const experiment_ids[] = {
        "pacing.experiments.model",     "pacing.experiments.audit",  "pacing.experiments.native", "pacing.experiments.lod_world",
        "pacing.experiments.material",  "pacing.experiments.particle", "pacing.experiments.particle_move",
        "pacing.experiments.csd_research"};
    for (unsigned i = 0; i < 8; ++i)
    {
        add_bool(c, experiment_ids[i], experiment_labels[i], "pacing", "experiments", 0,
                 [](const Runtime& r, uintptr_t row, Value& v) -> bool
                 {
                     if (!r.snapshot)
                         return false;
                     v = Value::of((r.snapshot->highfps.flags & b_row_flag((unsigned)row)) != 0);
                     return true;
                 },
                 [](Runtime& r, uintptr_t row, const Value&) -> bool { return emit_b_action(r, (unsigned)row); },
                 avail_experiments, experiment_rows[i], "modules/highfps.inc", highfps_reason);
    }
    add_action(c, "pacing.experiments.reset_counts", "Reset measurement counters", "pacing", "experiments", 0,
               [](Runtime& r, uintptr_t, const Value&) -> bool { return emit_b_action(r, B_CTL_RESET); },
               avail_experiments, B_CTL_RESET, "modules/highfps.inc", highfps_reason);
    add_uint(c, "pacing.experiments.lod_world_applied", "LOD world applied", "pacing", "experiments", F_READ_ONLY,
             UINT32_MAX, PSU_DEBUG_READ(r.snapshot->highfps.lod_world_applied), nullptr, snap, 0,
             "debug/highfps_debug.h");
    add_uint(c, "pacing.experiments.lod_world_rejected", "LOD world rejected", "pacing", "experiments", F_READ_ONLY,
             UINT32_MAX, PSU_DEBUG_READ(r.snapshot->highfps.lod_world_rejected), nullptr, snap, 0,
             "debug/highfps_debug.h");
    add_uint(c, "pacing.experiments.material_uv_applied", "Material UV applied", "pacing", "experiments",
             F_READ_ONLY, UINT32_MAX, PSU_DEBUG_READ(r.snapshot->highfps.material_uv_applied), nullptr, snap, 0,
             "debug/highfps_debug.h");
    add_uint(c, "pacing.experiments.material_uv_rejected", "Material UV rejected", "pacing", "experiments",
             F_READ_ONLY, UINT32_MAX, PSU_DEBUG_READ(r.snapshot->highfps.material_uv_rejected), nullptr, snap, 0,
             "debug/highfps_debug.h");
    add_uint(c, "pacing.experiments.particle_ordinary", "Particle ordinary calls", "pacing", "experiments",
             F_READ_ONLY, UINT32_MAX, PSU_DEBUG_READ(r.snapshot->highfps.particle_ordinary), nullptr, snap, 0,
             "debug/highfps_debug.h");
    add_uint(c, "pacing.experiments.particle_extra", "Particle extra calls", "pacing", "experiments", F_READ_ONLY,
             UINT32_MAX, PSU_DEBUG_READ(r.snapshot->highfps.particle_extra), nullptr, snap, 0,
             "debug/highfps_debug.h");
    add_uint(c, "pacing.experiments.particle_matched", "Particle matched", "pacing", "experiments", F_READ_ONLY,
             UINT32_MAX, PSU_DEBUG_READ(r.snapshot->highfps.particle_matched), nullptr, snap, 0,
             "debug/highfps_debug.h");
    add_uint(c, "pacing.experiments.particle_changed", "Particle changed", "pacing", "experiments", F_READ_ONLY,
             UINT32_MAX, PSU_DEBUG_READ(r.snapshot->highfps.particle_changed), nullptr, snap, 0,
             "debug/highfps_debug.h");
    add_uint(c, "pacing.experiments.particle_move_applied", "Particle movement applied", "pacing", "experiments",
             F_READ_ONLY, UINT32_MAX, PSU_DEBUG_READ(r.snapshot->highfps.particle_move_applied), nullptr, snap, 0,
             "debug/highfps_debug.h");
    add_uint(c, "pacing.experiments.particle_move_rejected", "Particle movement rejected", "pacing", "experiments",
             F_READ_ONLY, UINT32_MAX, PSU_DEBUG_READ(r.snapshot->highfps.particle_move_rejected), nullptr, snap, 0,
             "debug/highfps_debug.h");
    add_uint(c, "pacing.experiments.native_published", "Native palettes published", "pacing", "experiments",
             F_READ_ONLY, UINT32_MAX, PSU_DEBUG_READ(r.snapshot->highfps.native_published), nullptr, snap, 0,
             "debug/highfps_debug.h");
    add_uint(c, "pacing.experiments.native_used", "Native palettes used", "pacing", "experiments", F_READ_ONLY,
             UINT32_MAX, PSU_DEBUG_READ(r.snapshot->highfps.native_used), nullptr, snap, 0, "debug/highfps_debug.h");

    /* Replay counters. */
    add_uint(c, "pacing.replay.extra_good", "Replay extra slots good", "pacing", "replay", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ(r.snapshot->replay_good), nullptr, snap, 0, "modules/highfps.inc");
    add_uint(c, "pacing.replay.extra_late", "Replay extra slots late", "pacing", "replay", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ(r.snapshot->replay_late), nullptr, snap, 0, "modules/highfps.inc");
    add_uint(c, "pacing.replay.guard_skips", "Replay guard skips", "pacing", "replay", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ(r.snapshot->replay_guard), nullptr, snap, 0, "modules/highfps.inc");
    add_bool(c, "pacing.replay.failed", "Replay failed", "pacing", "replay", F_READ_ONLY,
             PSU_DEBUG_READ(r.snapshot->replay_failed != 0), nullptr, snap, 0, "modules/highfps.inc");
    add_uint(c, "pacing.replay.completed", "Replay completed", "pacing", "replay", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ(r.snapshot->highfps.completed), nullptr, snap, 0, "debug/highfps_debug.h");
    add_uint(c, "pacing.replay.late", "Replay late", "pacing", "replay", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ(r.snapshot->highfps.late), nullptr, snap, 0, "debug/highfps_debug.h");
    add_uint(c, "pacing.replay.guard", "Replay guard", "pacing", "replay", F_READ_ONLY, UINT32_MAX,
             PSU_DEBUG_READ(r.snapshot->highfps.guard), nullptr, snap, 0, "debug/highfps_debug.h");
}
} // namespace psu_debug
