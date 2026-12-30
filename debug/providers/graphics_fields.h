#pragma once
/* Graphics window: all live graphics options use the shared contract and emit
   the existing PSU_TEST_GRAPHICS command; counters are read-only fields. */
#include "provider_util.h"

namespace psu_debug
{
inline bool graphics_available(const Runtime& r, unsigned action)
{
    return r.snapshot && (r.snapshot->graphics.available & GL_BIT(action)) != 0;
}
inline bool graphics_write(unsigned action, bool boolean, Runtime& r, const Value& v)
{
    if (boolean)
        return emit_graphics(r, action, v.b ? 1u : 0u);
    return emit_graphics(r, action, (unsigned)v.u);
}
/* Name the specific flag, capability or lifecycle state that currently keeps
   a graphics control unavailable instead of showing a bare "unavailable". */
inline const char* graphics_reason(const Runtime& r, uintptr_t action)
{
    if (!r.snapshot)
        return "waiting for debug state";
    const PsuDebugSnapshot& s = *r.snapshot;
    const unsigned a = (unsigned)action;
    if (s.graphics.pending)
        return "Applying at the next native frame boundary";
    if (s.graphics.capturing)
        return "Unavailable while graphics capture is active";
    if (a < GL_COUNT && (s.graphics.faults & GL_BIT(a)))
        return "Graphics hook fault for this device generation";
    if (a == GL_GRADE || a == GL_GRADE_GAMMA || a == GL_GRADE_SAT)
        return "Requires a prepared display-grade hook and supported scene target";
    if (a == GL_GLOW_GAIN || a == GL_GLARE_SHAPE)
        return "Requires prepared bloom";
    if (a == GL_CAPTURE)
        return "Requires GraphicsCapture=1";
    if (a == GL_CUTOUT && !s.graphics.ssaa_supported)
        return "Requires driver SSAA support";
    if (!(s.features & (1u << FEATURE_LIVE_GRAPHICS_TEST)))
        return "Requires LiveGraphicsTesting=1";
    if (a == GL_NATIVE_SCENE || a == GL_NATIVE_OBJECT)
        return "Requires verified native-distance hooks (LiveGraphicsTesting)";
    if (a == GL_MATERIAL_ID || a == GL_MATERIAL_LIGHT)
        return "Requires prepared material hooks (LiveGraphicsTesting=1)";
    return "Graphics hooks unavailable (fault, pending change or unsupported capability)";
}
inline const char* graphics_af_reason(const Runtime& r, uintptr_t)
{
    if (!r.snapshot)
        return "waiting for debug state";
    const PsuDebugSnapshot& s = *r.snapshot;
    if (s.graphics.pending)
        return "Applying at the next native frame boundary";
    if (s.graphics.capturing)
        return "Unavailable while graphics capture is active";
    if (!(s.features & (1u << FEATURE_LIVE_GRAPHICS_TEST)) &&
        !(s.features & (1u << FEATURE_MESH_FILTER)))
        return "Requires LiveGraphicsTesting=1 or AnisotropicFiltering=1";
    return "AF hooks unavailable (fault or lifecycle busy)";
}
inline void register_graphics_fields(DebugCatalog& c)
{
    c.add_window("graphics", "PSU Debug - Graphics", "Graphics", true);
    c.add_section("graphics", "rendering", "Render");
    c.add_section("graphics", "lighting", "Light");
    c.add_section("graphics", "ao", "AO");
    c.add_section("graphics", "bloom", "Bloom");
    c.add_section("graphics", "grade", "Colour");
    c.add_section("graphics", "tuning", "Tune");

    static const Choice msaa_choices[] = {{"Off", 0}, {"2x", 2}, {"4x", 4}, {"8x", 8}};
    static const Choice ao_phase_choices[] = {{"1", 1}, {"2", 2}, {"4", 4}};
    static const Choice dof_choices[] = {{"Native", 0}, {"360", 1}, {"Disk", 2}, {"Disk HQ", 3}};
    static const Choice bloom_view_choices[] = {{"Composite", 0}, {"Bypass", 1}, {"Isolated", 2}, {"Raw glow", 3}};
    static const Choice distance_choices_scene[] = {{"Near##scene", 0}, {"Medium##scene", 1}, {"Far##scene", 2}};
    static const Choice distance_choices_object[] = {{"Near##object", 0}, {"Medium##object", 1}, {"Far##object", 2}};
    auto snap = [](const Runtime& r, uintptr_t) -> bool { return r.snapshot != nullptr; };
    auto avail_action = [](const Runtime& r, uintptr_t arg) -> bool
    {
        return graphics_available(r, (unsigned)arg);
    };
    auto gread = [](const Runtime& r, uintptr_t arg, Value& v) -> bool
    {
        if (!r.snapshot || (unsigned)arg >= GL_COUNT)
            return false;
        v = Value::of(r.snapshot->graphics.value[(unsigned)arg]);
        return true;
    };
    auto gwrite_u = [](Runtime& r, uintptr_t arg, const Value& v) -> bool
    {
        return emit_graphics(r, (unsigned)arg, (unsigned)v.u);
    };
    auto gwrite_b = [](Runtime& r, uintptr_t arg, const Value& v) -> bool
    {
        return emit_graphics(r, (unsigned)arg, v.b ? 1u : 0u);
    };
    auto add_toggle = [&](const char* id, const char* label, const char* section, unsigned action)
    {
        add_bool(c, id, label, "graphics", section, 0,
                 [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                 {
                     if (!r.snapshot || (unsigned)arg >= GL_COUNT)
                         return false;
                     v = Value::of(r.snapshot->graphics.value[(unsigned)arg] != 0);
                     return true;
                 },
                 gwrite_b, avail_action, action, "core/graphics_live.h", graphics_reason);
    };
    auto add_slider = [&](const char* id, const char* label, const char* section, unsigned action, int lo, int hi)
    {
        add_uint_range(c, id, label, "graphics", section, 0, (uint64_t)lo, (uint64_t)hi, gread, gwrite_u, avail_action,
                       action, "core/graphics_live.h", nullptr, 0, graphics_reason);
    };

    /* Rendering. */
    add_uint(c, "graphics.rendering.msaa", "Scene antialiasing", "graphics", "rendering", 0, 8, gread, gwrite_u,
             avail_action, GL_MSAA, "core/graphics_live.h", msaa_choices, 4, graphics_reason);
    add_toggle("graphics.rendering.cutout", "Cutout supersampling", "rendering", GL_CUTOUT);
    add_action(c, "graphics.rendering.capture", "Capture graphics", "graphics", "rendering", 0,
               [](Runtime& r, uintptr_t arg, const Value&) -> bool
               {
                   return emit_graphics(r, (unsigned)arg, 1);
               },
               avail_action, GL_CAPTURE, "graphics/modules/graphics_live.inc", graphics_reason);
    auto add_graphics_counter = [&](const char* id, const char* label, const char* section, unsigned value_sel)
    {
        add_uint(c, id, label, "graphics", section, F_READ_ONLY, UINT32_MAX,
                 [](const Runtime& r, uintptr_t arg, Value& v) -> bool
                 {
                     if (!r.snapshot)
                         return false;
                     const PsuGraphicsLive& g = r.snapshot->graphics;
                     switch ((unsigned)arg)
                     {
                     case 0: v = Value::of(g.available); break;
                     case 1: v = Value::of(g.faults); break;
                     case 2: v = Value::of(g.pending); break;
                     case 3: v = Value::of(g.capturing); break;
                     case 4: v = Value::of(g.pack_count); break;
                     case 5: v = Value::of(g.ms_proven); break;
                     case 6: v = Value::of(g.ssaa_supported); break;
                     case 7: v = Value::of(g.ms_frames); break;
                     case 8: v = Value::of(g.bloom_runs); break;
                     case 9: v = Value::of(g.lit_draws); break;
                     case 10: v = Value::of(g.ao_runs); break;
                     case 11: v = Value::of(g.soft_draws); break;
                     case 12: v = Value::of(g.grade_runs); break;
                     case 13: v = Value::of(g.sdf_draws); break;
                     case 14: v = Value::of(g.material_masks); break;
                     case 15: v = Value::of(g.material_draws); break;
                     case 16: v = Value::of(g.material_lit_draws); break;
                     case 17: v = Value::of(r.snapshot->af_draws); break;
                     case 18: v = Value::of(r.snapshot->af_samplers); break;
                     case 19: v = Value::of(r.snapshot->af_fault); break;
                     case 20: v = Value::of(r.snapshot->live_af); break;
                     case 21: v = Value::of(r.snapshot->af_limit); break;
                     case 22: v = Value::of(g.dof_runs); break;
                     case 23: v = Value::of(g.dof_skips); break;
                     case 24: v = Value::of(g.dof_actual); break;
                     case 25: v = Value::of(g.glow_captures); break;
                     case 26: v = Value::of(g.glow_uses); break;
                     case 27: v = Value::of(g.glow_bypass); break;
                     case 28: v = Value::of(g.glow_departures); break;
                     default: return false;
                     }
                     return true;
                 },
                 nullptr, snap, value_sel, "core/graphics_live.h");
    };
    add_graphics_counter("graphics.rendering.available", "Graphics available mask", "rendering", 0);
    add_graphics_counter("graphics.rendering.faults", "Graphics faults mask", "rendering", 1);
    add_graphics_counter("graphics.rendering.pending", "Graphics pending", "rendering", 2);
    add_graphics_counter("graphics.rendering.capturing", "Graphics capturing", "rendering", 3);
    add_graphics_counter("graphics.rendering.ms_frames", "MSAA resolve frames", "rendering", 7);
    add_graphics_counter("graphics.rendering.ms_proven", "MSAA resolve proven", "rendering", 5);
    add_graphics_counter("graphics.rendering.ssaa_supported", "SSAA supported", "rendering", 6);

    /* Filtering. */
    add_bool(c, "graphics.filtering.af", "Anisotropic filtering", "graphics", "rendering", 0,
             PSU_DEBUG_READ(r.snapshot->live_af != 0),
             [](Runtime& r, uintptr_t, const Value& v) -> bool { return emit_af(r, v.b); },
             PSU_DEBUG_AVAIL((r.snapshot->live_available & PSU_TEST_AF) != 0), 0, "core/graphics_live.h",
             graphics_af_reason);
    add_graphics_counter("graphics.filtering.af_limit", "AF limit", "rendering", 21);
    add_graphics_counter("graphics.filtering.af_draws", "AF draws this frame", "rendering", 17);
    add_graphics_counter("graphics.filtering.af_samplers", "AF samplers this frame", "rendering", 18);
    add_graphics_counter("graphics.filtering.af_fault", "AF restore fault", "rendering", 19);
    add_graphics_counter("graphics.filtering.live_af", "AF live requested", "rendering", 20);

    /* Lighting and effects toggles. */
    add_toggle("graphics.lighting.per_pixel", "Per-pixel lighting (Experimental)", "lighting", GL_LIGHT);
    add_toggle("graphics.lighting.material_light", "Character material lighting (Experimental)", "lighting", GL_MATERIAL_LIGHT);
    add_toggle("graphics.lighting.material_id", "Candidate material IDs", "lighting", GL_MATERIAL_ID);
    add_toggle("graphics.lighting.ao", "Ambient occlusion (Experimental)", "ao", GL_AO);
    add_toggle("graphics.lighting.forward", "Ordered forward (experimental)", "ao", GL_FORWARD);
    add_uint(c, "graphics.lighting.ao_phases", "GTAO phases", "graphics", "ao", 0, 4, gread, gwrite_u,
             avail_action, GL_AO_PHASES, "core/graphics_live.h", ao_phase_choices, 3, graphics_reason);
    add_toggle("graphics.lighting.soft", "Soft particles (Experimental)", "lighting", GL_SOFT);
    add_graphics_counter("graphics.lighting.lit_draws", "Lighting draws", "lighting", 9);
    add_graphics_counter("graphics.lighting.ao_runs", "AO runs", "ao", 10);
    add_graphics_counter("graphics.lighting.soft_draws", "Soft particle draws", "lighting", 11);
    add_graphics_counter("graphics.lighting.material_masks", "Material masks", "lighting", 14);
    add_graphics_counter("graphics.lighting.material_draws", "Material draws", "lighting", 15);
    add_graphics_counter("graphics.lighting.material_lit_draws", "Material lit draws", "lighting", 16);

    /* Post effects. */
    add_uint(c, "graphics.effects.dof_mode", "Depth of field (Experimental)", "graphics", "rendering", 0, 3, gread, gwrite_u,
             avail_action, GL_DOF_MODE, "core/graphics_live.h", dof_choices, 4, graphics_reason);
    add_slider("graphics.effects.dof_radius", "DoF radius (reference px)", "rendering", GL_DOF_RADIUS, 2, 32);
    add_toggle("graphics.effects.dof_profile", "Strong console depth profile", "rendering", GL_DOF_PROFILE);
    add_graphics_counter("graphics.effects.dof_runs", "DoF runs", "rendering", 22);
    add_graphics_counter("graphics.effects.dof_skips", "DoF skips", "rendering", 23);
    add_graphics_counter("graphics.effects.dof_actual", "DoF applied mode", "rendering", 24);
    add_toggle("graphics.effects.bloom", "Bloom (Experimental)", "bloom", GL_BLOOM);
    add_slider("graphics.effects.bloom_strength", "Bloom strength", "bloom", GL_BLOOM_STRENGTH, 0, 100);
    add_slider("graphics.effects.bloom_threshold", "Bloom threshold", "bloom", GL_BLOOM_THRESHOLD, 0, 100);
    add_uint(c, "graphics.effects.bloom_view", "Bloom view", "graphics", "bloom", 0, 3, gread, gwrite_u,
             avail_action, GL_BLOOM_VIEW, "core/graphics_live.h", bloom_view_choices, 4, graphics_reason);
    add_toggle("graphics.effects.grade", "Colour grading (GT7 SDR) (Experimental)", "grade", GL_GRADE);
    add_toggle("graphics.effects.sdf", "Prebaked SDF fonts (Experimental)", "grade", GL_SDF);
    add_graphics_counter("graphics.effects.bloom_runs", "Bloom runs", "bloom", 8);
    add_graphics_counter("graphics.effects.glow_captures", "Glow captures", "bloom", 25);
    add_graphics_counter("graphics.effects.glow_uses", "Glow uses", "bloom", 26);
    add_graphics_counter("graphics.effects.glow_bypass", "Native glare bypass exits", "bloom", 27);
    add_graphics_counter("graphics.effects.glow_departures", "Native glare departures", "bloom", 28);
    add_graphics_counter("graphics.effects.grade_runs", "Grade runs", "grade", 12);
    add_graphics_counter("graphics.effects.sdf_draws", "SDF draws", "grade", 13);
    add_graphics_counter("graphics.effects.pack_count", "SDF font pack tiles", "grade", 4);

    /* Tuning. */
    add_uint(c, "graphics.tuning.native_scene_distance", "Scene distance", "graphics", "tuning", 0, 2, gread,
             gwrite_u, avail_action, GL_NATIVE_SCENE, "core/graphics_live.h", distance_choices_scene, 3,
             graphics_reason);
    add_uint(c, "graphics.tuning.native_object_distance", "Object distance", "graphics", "tuning", 0, 2, gread,
             gwrite_u, avail_action, GL_NATIVE_OBJECT, "core/graphics_live.h", distance_choices_object, 3,
             graphics_reason);
    add_slider("graphics.tuning.bloom_knee", "Bloom soft knee", "bloom", GL_BLOOM_KNEE, 0, 100);
    add_slider("graphics.tuning.bloom_peak", "Bloom peak retention", "bloom", GL_BLOOM_PEAK, 0, 100);
    add_slider("graphics.tuning.bloom_spread", "Bloom spread", "bloom", GL_BLOOM_SPREAD, 25, 300);
    add_slider("graphics.tuning.bloom_coarse", "Bloom coarse weight", "bloom", GL_BLOOM_COARSE, 0, 100);
    add_slider("graphics.tuning.bloom_levels", "Bloom levels", "bloom", GL_BLOOM_LEVELS, 0, 7);
    add_slider("graphics.tuning.glow_gain", "Authored glow gain (%)", "bloom", GL_GLOW_GAIN, 0, 800);
    add_slider("graphics.tuning.glare_shape", "Glare shape mix (%)", "bloom", GL_GLARE_SHAPE, 0, 100);
    add_slider("graphics.tuning.grade_gamma", "Input gamma x100", "grade", GL_GRADE_GAMMA, 100, 300);
    add_slider("graphics.tuning.grade_sat", "Saturation percent", "grade", GL_GRADE_SAT, 0, 150);
}
} // namespace psu_debug
