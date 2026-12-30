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
typedef uint32_t u32;
#include "world_ao_policy.inc"
static int shaders[RP_KIND_COUNT], device, base_fail, character_stale, character_fail;
static unsigned base_compiles, character_checks, character_compiles, world_calls, native_calls, wa_skips, logs,
    releases;
static void *rp_live_shader, *md_lit_ao_shader = &shaders[RP_CHARACTER];
static u32 disabled;
static int rp_compile(void* d, void** out, int live)
{
    HOST_CHECK(d == &device && live);
    base_compiles++;
    *out = &shaders[RP_LIT];
    return !base_fail;
}
static void ms_release(void** p)
{
    if (*p)
        releases++;
    *p = 0;
}
static void g_msg(const char* s)
{
    HOST_CHECK(s && *s);
    logs++;
}
static int md_replay_current(void* d)
{
    HOST_CHECK(d == &device);
    character_checks++;
    return !character_stale;
}
static int md_lit_ao_compile(void* d)
{
    HOST_CHECK(d == &device);
    character_compiles++;
    return !character_fail;
}
static void* ns_ao_shader(void* d, u32 kind)
{
    HOST_CHECK(d == &device && rp_native_material(kind));
    native_calls++;
    return disabled & (1u << kind) ? 0 : &shaders[kind];
}
static void* wa_shader(void* d, u32 kind)
{
    HOST_CHECK(d == &device && rp_world_colour(kind));
    world_calls++;
    return disabled & (1u << kind) ? 0 : &shaders[kind];
}
#include "graphics_replay_shader_select.inc"
int main(void)
{
    unsigned cases = 0;
    for (unsigned k = RP_NATIVE_N; k < RP_KIND_COUNT; k++)
    {
        HOST_CHECK(rp_select_shader(&device, k, 0) == &shaders[k]);
        cases++;
    }
    HOST_CHECK(!base_compiles && native_calls == 13);
    base_fail = 1;
    HOST_CHECK(!rp_select_shader(&device, RP_LIT, 0) && rp_lit_fault && !rp_live_shader && base_compiles == 1 &&
           logs == 1 && releases == 1);
    for (unsigned i = 0; i < 100; i++)
        HOST_CHECK(!rp_select_shader(&device, RP_LIT, 0));
    HOST_CHECK(base_compiles == 1);
    for (unsigned failed = RP_NATIVE_N; failed < RP_KIND_COUNT; failed++)
    {
        disabled = 1u << failed;
        for (unsigned k = RP_NATIVE_N; k < RP_KIND_COUNT; k++)
        {
            HOST_CHECK(rp_select_shader(&device, k, 0) == (k == failed ? 0 : &shaders[k]));
            cases++;
        }
    }
    disabled = 0;
    for (unsigned k = RP_WORLD_COLOUR; k <= RP_WORLD_FIXED_TWO_STAGE; k++)
        for (unsigned scene = 0; scene < 2; scene++)
        {
            unsigned w = world_calls, skips = wa_skips;
            int ok = scene || !rp_world_needs_scene(k);
            HOST_CHECK(rp_select_shader(&device, k, scene) == (ok ? &shaders[k] : 0));
            HOST_CHECK(world_calls == w + (unsigned)ok && wa_skips == skips + (unsigned)!ok);
            cases++;
        }
    disabled = 1u << RP_WORLD_FIXED_TEXTURE;
    HOST_CHECK(!rp_select_shader(&device, RP_WORLD_FIXED_TEXTURE, 0));
    HOST_CHECK(rp_select_shader(&device, RP_WORLD_FIXED_COLOUR, 0));
    disabled = 0;
    character_stale = 1;
    HOST_CHECK(!rp_select_shader(&device, RP_CHARACTER, 0) && character_checks == 1 && !character_compiles);
    character_stale = 0;
    character_fail = 1;
    HOST_CHECK(!rp_select_shader(&device, RP_CHARACTER, 0));
    character_fail = 0;
    HOST_CHECK(rp_select_shader(&device, RP_CHARACTER, 0) == md_lit_ao_shader);
    rp_lit_fault = 0;
    base_fail = 0;
    HOST_CHECK(rp_select_shader(&device, RP_LIT, 0) == &shaders[RP_LIT] && base_compiles == 2);
    HOST_CHECK(rp_select_shader(&device, RP_LIT, 0) == &shaders[RP_LIT] && base_compiles == 2);
    ms_release(&rp_live_shader);
    HOST_CHECK(!rp_select_shader(&device, RP_KIND_COUNT, 1) && !rp_select_shader(&device, UINT32_MAX, 1));
    printf("%u receiver dispatch cases; ordinary shader failure isolated, all native families independent, scene "
           "dependency, stale masks and retry PASS\n",
           cases);
    return 0;
}
