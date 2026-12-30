/* Candidate-only shared SM3 source. Original archive identities remain in ns_programs. */
typedef struct
{
    const char* source;
    u32 bytes;
    const char* entry;
    u32 pixel;
} NSSharedProgram;
typedef struct
{
    const char* name;
    u32 pixel, implementation;
} NSSharedMap;
#include "native_shared_source.inc"
#include "native_fog_variant.inc"
static void* ns_shared_compiled[4][COUNT(ns_shared_programs)];
static u8 ns_shared_fault[4][COUNT(ns_shared_programs)];
static void ns_shared_free(void)
{
    for (u32 mode = 0; mode < 4; ++mode)
        for (u32 i = 0; i < COUNT(ns_shared_programs); ++i)
        {
            ms_release(&ns_shared_compiled[mode][i]);
            ns_shared_fault[mode][i] = 0;
        }
}
static void* ns_shared_compile(void* d, u32 archive_id, u32 fog)
{
    const NSProgram* original;
    const NSSharedMap* map;
    const NSSharedProgram* program;
    u32 i;
    char fog_entry[64];
    const char* entry;
    void *blob = 0, *err = 0;
    GBCompile compile;
    GHR h;
    if (fog > 3 || !archive_id || archive_id > COUNT(ns_programs) || COUNT(ns_shared_map) != COUNT(ns_programs))
        return 0;
    original = &ns_programs[archive_id - 1];
    map = &ns_shared_map[archive_id - 1];
    i = map->implementation;
    if (i >= COUNT(ns_shared_programs) || map->pixel != original->pixel || !ns_equal_name(map->name, original->name))
        return 0;
    program = &ns_shared_programs[i];
    if (program->pixel != original->pixel || ns_shared_fault[fog][i])
        return 0;
    entry = program->entry;
    if (fog & 2)
    {
        if ((!ns_equal_name(original->name, "SceneN") && !ns_equal_name(original->name, "SceneT1N")) ||
            !ns_pixel_entry(fog_entry, entry))
            return 0;
        entry = fog_entry;
    }
    else if (fog)
    {
        if ((program->pixel ? program->source != ns_shared_native_scene_material :
                             program->source != ns_shared_native_scene_vertex) ||
            !ns_fog_entry(fog_entry, entry))
            return 0;
        entry = fog_entry;
    }
    if (ns_shared_compiled[fog][i])
        return ns_shared_compiled[fog][i];
    compile = gb_get_compiler();
    if (!compile)
        goto fail;
    h = compile(program->source, program->bytes, original->name, ns_variant_macros(fog), 0, entry,
                program->pixel ? "ps_3_0" : "vs_3_0", 0, 0, &blob, &err);
    if (h < 0 || !blob)
        goto fail;
    h = GM(d, program->pixel ? 106 : 91, Gshader)(d, GM(blob, 3, GBPointer)(blob), &ns_shared_compiled[fog][i]);
    if (h < 0 || !ns_shared_compiled[fog][i])
        goto fail;
    ms_release(&blob);
    ms_release(&err);
    g_msg("shared native shader compiled (candidate)");
    g_msg(entry);
    return ns_shared_compiled[fog][i];
fail:
    gp_compiler_diagnostic(err, "shared native shader candidate: ");
    ms_release(&blob);
    ms_release(&err);
    ms_release(&ns_shared_compiled[fog][i]);
    ns_shared_fault[fog][i] = 1;
    g_msg(entry);
    return 0;
}
/* Never bind a half-shared pair. A failed candidate leaves both outputs null
 * so the caller can use the existing reference pair, then the native pair. */
static int ns_shared_pair_variant(void* d, u32 vs_id, u32 ps_id, void** vs, void** ps, u32 fog)
{
    *vs = *ps = 0;
    if (!vs_id || vs_id > COUNT(ns_programs) || ns_programs[vs_id - 1].pixel ||
        !ps_id || ps_id > COUNT(ns_programs) || !ns_programs[ps_id - 1].pixel)
        return 0;
    void* v = ns_shared_compile(d, vs_id, fog);
    void* p = v ? ns_shared_compile(d, ps_id, fog) : 0;
    if (!v || !p)
        return 0;
    *vs = v;
    *ps = p;
    return 1;
}
static int ns_shared_pair(void* d, u32 vs_id, u32 ps_id, void** vs, void** ps)
{
    return ns_shared_pair_variant(d, vs_id, ps_id, vs, ps, 0);
}
