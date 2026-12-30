/* Feature IDs are stable diagnostic identities, not bit positions. */
typedef struct
{
    u32 id;
    const char* name;
    int (*prepare)(void);
} Feature;
static const Feature features[] = {{FEATURE_UI, "ui", prepare_ui},
                                   {FEATURE_TURBO, "turbo", prepare_turbo},
                                   {FEATURE_RENDER, "render_lifecycle", prepare_render},
                                   {FEATURE_INPUT, "input_lifecycle", prepare_input},
                                   {FEATURE_RESOLUTION, "resolution", prepare_resolution},
                                   {FEATURE_HIGHFPS, "high_fps", prepare_highfps},
                                   {FEATURE_GRAPHICS, "graphics", prepare_graphics},
                                   {FEATURE_AUDIO, "audio", prepare_audio},
                                   {FEATURE_SPATIAL_ELEVATION, "spatial_elevation", prepare_spatial_elevation},
                                   {FEATURE_AUDIO_DIAGNOSTICS, "audio_diagnostics", prepare_audio_diagnostics}};
#include "../profiles/executable_identity.h"
#include "../features/spatial_profile_install.inc"
#include "../features/audio_diagnostics_profile_install.inc"
#include "../profiles/clementine_render.inc"
#ifdef PSU_PRESENT_PRECISION
#include "../profiles/clementine_presentation.inc"
#endif
#include "install_dependency.h"
static PsuExecutable active_executable;
static u32 profile_requested_features,profile_admitted_features,install_rejected_owners,install_attempts;
static int scene_camera_installed;
static int prepare_selected_render(void)
{
    /* Profile-specific ABI dispatch stays at the admission boundary. */
    switch (active_executable)
    {
    case PSU_EXEC_AOTI_OFFLINE:
        return prepare_render();
    case PSU_EXEC_PSUC:
    {
        const u32 targets[] = {(u32)hook_render_create,  (u32)hook_render_begin, (u32)hook_render_end,
                               (u32)hook_render_present, (u32)hook_render_reset, (u32)hook_render_release};
#ifdef PSU_PRESENT_PRECISION
        if(feature_enabled(FEATURE_PRESENT_PRECISION)) {
            plan_select_owner(FEATURE_PRESENT_PRECISION);
            if(!verify_clementine_presentation()||!plan_declarations_valid())return -1;
            plan_select_owner(FEATURE_RENDER);
        }
#endif
        return prepare_clementine_render(targets);
    }
    default:
        return -1;
    }
}
static int install_prepare_failure(void)
{
    if(plan_declarations_valid()&&plan_diagnostic()->kind==PLAN_OK)plan_set_error(PLAN_PREPARE_FAILED);
    return -1;
}
static int install_attempt(void)
{
    u32 i;
    int scene=0,live=0,result;
    scene_camera_installed=scene_camera_live_installed=0;
    plan_reset();
    /* Scene policy is independent of the UI toggle. Its native cache is a
       shared dependency with radar, so retain the existing patch owner. */
    if (!(install_rejected_owners&INSTALL_BIT(FEATURE_UI)) && active_executable == PSU_EXEC_AOTI_OFFLINE && (scene_camera_requested() || scene_camera_live_requested()))
    {
        plan_select_owner(FEATURE_UI);
        live = scene_camera_live_requested();
        if (!verify_scene_camera() || (live && !verify_scene_camera_live(feature_enabled(FEATURE_HIGHFPS))) ||
            !stage_scene_camera() || (live && !stage_scene_camera_live()) || !plan_declarations_valid())
            return install_prepare_failure();
        scene = 1;
    }
    for (i = 0; i < COUNT(features); i++)
    {
        if (!feature_enabled(features[i].id) && !(features[i].id == FEATURE_TURBO && feature_enabled(FEATURE_TIMING)))
            continue;
        plan_select_owner(features[i].id);
        int prepared = features[i].id == FEATURE_RENDER              ? prepare_selected_render()
                       : features[i].id == FEATURE_SPATIAL_ELEVATION ? prepare_selected_spatial(active_executable)
                       : features[i].id == FEATURE_AUDIO_DIAGNOSTICS
                           ? prepare_selected_audio_diagnostics(active_executable)
                           : features[i].prepare();
        if (prepared != 1 || !plan_declarations_valid())
            return install_prepare_failure();
    }
    result = commit_plan();
    if (result == 1)
    {
        scene_camera_installed = scene;
        scene_camera_live_installed = live;
    }
    return result;
}
static int install_admit(PsuFeatureExpand expand,int has_overlay)
{
    u32 base=(u32)GetModuleHandleA(0);
    plan_reset();install_rejected_owners=install_attempts=0;
    scene_camera_installed=scene_camera_live_installed=0;
    profile_requested_features=enabled_features;
    active_executable=psu_identify_executable((const u8*)base,4096,base);
    enabled_features=psu_effective_requested_features(active_executable,enabled_features,has_overlay,expand);
    profile_admitted_features=enabled_features;
    if(active_executable==PSU_EXEC_UNKNOWN){plan_set_error(PLAN_PROFILE_UNKNOWN);return -1;}
    if(!psu_executable_capabilities(active_executable)){plan_set_error(PLAN_PROFILE_UNSUPPORTED);return -1;}
    plan_set_image(base,pe_id_u32((const u8*)base+pe_id_u32((const u8*)base+60)+80));
    return 1;
}
/* Strict admission remains the acceptance API: no degraded result can pass. */
static int install_with_config(PsuFeatureExpand expand,int has_overlay)
{
    if(install_admit(expand,has_overlay)!=1)return -1;
    install_attempts=1;return install_attempt();
}
static const char* install_owner_name(u32 owner)
{
    for(u32 j=0;j<COUNT(features);++j)if(features[j].id==owner)return features[j].name;
    if(owner==FEATURE_PRESENT_PRECISION)return "presentation_precision";
    return "none/unknown";
}
static char* install_hex(char* p,const char* end,u32 value)
{
    static const char digits[]="0123456789ABCDEF";
    p=put(p,end,"0x");for(int shift=28;shift>=0;shift-=4)p=put_char(p,end,digits[(value>>shift)&15]);return p;
}
static void announce_install_error(const PlanDiagnostic* d,u32 rejected,u32 remaining)
{
    char line[512],*p=line;const char* end=line+sizeof(line)-3;
    p=put(p,end,"error=");p=put(p,end,plan_error_name(d->kind));
    p=put(p,end," profile=");p=put(p,end,psu_executable_name(active_executable));
    p=put(p,end," owner=");p=put(p,end,install_owner_name(d->owner));
    p=put(p,end," owner_id=");p=dec(p,end,d->owner);
    p=put(p,end," address=");p=install_hex(p,end,d->address);
    p=put(p,end," length=");p=dec(p,end,d->length);
    p=put(p,end," other_owner=");p=put(p,end,install_owner_name(d->other_owner));
    p=put(p,end," other_id=");p=dec(p,end,d->other_owner);
    p=put(p,end," other_address=");p=install_hex(p,end,d->other_address);
    p=put(p,end," other_length=");p=dec(p,end,d->other_length);
    p=put(p,end," rejected_owners=");p=dec(p,end,rejected);
    p=put(p,end," remaining_mask=");p=dec(p,end,remaining);
    emit("install",line,p,sizeof(line));
}
/* Production only: prepare on original bytes, reject affected owners,
 * and rebuild a fresh single atomic transaction. No partial commit or
 * retry after incomplete rollback. The strict gate never calls this. */
static int install_runtime(PsuFeatureExpand expand,int has_overlay)
{
    int result;
    if(install_admit(expand,has_overlay)!=1){announce_install_error(plan_diagnostic(),0,0);return -1;}
    for(install_attempts=1;install_attempts<=32;++install_attempts){
        u32 rejected,remaining;
        result=install_attempt();
        if(result==1)return 1;
        rejected=plan_diagnostic()->reject_mask&~install_rejected_owners;
        if(result==-3||!rejected){announce_install_error(plan_diagnostic(),0,0);return result;}
        install_rejected_owners|=rejected;
        /* UI owns aspect/FOV and its shared native cache; if rejected, do
           not retry independent scene-camera policy through that owner. */
        remaining=install_prune(enabled_features,install_rejected_owners,scene_camera_requested()&&feature_enabled(FEATURE_RESOLUTION));
        announce_install_error(plan_diagnostic(),rejected,remaining);
        enabled_features=remaining;
    }
    return -1;
}

/* Planner fixtures pass already-expanded feature masks. */
static int install(void)
{
    return install_with_config(0, 0);
}

static void announce_features(void)
{
    static int logged;
    char line[640], *p = line;
    u32 i;
    if (logged)
        return;
    logged = 1;
    p = put(p, line + sizeof(line) - 3, "native_profile=");
    p = put(p, line + sizeof(line) - 3, psu_executable_name(active_executable));
    p = put(p, line + sizeof(line) - 3, " requested_mask=");
    p = dec(p, line + sizeof(line) - 3, profile_requested_features);
    p = put(p, line + sizeof(line) - 3, " admitted_mask=");
    p = dec(p, line + sizeof(line) - 3, profile_admitted_features);
    p = put(p, line + sizeof(line) - 3, " rejected_owners=");
    p = dec(p, line + sizeof(line) - 3, install_rejected_owners);
    p = put(p, line + sizeof(line) - 3, " recovery=");
    p = put(p, line + sizeof(line) - 3, install_rejected_owners ? "degraded" : "none");
    p = put(p, line + sizeof(line) - 3, " attempts=");
    p = dec(p, line + sizeof(line) - 3, install_attempts);
    p = put(p, line + sizeof(line) - 3, " effective_mask=");
    p = dec(p, line + sizeof(line) - 3, enabled_features);
    p = put(p, line + sizeof(line) - 3, " scene_camera_installed=");
    p = dec(p, line + sizeof(line) - 3, scene_camera_installed);
    p = put(p, line + sizeof(line) - 3, " scene_camera_live_installed=");
    p = dec(p, line + sizeof(line) - 3, scene_camera_live_installed);
    p = put(p, line + sizeof(line) - 3, " FOVPercent=");
    p = dec(p, line + sizeof(line) - 3, scene_fov_percent);
    emit("install", line, p, sizeof(line));
    p = line;
    p = put(p, line + sizeof(line) - 3, "framework config=");
    p = put(p, line + sizeof(line) - 3,
            config_state < 0 ? "invalid (no patches)"
            : config_state   ? "loaded"
                             : "defaults");
    for (i = 0; i < COUNT(features); i++)
    {
        p = put_char(p, line + sizeof(line) - 3, ' ');
        p = put(p, line + sizeof(line) - 3, features[i].name);
        p = put_char(p, line + sizeof(line) - 3, '=');
        p = put(p, line + sizeof(line) - 3, feature_enabled(features[i].id) ? "1" : "0");
    }
    p = put(p, line + sizeof(line) - 3, " HighPrecisionScene=");
    p = put(p, line + sizeof(line) - 3, feature_enabled(FEATURE_SCENE_PRECISION) ? "1" : "0");
    p = put(p, line + sizeof(line) - 3, " HighPrecisionPresentation=");
    p = put(p, line + sizeof(line) - 3, feature_enabled(FEATURE_PRESENT_PRECISION) ? "1" : "0");
    p = put(p, line + sizeof(line) - 3, " AnisotropicFiltering=");
    p = put(p, line + sizeof(line) - 3, feature_enabled(FEATURE_MESH_FILTER) ? "1" : "0");
    p = put(p, line + sizeof(line) - 3, " SceneMSAA=");
    p = put(p, line + sizeof(line) - 3, feature_enabled(FEATURE_SCENE_MSAA) ? "1" : "0");
    p = put(p, line + sizeof(line) - 3, " CutoutAA=");
    p = put(p, line + sizeof(line) - 3, feature_enabled(FEATURE_CUTOUT_AA) ? "1" : "0");
    p = put(p, line + sizeof(line) - 3, " PerPixelLighting=");
    p = put(p, line + sizeof(line) - 3, feature_enabled(FEATURE_PER_PIXEL) ? "1" : "0");
    p = put(p, line + sizeof(line) - 3, " Bloom=");
    p = put(p, line + sizeof(line) - 3, feature_enabled(FEATURE_BLOOM) ? "1" : "0");
    p = put(p, line + sizeof(line) - 3, " GraphicsCapture=");
    p = put(p, line + sizeof(line) - 3, feature_enabled(FEATURE_GRAPHICS_CAPTURE) ? "1" : "0");
    p = put(p, line + sizeof(line) - 3, " AmbientOcclusion=");
    p = put(p, line + sizeof(line) - 3, feature_enabled(FEATURE_LIVE_AO) ? "1" : "0");
    p = put(p, line + sizeof(line) - 3, " SoftParticles=");
    p = put(p, line + sizeof(line) - 3, feature_enabled(FEATURE_SOFT_PARTICLES) ? "1" : "0");
    p = put(p, line + sizeof(line) - 3, " SDFFont=");
    p = put(p, line + sizeof(line) - 3, feature_enabled(FEATURE_SDF_FONT) ? "1" : "0");
    p = put(p, line + sizeof(line) - 3, " DisplayGrade=");
    p = put(p, line + sizeof(line) - 3, feature_enabled(FEATURE_DISPLAY_GRADE) ? "1" : "0");
    p = put(p, line + sizeof(line) - 3, " AOPhases=");
    p = dec(p, line + sizeof(line) - 3, graphics_ao_phases);
    p = put(p, line + sizeof(line) - 3, " MSAASamples=");
    p = dec(p, line + sizeof(line) - 3, graphics_msaa_samples);
    p = put(p, line + sizeof(line) - 3, " ModernControllers=");
    p = put(p, line + sizeof(line) - 3, feature_enabled(FEATURE_MODERN_CONTROLLER) ? "1" : "0");
    p = put(p, line + sizeof(line) - 3, " timing_lifecycle=");
    p = put(p, line + sizeof(line) - 3, feature_enabled(FEATURE_TIMING) ? "1" : "0");
    p = put(p, line + sizeof(line) - 3, " debug_overlay=");
#ifdef PSU_WITH_IMGUI
    p = put(p, line + sizeof(line) - 3, feature_enabled(FEATURE_DEBUG) ? "1" : "0");
    p = put(p, line + sizeof(line) - 3, " imgui_build=1");
#else
    p = put(p, line + sizeof(line) - 3, feature_enabled(FEATURE_DEBUG) ? "unavailable" : "0");
    p = put(p, line + sizeof(line) - 3, " imgui_build=0");
#endif
    p = put(p, line + sizeof(line) - 3, " planned=");
    p = dec(p, line + sizeof(line) - 3, plan_write_count());
    p = put(p, line + sizeof(line) - 3, " failed_feature=");
    p = dec(p, line + sizeof(line) - 3, plan_failed_owner());
    if (plan_conflict_owner())
    {
        p = put(p, line + sizeof(line) - 3, " conflict_feature=");
        p = dec(p, line + sizeof(line) - 3, plan_conflict_owner());
    }
    emit("install", line, p, sizeof(line));
}
