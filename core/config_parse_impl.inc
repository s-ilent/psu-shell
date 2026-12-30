static char config_lower(char c)
{
    return c >= 'A' && c <= 'Z' ? (char)(c + 'a' - 'A') : c;
}
static int config_equal(const char* a, const char* b, const char* literal)
{
    while (a < b && *literal)
        if (config_lower(*a++) != config_lower(*literal++))
            return 0;
    return a == b && !*literal;
}
static int config_dimension(const char* a, const char* b, u32* value)
{
    u32 n = 0;
    if (a == b)
        return 0;
    while (a < b)
    {
        if (*a < '0' || *a > '9' || n > 819)
            return 0;
        n = n * 10 + (u32)(*a++ - '0');
        if (n > 8192)
            return 0;
    }
    *value = n;
    return 1;
}
typedef struct
{
    u32 flags, seen, w, h, display_seen, scale, scale_seen, settings_seen, rate, samples, samples_seen, phases,
        phases_seen;
    u32 distance, dof, low_detail, high_detail, model_capacity, quality_seen;
    u32 fov, fov_seen;
    u32 effect_capacity, effect_capacity_seen;
    u32 audio_speakers, audio_effects, audio_seen;
    CaConfig controller;
    u32 controller_seen;
    CaProfileParser profiles;
} ConfigDraft;
static int config_event(void* user, const char* section_name, const char* key, const char* value)
{
    ConfigDraft* d = (ConfigDraft*)user;
    const char *a, *b, *eq, *v, *end;
    u32 id = 0;
    int section;
    if (!ca_profile_event(&d->profiles, section_name, key, value))
        return 0;
    if (!key)
        return 1;
    end = section_name + psu_ini_length(section_name);
    section = config_equal(section_name, end, "Features")     ? 1
              : config_equal(section_name, end, "Display")    ? 2
              : config_equal(section_name, end, "UI")         ? 3
              : config_equal(section_name, end, "HighFPS")    ? 4
              : config_equal(section_name, end, "Graphics")   ? 5
              : config_equal(section_name, end, "Controller") ? 6
              : config_equal(section_name, end, "Audio")      ? 7
                                                              : 0;
    if (!section)
        return 1;
    a = key;
    eq = a + psu_ini_length(a);
    v = value;
    b = v + psu_ini_length(v);
    if (section == 7)
    {
        if (config_equal(a, eq, "SpeakerCompatibility"))
        {
            if ((d->audio_seen & 1) || !config_dimension(v, b, &d->audio_speakers) || d->audio_speakers > 1)
                return 0;
            d->audio_seen |= 1;
        }
        else if (config_equal(a, eq, "EffectsVolume"))
        {
            if ((d->audio_seen & 2) || !config_dimension(v, b, &d->audio_effects) || d->audio_effects > 100)
                return 0;
            d->audio_seen |= 2;
        }
        return 1;
    }
    if (section == 6)
    {
        u32 k, n, bit;
        for (k = 0; k < CA_PROFILE_VALUES; k++)
            if (config_equal(a, eq, ca_profile_keys[k]))
                break;
        if (k == CA_PROFILE_VALUES)
            return 1;
        bit = 1u << k;
        if ((d->controller_seen & bit) || !config_dimension(v, b, &n) || !ca_profile_set(&d->controller, k, n))
            return 0;
        d->controller_seen |= bit;
        return 1;
    }
    if (section == 5)
    {
        if (config_equal(a, eq, "FOVPercent"))
        {
            if (d->fov_seen || !config_dimension(v, b, &d->fov) || d->fov < 75 || d->fov > 150)
                return 0;
            d->fov_seen = 1;
        }
        else if (config_equal(a, eq, "MSAASamples"))
        {
            if (d->samples_seen || !config_dimension(v, b, &d->samples) ||
                (d->samples != 2 && d->samples != 4 && d->samples != 8))
                return 0;
            d->samples_seen = 1;
        }
        else if (config_equal(a, eq, "AOPhases"))
        {
            if (d->phases_seen || !config_dimension(v, b, &d->phases) ||
                (d->phases != 1 && d->phases != 2 && d->phases != 4))
                return 0;
            d->phases_seen = 1;
        }
        else if (config_equal(a, eq, "DrawDistanceScale"))
        {
            if ((d->quality_seen & 1) || !config_dimension(v, b, &d->distance) ||
                (d->distance != 100 && d->distance != 125 && d->distance != 150 && d->distance != 200))
                return 0;
            d->quality_seen |= 1;
        }
        else if (config_equal(a, eq, "DepthOfFieldScale"))
        {
            if ((d->quality_seen & 2) || !config_dimension(v, b, &d->dof) ||
                (d->dof != 100 && d->dof != 125 && d->dof != 150))
                return 0;
            d->quality_seen |= 2;
        }
        else if (config_equal(a, eq, "LowDetailLimit"))
        {
            if ((d->quality_seen & 4) || !config_dimension(v, b, &d->low_detail) ||
                (d->low_detail != 0 && d->low_detail != 36 && d->low_detail != 48 && d->low_detail != 64))
                return 0;
            d->quality_seen |= 4;
        }
        else if (config_equal(a, eq, "HighDetailLimit"))
        {
            if ((d->quality_seen & 8) || !config_dimension(v, b, &d->high_detail) ||
                (d->high_detail != 0 && d->high_detail != 72 && d->high_detail != 80 && d->high_detail != 88))
                return 0;
            d->quality_seen |= 8;
        }
        else if (config_equal(a, eq, "ModelCapacity"))
        {
            if ((d->quality_seen & 16) || !config_dimension(v, b, &d->model_capacity) ||
                (d->model_capacity != 100 && d->model_capacity != 120))
                return 0;
            d->quality_seen |= 16;
        }
        else if (config_equal(a, eq, "ObjectEffectCapacity"))
        {
            if (d->effect_capacity_seen || !config_dimension(v, b, &d->effect_capacity) ||
                (d->effect_capacity != 128 && d->effect_capacity != 256 && d->effect_capacity != 512))
                return 0;
            d->effect_capacity_seen = 1;
        }
        return 1;
    }
    if (section == 3)
    {
        if (config_equal(a, eq, "ScalePercent"))
        {
            if (d->scale_seen || !config_dimension(v, b, &d->scale) || d->scale < 50 || d->scale > 100)
                return 0;
            d->scale_seen = 1;
        }
        return 1;
    }
    if (section == 2)
    {
        if (config_equal(a, eq, "Width"))
        {
            if ((d->display_seen & 1) || !config_dimension(v, b, &d->w))
                return 0;
            d->display_seen |= 1;
        }
        else if (config_equal(a, eq, "Height"))
        {
            if ((d->display_seen & 2) || !config_dimension(v, b, &d->h))
                return 0;
            d->display_seen |= 2;
        }
        return 1;
    }
    if (section == 4)
    {
        u32 setting = 0;
        if (config_equal(a, eq, "RenderRate"))
        {
            setting = 1;
            if (config_equal(v, b, "60"))
                d->rate = 60;
            else if (config_equal(v, b, "90"))
                d->rate = 90;
            else if (config_equal(v, b, "120"))
                d->rate = 120;
            else if (config_equal(v, b, "144"))
                d->rate = 144;
            else if (config_equal(v, b, "165"))
                d->rate = 165;
            else if (config_equal(v, b, "180"))
                d->rate = 180;
            else if (config_equal(v, b, "240"))
                d->rate = 240;
            else
                return 0;
        }
        /* Legacy smoothing keys are ignored; only RenderRate persists. */
        if (setting && (d->settings_seen & setting))
            return 0;
        d->settings_seen |= setting;
        return 1;
    }
    if (config_equal(a, eq, "UI"))
        id = FEATURE_UI;
    else if (config_equal(a, eq, "Turbo"))
        id = FEATURE_TURBO;
    else if (config_equal(a, eq, "RenderLifecycle"))
        id = FEATURE_RENDER;
    else if (config_equal(a, eq, "TimingLifecycle"))
        id = FEATURE_TIMING;
    else if (config_equal(a, eq, "InputLifecycle"))
        id = FEATURE_INPUT;
    else if (config_equal(a, eq, "ModernControllers"))
        id = FEATURE_MODERN_CONTROLLER;
    else if (config_equal(a, eq, "DebugOverlay"))
        id = FEATURE_DEBUG;
    else if (config_equal(a, eq, "HighFPS"))
        id = FEATURE_HIGHFPS;
    else if (config_equal(a, eq, "HighPrecisionScene"))
        id = FEATURE_SCENE_PRECISION;
    else if (config_equal(a, eq, "HighPrecisionPresentation"))
        id = FEATURE_PRESENT_PRECISION;
    else if (config_equal(a, eq, "AnisotropicFiltering"))
        id = FEATURE_MESH_FILTER;
    else if (config_equal(a, eq, "SceneMSAA"))
        id = FEATURE_SCENE_MSAA;
    else if (config_equal(a, eq, "CutoutAA"))
        id = FEATURE_CUTOUT_AA;
    else if (config_equal(a, eq, "PerPixelLighting"))
        id = FEATURE_PER_PIXEL;
    else if (config_equal(a, eq, "Bloom"))
        id = FEATURE_BLOOM;
    else if (config_equal(a, eq, "GraphicsCapture"))
        id = FEATURE_GRAPHICS_CAPTURE;
    else if (config_equal(a, eq, "AmbientOcclusion"))
        id = FEATURE_LIVE_AO;
    else if (config_equal(a, eq, "SoftParticles"))
        id = FEATURE_SOFT_PARTICLES;
    else if (config_equal(a, eq, "DisplayGrade"))
        id = FEATURE_DISPLAY_GRADE;
    else if (config_equal(a, eq, "SDFFont"))
        id = FEATURE_SDF_FONT;
    else if (config_equal(a, eq, "LiveGraphicsTesting"))
        id = FEATURE_LIVE_GRAPHICS_TEST;
    else if (config_equal(a, eq, "SpatialElevation"))
        id = FEATURE_SPATIAL_ELEVATION;
    else if (config_equal(a, eq, "AudioDiagnostics"))
        id = FEATURE_AUDIO_DIAGNOSTICS;
    if (!id)
        return 1;
    if ((d->seen & (1u << id)) || b - v != 1 || (*v != '0' && *v != '1'))
        return 0;
    d->seen |= 1u << id;
    if (*v == '1')
        d->flags |= 1u << id;
    else
        d->flags &= ~(1u << id);
    return 1;
}
PSU_CONFIG_LINKAGE int psu_config_parse(const char* buf, u32 len, PsuStartupConfig* out,
                                      CaConfig* controller, CaProfiles* profiles,
                                      CaAlloc allocate, CaFree release)
{
    ConfigDraft draft, *d = &draft;
    d->flags = FEATURE_DEFAULT_MASK;
    d->seen = d->w = d->h = d->display_seen = d->scale_seen = d->settings_seen = d->samples_seen = d->phases_seen =
        d->controller_seen = 0;
    d->scale = 100;
    d->rate = 120;
    d->samples = 8;
    d->phases = 2;
    d->fov = 100;
    d->fov_seen = 0;
    d->distance = d->dof = d->model_capacity = 100;
    d->low_detail = d->high_detail = d->quality_seen = 0;
    d->effect_capacity = 128;
    d->effect_capacity_seen = 0;
    d->audio_speakers = d->audio_seen = 0;
    d->audio_effects = 100;
    ca_defaults_init(&d->controller);
    ca_profile_parser_init(&d->profiles, allocate, release);
    if (psu_ini_parse(buf, len, config_event, d, allocate, release) ||
        (d->display_seen && d->display_seen != 3) || !psu_display_pair(d->w, d->h) || !ca_valid(&d->controller) ||
        !ca_profile_parser_commit(&d->profiles, &d->controller, profiles))
    {
        ca_profile_parser_discard(&d->profiles);
        return 0;
    }
    *controller = d->controller;
    if (d->w)
        d->flags |= 1u << FEATURE_RESOLUTION;
    if (d->distance != 100 || d->dof != 100)
        d->flags |= 1u << FEATURE_EXTENDED_DETAIL;
    if (d->low_detail || d->high_detail || d->model_capacity != 100)
        d->flags |= 1u << FEATURE_EXTENDED_LOD;
    if (d->effect_capacity != 128)
        d->flags |= 1u << FEATURE_OBJECT_EFFECT_CAPACITY;
    if (d->audio_speakers || d->audio_effects != 100)
        d->flags |= 1u << FEATURE_AUDIO;
    out->audio_speakers = d->audio_speakers;
    out->audio_effects = d->audio_effects;
    out->effect_capacity = d->effect_capacity;
    out->distance = d->distance;
    out->dof = d->dof;
    out->low_detail = d->low_detail;
    out->high_detail = d->high_detail;
    out->model_capacity = d->model_capacity;
    out->fov = d->fov;
    out->w = d->w;
    out->h = d->h;
    out->scale = d->scale;
    out->samples = d->samples;
    out->phases = d->phases;
    out->rate = d->rate;
    out->flags = d->flags;
    return 1;
}
