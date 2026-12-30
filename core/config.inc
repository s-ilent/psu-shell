#include "ui_scale.h"
#include "controller_actions.h"
#include "controller_profiles.h"
#include "config_parse.h"
#include "install_dependency.h"
static CaConfig ca_config;
static CaProfiles ca_profiles;
#ifdef HOST_TEST
static void* ca_allocate(u32 n)
{
    return malloc(n);
}
static void ca_release(void* p)
{
    free(p);
}
#else
static void* ca_allocate(u32 n)
{
    return HeapAlloc(GetProcessHeap(), 0, n);
}
static void ca_release(void* p)
{
    HeapFree(GetProcessHeap(), 0, p);
}
#endif
static const char* const ca_keys[CA_ACTIONS] = {
    "Cancel",        "Confirm",     "Attack", "PhotonArt", "LockOn", "SwitchWeapon", "PageLeft", "PageRight",
    "CharacterInfo", "FirstPerson", "Select", "Menu",      "DpadUp", "DpadRight",    "DpadDown", "DpadLeft"};
/* One startup INI beside the proxy, not relative to the working directory.
   Missing-file public preview defaults select SDL3, mesh AF, scene MSAA and cutout AA. Unknown keys are reserved
   for other features. No registry/INI profile API or CRT under loader lock. */
static u32 b_config_rate = 120;
/* HighFPS has one visual policy. Subsystem flags are session-local debug
   overrides, never persistent settings. Diagnostics remain opt-in. */
static int b_config_camera = 1, b_config_lod_pose = 1, b_config_model = 1, b_config_native = 1,
           b_config_native_smooth = 1, b_config_native_audit = 0, b_config_lod_world = 1, b_config_material = 1;
static int b_particle_audit = 0, b_particle_move = 1;
static void b_config_visual_defaults(void)
{
    b_config_camera = b_config_lod_pose = b_config_model = b_config_native = b_config_native_smooth =
        b_config_lod_world = b_config_material = b_particle_move = 1;
    b_config_native_audit = b_particle_audit = 0;
}
static u32 audio_speaker_compat = 0, audio_effects_volume = 100;
#define FEATURE_CONFIG_CAP PSU_INI_CAP
static u32 enabled_features = FEATURE_DEFAULT_MASK;
static u32 display_width, display_height; /* zero pair = native resolution table */
static u32 scene_fov_percent = 100;
static int scene_camera_live_installed;
static u32 graphics_msaa_samples = 8, graphics_ao_phases = 2, graphics_object_effect_capacity = 128;
static u32 graphics_distance_scale = 100, graphics_dof_scale = 100, graphics_low_detail_limit = 0,
           graphics_high_detail_limit = 0, graphics_model_capacity = 100;
static int config_state; /* 0=defaults (missing), 1=loaded, -1=invalid/unreadable */
static int feature_enabled(u32 id)
{
    return id < 32 && (enabled_features & (1u << id)) != 0;
}
static int scene_camera_aspect_requested(void)
{
    return feature_enabled(FEATURE_RESOLUTION) && psu_uniform_fit_display(display_width, display_height);
}
static int scene_camera_requested(void)
{
    return scene_fov_percent != 100 || scene_camera_aspect_requested();
}
/* Use the existing opt-in prepared graphics/debug policy; no new INI key. */
static int scene_camera_live_requested(void)
{
    return feature_enabled(FEATURE_LIVE_GRAPHICS_TEST) && feature_enabled(FEATURE_DEBUG) &&
           feature_enabled(FEATURE_RENDER) && feature_enabled(FEATURE_TIMING);
}
/* Debug is optional at build time; only a linked frontend may request dependencies. */
static u32 config_effective_features(u32 requested, int has_overlay)
{
    return install_expand(requested,has_overlay);
}

static int config_space(char c)
{
    return c == ' ' || c == '\t' || c == '\r';
}
/* Resolution admission uses the same domain policy as the parser. */
static int display_size_valid(u32 w, u32 h)
{
    return psu_display_pair(w, h);
}
#ifdef HOST_TEST
#include "config_parse_impl.inc"
#endif
static void publish_config(const PsuStartupConfig* d, u32* result)
{
    audio_speaker_compat = d->audio_speakers;
    audio_effects_volume = d->audio_effects;
    graphics_object_effect_capacity = d->effect_capacity;
    graphics_distance_scale = d->distance;
    graphics_dof_scale = d->dof;
    graphics_low_detail_limit = d->low_detail;
    graphics_high_detail_limit = d->high_detail;
    graphics_model_capacity = d->model_capacity;
    scene_fov_percent = d->fov;
    display_width = d->w;
    display_height = d->h;
    ui_scale_percent = d->scale;
    graphics_msaa_samples = d->samples;
    graphics_ao_phases = d->phases;
    b_config_rate = d->rate;
    b_config_visual_defaults();
    *result = d->flags;
}
#ifdef HOST_TEST
static int parse_config(const char* buf, u32 len, u32* result)
{
    PsuStartupConfig values;
    if (!psu_config_parse(buf, len, &values, &ca_config, &ca_profiles, ca_allocate, ca_release))
        return 0;
    publish_config(&values, result);
    return 1;
}
#else
static void read_config(HANDLE dll)
{
    PsuStartupConfig values;
    /* A missing INI must still initialize the default SDL action bindings. */
    ca_defaults_init(&ca_config);
    config_state = psu_config_load(dll, &values, &ca_config, &ca_profiles, ca_allocate, ca_release);
    if (config_state == 1)
        publish_config(&values, &enabled_features);
}
#endif
