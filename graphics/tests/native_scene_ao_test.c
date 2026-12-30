/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t u32;
typedef int32_t GHR;
#define GM(o, i, T) ((T)(*(void***)(o))[i])
typedef GHR (*Gshader)(void*, const u32*, void**);
typedef void* (*GBPointer)(void*);
typedef GHR (*GBCompile)(const void*, u32, const char*, const void*, void*, const char*, const char*, u32, u32, void**,
                         void**);
static int compile_calls, create_calls, live_objects, diagnostics, fail_compile, fail_create;
static void* vt[110];
typedef struct
{
    void** vt;
    int live;
} Obj;
static Obj objs[512];
static unsigned used;
static Obj device = {vt, 1};
static Obj* make(void)
{
    HOST_CHECK(used < sizeof objs / sizeof objs[0]);
    Obj* o = &objs[used++];
    o->vt = vt;
    o->live = 1;
    live_objects++;
    return o;
}
static void ms_release(void** p)
{
    if (*p)
    {
        Obj* o = *p;
        HOST_CHECK(o->live);
        o->live = 0;
        live_objects--;
        *p = 0;
    }
}
static GHR compile_mock(const void* s, u32 n, const char* name, const void* m, void* i, const char* entry,
                        const char* profile, u32 flags, u32 effect, void** out, void** err)
{
    (void)i;
    (void)flags;
    (void)effect;
    HOST_CHECK(s && n == strlen(s) && name && entry);
    if (m)
    {
        const char* const* macro = m;
        HOST_CHECK(!strcmp(macro[1], "1") && !strncmp(name, entry, strlen(name)));
        if (!strcmp(macro[0], "PSU_NATIVE_PIXEL_LIGHT"))
        {
            HOST_CHECK(!strcmp(entry + strlen(name), "Pixel"));
            if (macro[2])
                HOST_CHECK(!strcmp(macro[2], "PSU_NATIVE_TABLE_FOG") && !strcmp(macro[3], "1") && !macro[4] && !macro[5] && !strcmp(profile, "ps_3_0"));
        }
        else
            HOST_CHECK(!strcmp(macro[0], "PSU_NATIVE_TABLE_FOG") && !macro[2] && !macro[3] && !strcmp(entry + strlen(name), "Fog") && !strcmp(profile, "ps_3_0"));
    }
    else
        HOST_CHECK(!strcmp(name, entry));
    HOST_CHECK(!strcmp(profile, "vs_3_0") || !strcmp(profile, "ps_3_0"));
    HOST_CHECK(strstr(s, entry));
    if (++compile_calls == fail_compile)
    {
        *err = make();
        return -1;
    }
    *out = make();
    return 0;
}
static GBCompile gb_get_compiler(void)
{
    return compile_mock;
}
static void* blob_pointer(void* p)
{
    return p;
}
static GHR create_mock(void* d, const u32* code, void** out)
{
    HOST_CHECK(d == &device && code);
    if (++create_calls == fail_create)
        return -1;
    *out = make();
    return 0;
}
static void gp_compiler_diagnostic(void* p, const char* prefix)
{
    (void)p;
    HOST_CHECK(prefix);
    diagnostics++;
}
static void g_msg(const char* s)
{
    HOST_CHECK(s && *s);
}
#include "world_ao_policy.inc"
#include "graphics_native_scene_ao.inc"
int main(void)
{
    vt[3] = blob_pointer;
    vt[91] = vt[106] = create_mock;
    const unsigned expected[][3] = {{NS_N_VS, NS_N_G, NS_N_AO},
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
    for (unsigned k = 0; k <= RP_KIND_COUNT; k++)
        for (unsigned s = 0; s < 4; s++)
        {
            if (k >= RP_NATIVE_N && k < RP_KIND_COUNT && s < 3)
            {
                unsigned e = expected[k - RP_NATIVE_N][s];
                HOST_CHECK(ns_ao_index(k, s) == e && ns_ao_entries[e].vertex == (s == 0));
                HOST_CHECK(ns_ao_compile(&device, k, s));
            }
            else
                HOST_CHECK(!ns_ao_compile(&device, k, s));
        }
    HOST_CHECK(compile_calls == NS_AO_COUNT && create_calls == NS_AO_COUNT && live_objects == NS_AO_COUNT);
    HOST_CHECK(ns_ao_shader(&device, RP_BAKED_C1T1) == ns_ao_shader(&device, RP_BAKED_T1));
    HOST_CHECK(ns_ao_shader(&device, RP_BAKED_C2T1) != ns_ao_shader(&device, RP_BAKED_C1T1));
    HOST_CHECK(ns_ao_shader(&device, RP_BAKED_DESERT) == ns_ao_shader(&device, RP_BAKED_C2T2));
    ns_ao_free();
    HOST_CHECK(!live_objects && !ns_ao_faults);
    fail_compile = compile_calls + 1;
    HOST_CHECK(!ns_ao_shader(&device, RP_BAKED_C1T1));
    HOST_CHECK(ns_ao_faults == (1u << NS_T1_AO) && diagnostics == 1 && !live_objects);
    HOST_CHECK(!ns_ao_shader(&device, RP_BAKED_T1) && compile_calls == fail_compile);
    HOST_CHECK(ns_ao_shader(&device, RP_BAKED_C2T1));
    fail_create = create_calls + 1;
    HOST_CHECK(!ns_ao_shader(&device, RP_BAKED_CALLBACK_DESERT) && diagnostics == 2);
    HOST_CHECK(ns_ao_shader(&device, RP_BAKED_CALLBACK));
    ns_ao_disable(RP_BAKED_C1T0, 1);
    HOST_CHECK(!ns_ao_compile(&device, RP_BAKED_C1T2, 1));
    HOST_CHECK(ns_ao_shader(&device, RP_BAKED_C1T0));
    ns_ao_free();
    HOST_CHECK(!live_objects && !ns_ao_faults);
    HOST_CHECK(ns_ao_shader(&device, RP_BAKED_T1));
    ns_ao_free();
    HOST_CHECK(!live_objects);
    for (unsigned k = 0; k <= RP_KIND_COUNT; k++)
        for (unsigned stage = 0; stage < 4; stage++)
        {
            HOST_CHECK(!ns_ao_compile_variant(&device, k, stage, 4));
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
            HOST_CHECK(!!ns_ao_compile_variant(&device, k, stage, 1) ==
                       (k >= RP_NATIVE_N && k < RP_KIND_COUNT && stage == 2));
#else
            HOST_CHECK(!ns_ao_compile_variant(&device, k, stage, 1));
#endif
        }
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    HOST_CHECK(live_objects == 10 && !ns_ao_faults && !ns_ao_fog_faults);
    ns_ao_free();
    for (unsigned k = RP_NATIVE_N; k < RP_KIND_COUNT; k++)
    {
        unsigned bit = 1u << ns_ao_index(k, 2);
        fail_compile = compile_calls + 1;
        HOST_CHECK(!ns_ao_fog_shader(&device, k) && ns_ao_fog_faults == bit && !ns_ao_faults);
        int before = compile_calls;
        HOST_CHECK(!ns_ao_fog_shader(&device, k) && compile_calls == before);
        HOST_CHECK(ns_ao_shader(&device, k));
        ns_ao_free();
        HOST_CHECK(!live_objects && !ns_ao_faults && !ns_ao_fog_faults);
        fail_create = create_calls + 1;
        HOST_CHECK(!ns_ao_fog_shader(&device, k) && ns_ao_fog_faults == bit && !live_objects);
        HOST_CHECK(ns_ao_shader(&device, k));
        ns_ao_free();
        fail_compile = compile_calls + 1;
        HOST_CHECK(!ns_ao_shader(&device, k) && ns_ao_faults == bit && !ns_ao_fog_faults);
        HOST_CHECK(ns_ao_fog_shader(&device, k));
        ns_ao_free();
        HOST_CHECK(!live_objects);
    }
#endif
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    for (unsigned k = 0; k <= RP_KIND_COUNT; k++)
        for (unsigned stage = 0; stage < 4; stage++)
        {
            HOST_CHECK(!!ns_ao_compile_variant(&device,k,stage,2) == (rp_native_normal(k) && stage<3));
            HOST_CHECK(!!ns_ao_compile_variant(&device,k,stage,3) == (rp_native_normal(k) && stage==2));
        }
    HOST_CHECK(live_objects == 8);
    ns_ao_free();
    HOST_CHECK(!live_objects);
#endif
    puts("13 native receiver variants / 25 shared entries: cache, compile/create failure isolation, invalid dispatch, "
         "reset and reference balance PASS");
    return 0;
}
