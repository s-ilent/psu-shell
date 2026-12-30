/* Apply requested policies at a successful ordinary BeginScene, not in ImGui
 * drawing, replay, a capture override or an active MSAA pair. */
#include "../../core/graphics_live.h"
#include "native_distance.inc"
static u32 gp_live_action, gp_live_value, gp_live_generation, gp_live_root;
static int gp_live_prepared(u32 feature)
{
    return feature_enabled(FEATURE_LIVE_GRAPHICS_TEST) || feature_enabled(feature);
}
static u32 gp_live_faults(void)
{
    return (ms_fault ? GL_BIT(GL_MSAA) : 0) | (ga_fault ? GL_BIT(GL_CUTOUT) : 0) | (pl_fault ? GL_BIT(GL_LIGHT) : 0) |
           (gb_fault ? GL_BIT(GL_BLOOM) : 0) |
           ((rp_live_fault || ao_live_fault || gu_fault || dn_fault || rp_buffer_fault || pl_fault) ? GL_BIT(GL_AO)
                                                                                                    : 0) |
           ((sp_fault || (!sp_direct && dn_fault) || pl_fault) ? GL_BIT(GL_SOFT) : 0) | (gc_fault ? GL_BIT(GL_GRADE) : 0) |
           (fs_fault ? GL_BIT(GL_SDF) : 0) | (df_fault ? GL_BIT(GL_DOF_MODE) : 0) |
           ((mt_debug_fault || mt_mask_fault || pl_fault) ? GL_BIT(GL_MATERIAL_ID) : 0) |
           ((md_lit_fault || mt_mask_fault || pl_fault) ? GL_BIT(GL_MATERIAL_LIGHT) : 0) |
           ((fw_fault || fw_tex_fault) ? GL_BIT(GL_FORWARD) : 0);
}
static u32 gp_live_available(void)
{
    u32 a = 0;
    if (!gp_active(render_device) || g_capture_active || g_capture_requested || gp_live_action || ms_active)
        return 0;
    if (gp_live_prepared(FEATURE_SCENE_MSAA))
        a |= GL_BIT(GL_MSAA);
    if (gp_live_prepared(FEATURE_CUTOUT_AA) && ga_ssaa_supported && !ms_fault)
        a |= GL_BIT(GL_CUTOUT);
    if (gp_live_prepared(FEATURE_PER_PIXEL))
        a |= GL_BIT(GL_LIGHT);
    if (gp_live_prepared(FEATURE_BLOOM))
        a |= GL_BIT(GL_BLOOM) | GL_BIT(GL_BLOOM_STRENGTH) | GL_BIT(GL_BLOOM_THRESHOLD) | GL_BIT(GL_BLOOM_VIEW) |
             GL_BLOOM_TUNING;
#if PSU_BLOOM_OPTICAL
    if (gp_live_prepared(FEATURE_BLOOM)) a |= GL_OPTICAL_TUNING;
#endif
    if (gp_live_prepared(FEATURE_LIVE_AO))
        a |= GL_BIT(GL_AO) | GL_BIT(GL_AO_PHASES);
    if (gp_live_prepared(FEATURE_SOFT_PARTICLES))
        a |= GL_BIT(GL_SOFT);
    if (gp_live_prepared(FEATURE_DISPLAY_GRADE))
        a |= GL_BIT(GL_GRADE) | GL_GRADE_TUNING;
    if (gp_live_prepared(FEATURE_SDF_FONT))
        a |= GL_BIT(GL_SDF);
    if (g_limit && gp_paths_ok)
        a |= GL_BIT(GL_CAPTURE);
    if (mt_prepared)
        a |= GL_BIT(GL_MATERIAL_ID) | GL_BIT(GL_MATERIAL_LIGHT);
    if (feature_enabled(FEATURE_LIVE_GRAPHICS_TEST))
    {
        a |= GL_BIT(GL_DOF_MODE) | GL_BIT(GL_DOF_RADIUS) | GL_BIT(GL_DOF_PROFILE);
        if (fw_can_withhold_colour()) a |= GL_BIT(GL_FORWARD);
        if (gp_native_distance(GL_NATIVE_SCENE, 0, 0, 0))
            a |= GL_BIT(GL_NATIVE_SCENE);
        if (gp_native_distance(GL_NATIVE_OBJECT, 0, 0, 0))
            a |= GL_BIT(GL_NATIVE_OBJECT);
    }
    {
        u32 faults = gp_live_faults();
        if (faults & GL_BIT(GL_BLOOM))
            faults |= GL_BIT(GL_BLOOM_STRENGTH) | GL_BIT(GL_BLOOM_THRESHOLD) | GL_BIT(GL_BLOOM_VIEW) | GL_BLOOM_TUNING | GL_OPTICAL_TUNING;
        if (faults & GL_BIT(GL_GRADE))
            faults |= GL_GRADE_TUNING;
        if (faults & GL_BIT(GL_DOF_MODE))
            faults |= GL_BIT(GL_DOF_RADIUS)|GL_BIT(GL_DOF_PROFILE);
        if (faults & GL_BIT(GL_AO))
            faults |= GL_BIT(GL_AO_PHASES);
        return (a & ~faults) | (mt_debug ? GL_BIT(GL_MATERIAL_ID) : 0) | (mt_light ? GL_BIT(GL_MATERIAL_LIGHT) : 0) |
               (df_mode ? GL_BIT(GL_DOF_MODE) : 0) | (gb_enabled ? GL_BIT(GL_BLOOM) : 0) |
               (gc_enabled ? GL_BIT(GL_GRADE) : 0);
    }
}
static void gp_live_queue(u32 a, u32 v)
{
    if (b_active || !gl_request_valid(a, v, gp_live_available()))
        return;
    gp_live_action = a + 1;
    gp_live_value = v;
    gp_live_generation = render_generation;
    gp_live_root = (a == GL_NATIVE_SCENE || a == GL_NATIVE_OBJECT) ? gp_native_root() : 0;
}
static void gp_live_cancel(void)
{
    gp_live_action = 0;
    g_capture_requested = 0;
}
static void gp_live_begin(void)
{
    u32 a, v;
    if (b_active || !gp_live_action)
        return;
    a = gp_live_action - 1;
    v = gp_live_value;
    gp_live_action = 0;
    if (gp_live_generation != render_generation || !gl_request_valid(a, v, gp_live_available()))
        return;
    switch (a)
    {
    case GL_MSAA:
        if (ms_request != v)
        {
            ms_free();
            ms_request = v;
        }
        if (!v)
            ga_paused = 1;
        break;
    case GL_CUTOUT:
        if (v && !ms_request)
        {
            ms_free();
            ms_request = graphics_msaa_samples;
        }
        ga_paused = !v;
        break;
    case GL_LIGHT:
        pl_enabled = v;
        if (!v)
        {
            g_live_ao = g_soft_particles = mt_debug = mt_light = 0;
        }
        break;
    case GL_MATERIAL_ID:
        mt_debug = v && !mt_debug_fault && !mt_mask_fault && !pl_fault;
        if (mt_debug)
            pl_enabled = 1;
        break;
    case GL_MATERIAL_LIGHT:
        mt_light = v && !md_lit_fault && !mt_mask_fault && !pl_fault;
        if (mt_light)
            pl_enabled = 1;
        break;
    case GL_BLOOM:
        gb_enabled = v;
        break;
    case GL_FORWARD:
        fw_enabled = v && fw_can_withhold_colour() && !fw_fault && !fw_tex_fault;
        if (fw_enabled) { g_live_ao = 1; pl_enabled = 1; gr_enabled = 1; }
        break;
    case GL_AO:
        g_live_ao = v;
        if (v)
            pl_enabled = 1;
        break;
    case GL_SOFT:
        g_soft_particles = v;
        if (v)
            pl_enabled = 1;
        break;
    case GL_GRADE:
        gc_enabled = v;
        break;
    case GL_SDF:
        fs_enabled = v;
        if (v && !fs_pack_count && fs_pack_open(gp_module))
            fs_cache_prefer_a8 = fs_cache_a8_supported(render_device);
        break;
    case GL_AO_PHASES:
        g_ao_phases = v;
        break;
    case GL_BLOOM_STRENGTH:
        gb_strength = v;
        break;
    case GL_BLOOM_THRESHOLD:
        gb_threshold = v;
        break;
    case GL_BLOOM_VIEW:
        gb_view = v;
        break;
    case GL_CAPTURE:
        g_capture_requested = 1;
        break;
    case GL_BLOOM_KNEE:
        gb_knee = v;
        break;
    case GL_BLOOM_PEAK:
        gb_peak = v;
        break;
    case GL_BLOOM_SPREAD:
        gb_spread = v;
        break;
    case GL_BLOOM_COARSE:
        gb_coarse = v;
        break;
    case GL_BLOOM_LEVELS:
        gb_levels = v;
        break;
#if PSU_BLOOM_OPTICAL
    case GL_GLOW_GAIN: gb_glow_gain=v; break;
    case GL_GLARE_SHAPE: gb_glare_shape=v; break;
#endif
    case GL_GRADE_GAMMA:
        gc_gamma = v;
        break;
    case GL_GRADE_SAT:
        gc_sat = v;
        break;
    case GL_DOF_MODE:
        if (!df_fault || !v) df_mode = v;
        break;
    case GL_DOF_RADIUS:
        df_radius = v;
        break;
    case GL_DOF_PROFILE:
        df_profile = v;
        break;
    case GL_NATIVE_SCENE:
    case GL_NATIVE_OBJECT:
        if (gp_live_root && gp_live_root == gp_native_root())
            gp_native_distance(a, 0, 1, v);
        break;
    }
    gr_enabled = g_limit != 0 || pl_enabled || g_live_ao || g_soft_particles || gc_enabled || df_mode || gb_enabled;
}
static void gp_live_snapshot(PsuGraphicsLive* s)
{
    for(u32 i=0;i<DB_COUNT;++i)s->buffers[i]=(PsuGraphicsBuffer){0};
#if PSU_BLOOM_OPTICAL
    s->glow_captures=gb_glow_captures;s->glow_uses=gb_glow_uses;
    s->glow_bypass=gb_glow_bypass_departures;s->glow_departures=gb_glow_departures;
#else
    s->glow_captures=s->glow_uses=s->glow_bypass=s->glow_departures=0;
#endif
    s->available = gp_live_available();
    s->faults = gp_live_faults();
    s->pending = gp_live_action;
    s->capturing = g_capture_active || g_capture_requested;
    s->pack_count = fs_pack_count;
    s->ms_proven = ms_proven;
    s->ssaa_supported = ga_ssaa_supported;
    s->value[GL_MSAA] = ms_request;
    s->value[GL_CUTOUT] = ga_mode && !ga_paused;
    s->value[GL_LIGHT] = pl_enabled;
    s->value[GL_BLOOM] = gb_enabled;
    s->value[GL_AO] = g_live_ao;
    s->value[GL_FORWARD] = fw_enabled;
    s->value[GL_SOFT] = g_soft_particles;
    s->value[GL_GRADE] = gc_enabled;
    s->value[GL_SDF] = fs_enabled;
    s->value[GL_AO_PHASES] = g_ao_phases;
    s->value[GL_BLOOM_STRENGTH] = gb_strength;
    s->value[GL_BLOOM_THRESHOLD] = gb_threshold;
    s->value[GL_BLOOM_VIEW] = gb_view;
    s->value[GL_CAPTURE] = 0;
    s->value[GL_MATERIAL_ID] = mt_debug;
    s->value[GL_MATERIAL_LIGHT] = mt_light;
    s->value[GL_BLOOM_KNEE] = gb_knee;
    s->value[GL_BLOOM_PEAK] = gb_peak;
    s->value[GL_BLOOM_SPREAD] = gb_spread;
    s->value[GL_BLOOM_COARSE] = gb_coarse;
    s->value[GL_BLOOM_LEVELS] = gb_levels;
    s->value[GL_GRADE_GAMMA] = gc_gamma;
    s->value[GL_GRADE_SAT] = gc_sat;
    s->value[GL_NATIVE_SCENE] = s->value[GL_NATIVE_OBJECT] = ~0u;
    if (feature_enabled(FEATURE_LIVE_GRAPHICS_TEST))
    {
        gp_native_distance(GL_NATIVE_SCENE, &s->value[GL_NATIVE_SCENE], 0, 0);
        gp_native_distance(GL_NATIVE_OBJECT, &s->value[GL_NATIVE_OBJECT], 0, 0);
    }
    s->ms_frames = ms_frames;
    s->bloom_runs = gb_runs;
    s->lit_draws = pl_draws;
    s->ao_runs = rp_live_runs;
    s->soft_draws = sp_draws;
    s->grade_runs = gc_runs;
    s->sdf_draws = fs_draws;
    s->material_masks = mt_mask_count;
    s->material_draws = md_draws;
    s->material_lit_draws = md_lit_draws;
    s->value[GL_DOF_MODE] = df_mode;
    s->value[GL_DOF_RADIUS] = df_radius;
    s->value[GL_DOF_PROFILE] = df_profile;
#if PSU_BLOOM_OPTICAL
    s->value[GL_GLOW_GAIN]=gb_glow_gain;
    s->value[GL_GLARE_SHAPE]=gb_glare_shape;
#else
    s->value[GL_GLOW_GAIN]=s->value[GL_GLARE_SHAPE]=0;
#endif
    s->dof_runs = df_runs;
    s->dof_skips = df_skips;
    s->dof_actual = df_actual;
    s->forward_queued = fw_queued;
    s->forward_draws = fw_draws;
    s->forward_baseline = fw_baseline;
    s->forward_lost = rp_forward_lost;
}
