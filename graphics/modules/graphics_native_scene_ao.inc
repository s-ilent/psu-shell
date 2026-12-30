/* Native scene material variants. No scene-colour source. Shared entries are
 * compiled once even where the original manager has several aliases. */
#include "native_normal_ao_vs_source.inc"
#include "native_scene_ao_ps_source.inc"
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
#include "native_fog_variant.inc"
#endif
enum
{
    NS_N_VS,
    NS_N_G,
    NS_N_AO,
    NS_T1N_VS,
    NS_T1N_G,
    NS_T1N_AO,
    NS_C1T0_VS,
    NS_C2T0_VS,
    NS_C1T1_VS,
    NS_T1_VS,
    NS_SCALED_T2_VS,
    NS_C1T2_VS,
    NS_C2T2_VS,
    NS_C1T0_G,
    NS_C2T0_G,
    NS_T1_G,
    NS_CALLBACK_G,
    NS_C1T0_AO,
    NS_C2T0_AO,
    NS_T1_AO,
    NS_T1_STRICT_AO,
    NS_INVERTED_AO,
    NS_TERRAIN_AO,
    NS_CALLBACK_AO,
    NS_CALLBACK_DESERT_AO,
    NS_AO_COUNT
};
static const struct
{
    const char* name;
    unsigned vertex;
} ns_ao_entries[NS_AO_COUNT] = {{"NativeNVS", 1},
                                {"NativeNGeometry", 0},
                                {"NativeNAO", 0},
                                {"NativeT1NVS", 1},
                                {"NativeT1NGeometry", 0},
                                {"NativeT1NAO", 0},
                                {"BakedC1T0VS", 1},
                                {"BakedC2T0VS", 1},
                                {"BakedC1T1VS", 1},
                                {"BakedT1VS", 1},
                                {"BakedScaledT2VS", 1},
                                {"BakedC1T2VS", 1},
                                {"BakedC2T2VS", 1},
                                {"BakedC1T0Geometry", 0},
                                {"BakedC2T0Geometry", 0},
                                {"BakedT1Geometry", 0},
                                {"BakedCallbackGeometry", 0},
                                {"BakedC1T0AO", 0},
                                {"BakedC2T0AO", 0},
                                {"BakedT1AO", 0},
                                {"BakedT1StrictAO", 0},
                                {"BakedInvertedAO", 0},
                                {"BakedTerrainAO", 0},
                                {"BakedCallbackAO", 0},
                                {"BakedCallbackDesertAO", 0}};
static const unsigned char ns_ao_modes[RP_KIND_COUNT - RP_NATIVE_N][3] = {
    {NS_N_VS, NS_N_G, NS_N_AO},
    {NS_T1N_VS, NS_T1N_G, NS_T1N_AO},
    {NS_C1T0_VS, NS_C1T0_G, NS_C1T0_AO},
    {NS_C2T0_VS, NS_C2T0_G, NS_C2T0_AO},
    {NS_C1T1_VS, NS_T1_G, NS_T1_AO},
    {NS_C1T1_VS, NS_T1_G, NS_T1_STRICT_AO},
    {NS_SCALED_T2_VS, NS_C1T0_G, NS_INVERTED_AO},
    {NS_C1T2_VS, NS_T1_G, NS_TERRAIN_AO},
    {NS_C2T2_VS, NS_T1_G, NS_TERRAIN_AO},
    {NS_T1_VS, NS_T1_G, NS_T1_AO},
    {NS_SCALED_T2_VS, NS_CALLBACK_G, NS_CALLBACK_AO},
    {NS_C1T2_VS, NS_CALLBACK_G, NS_CALLBACK_DESERT_AO},
    {NS_C1T1_VS, NS_T1_G, NS_T1_AO}};
static void* ns_ao_variants[NS_AO_COUNT];
static u32 ns_ao_faults, ns_ao_geometry_draws, ns_ao_baked_geometry_draws;
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
static void* ns_ao_fog_variants[NS_AO_COUNT], *ns_ao_pixel_variants[2][NS_AO_COUNT];
static u32 ns_ao_fog_faults, ns_ao_pixel_faults[2];
#endif
static void ns_ao_free(void)
{
    for (u32 i = 0; i < NS_AO_COUNT; i++)
        ms_release(&ns_ao_variants[i]);
    ns_ao_faults = 0;
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    for (u32 i = 0; i < NS_AO_COUNT; i++)
        ms_release(&ns_ao_fog_variants[i]);
    ns_ao_fog_faults = 0;
    for (u32 mode = 0; mode < 2; mode++)
    {
        for (u32 i = 0; i < NS_AO_COUNT; i++)
            ms_release(&ns_ao_pixel_variants[mode][i]);
        ns_ao_pixel_faults[mode] = 0;
    }
#endif
}
static unsigned ns_ao_index(u32 kind, u32 stage)
{
    return rp_native_material(kind) && stage < 3 ? ns_ao_modes[kind - RP_NATIVE_N][stage] : NS_AO_COUNT;
}
static void ns_ao_disable(u32 kind, u32 stage)
{
    unsigned i = ns_ao_index(kind, stage);
    if (i < NS_AO_COUNT)
        ns_ao_faults |= 1u << i;
}
static void* ns_ao_compile_variant(void* d, u32 kind, u32 stage, u32 fog)
{
    u32 i = ns_ao_index(kind, stage);
    void *blob = 0, *err = 0, **out;
    GBCompile compile;
    GHR h;
    u32 bit, vertex, *faults = &ns_ao_faults;
    const char* entry;
    const void* macros = 0;
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    char fog_entry[64];
#endif
    if (i >= NS_AO_COUNT || fog > 3 || ((fog & 1) && stage != 2) ||
        ((fog & 2) && !rp_native_normal(kind)))
        return 0;
    bit = 1u << i;
    out = &ns_ao_variants[i];
    vertex = ns_ao_entries[i].vertex;
    entry = ns_ao_entries[i].name;
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    if (fog & 2)
    {
        if (!ns_pixel_entry(fog_entry, entry))
            return 0;
        entry = fog_entry;
        macros = ns_variant_macros(fog);
        out = &ns_ao_pixel_variants[fog & 1][i];
        faults = &ns_ao_pixel_faults[fog & 1];
    }
    else if (fog)
    {
        if (!ns_fog_entry(fog_entry, entry))
            return 0;
        entry = fog_entry;
        macros = ns_fog_macros;
        out = &ns_ao_fog_variants[i];
        faults = &ns_ao_fog_faults;
    }
#else
    if (fog)
        return 0;
#endif
    if (*faults & bit)
        return 0;
    if (*out)
        return *out;
    compile = gb_get_compiler();
    if (!compile)
        goto fail;
    h = compile(vertex ? ns_ao_vs_source : ns_ao_ps_source,
                vertex ? sizeof(ns_ao_vs_source) - 1 : sizeof(ns_ao_ps_source) - 1, ns_ao_entries[i].name, macros, 0,
                entry, vertex ? "vs_3_0" : "ps_3_0", 0, 0, &blob, &err);
    if (h < 0 || !blob)
        goto fail;
    h = GM(d, vertex ? 91 : 106, Gshader)(d, GM(blob, 3, GBPointer)(blob), out);
    if (h < 0 || !*out)
        goto fail;
    ms_release(&blob);
    ms_release(&err);
    return *out;
fail:
    gp_compiler_diagnostic(err, "native scene AO compiler: ");
    ms_release(&blob);
    ms_release(&err);
    ms_release(out);
    *faults |= bit;
    g_msg(entry);
    return 0;
}
static void* ns_ao_compile(void* d, u32 kind, u32 stage)
{
    return ns_ao_compile_variant(d, kind, stage, 0);
}
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
static void* ns_ao_fog_shader(void* d, u32 kind)
{
    return ns_ao_compile_variant(d, kind, 2, 1);
}
#endif
static void* ns_ao_shader(void* d, u32 kind)
{
    return ns_ao_compile(d, kind, 2);
}
