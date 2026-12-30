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
#include <string.h>
#include <stdint.h>
typedef uint32_t u32;
typedef int32_t GHR;
#define WIN
#define GM(o, i, T) ((T)(*(void***)(o))[i])
typedef GHR (*Gout)(void*, void*);
typedef GHR (*Gget)(void*, u32, u32*);
typedef GHR (*Gset)(void*, u32, u32);
typedef GHR (*Gobj)(void*, u32, void**);
typedef GHR (*GBConst)(void*, u32, const float*, u32);
typedef GHR (*Gshader)(void*, const u32*, void**);
typedef void* (*GBPointer)(void*);
typedef GHR (*GBCompile)(const void*, u32, const char*, const void*, void*, const char*, const char*, u32, u32, void**,
                         void**);
static unsigned pl_enabled = 1, pl_fault, g_recording, g_multithread, ms_active, missing, refs, read_calls, write_calls,
                fail_read, fail_write, fail_restore, fvf = 0x142;
static struct
{
    unsigned active;
} g_capture_modes;
static const char de_source[] = "mock", pl_ps_source[] = "material";
static int target, vs[3], ps[3], native_vs;
static void *bound_vs, *bound_ps;
static float constants[32], original[32], pc[12], original_pc[12];
static u32 fog, initial_fog;
static unsigned bad_fog;
static int mt_debug_active(void)
{
    return 0;
}
static GBCompile gb_get_compiler(void)
{
    return 0;
}
static void gp_compiler_diagnostic(void* p, const char* s)
{
    (void)p;
    (void)s;
}
static void g_msg(const char* s)
{
    (void)s;
}
static void ms_release(void** p)
{
    if (*p == &target || *p == &native_vs)
    {
        HOST_CHECK(refs);
        refs--;
    }
    *p = 0;
}
static int ms_slot(void* p)
{
    return p == &target ? 0 : -1;
}
static int ms_native_slot(void* p)
{
    return ms_slot(p);
}
static int de_fixed_diffuse_contract(void* d, u32 tex, u32 two)
{
    (void)d;
    (void)tex;
    (void)two;
    return !missing;
}
static int de_decl(void* d, u32 t)
{
    (void)d;
    (void)t;
    return 1;
}
static int de_two_decl(void* d)
{
    (void)d;
    return 1;
}
static int pl_state(void* d, u32 a, u32 b)
{
    (void)d;
    (void)a;
    (void)b;
    return 1;
}
static int pl_texture(void* d, u32 t)
{
    (void)d;
    (void)t;
    return 1;
}
static int de_projection(const float* p, float* out)
{
    out[0] = p[0];
    out[1] = p[5];
    out[2] = 1;
    out[3] = 0;
    return 1;
}
static void pl_mul(float* out, const float* a, const float* b)
{
    for (unsigned i = 0; i < 16; i++)
        out[i] = a[i] + b[i];
}
static void de_texture_rows(const float* m, float* out)
{
    for (unsigned i = 0; i < 8; i++)
        out[i] = m[i];
}
static int de_fog_read(void* d, float* out)
{
    (void)d;
    if (bad_fog)
        return 0;
    for (unsigned i = 0; i < 12; i++)
        out[i] = (float)(i + 1);
    out[3] = fog ? 3.f : 0.f;
    return 1;
}
#include "graphics_world_base.inc"
static int readfail(void)
{
    return ++read_calls == fail_read;
}
static int writefail(void)
{
    return ++write_calls == fail_write || fail_restore;
}
static GHR getfvf(void* d, void* out)
{
    (void)d;
    if (readfail())
        return -1;
    *(u32*)out = fvf;
    return 0;
}
static GHR getvs(void* d, void* out)
{
    (void)d;
    if (readfail())
        return -1;
    *(void**)out = bound_vs;
    if (bound_vs)
        refs++;
    return 0;
}
static GHR getps(void* d, void* out)
{
    (void)d;
    if (readfail())
        return -1;
    *(void**)out = bound_ps;
    if (bound_ps)
        refs++;
    return 0;
}
static GHR getrt(void* d, u32 i, void** out)
{
    (void)d;
    HOST_CHECK(!i);
    if (readfail())
        return -1;
    *out = &target;
    refs++;
    return 0;
}
static GHR getmat(void* d, u32 key, u32* out)
{
    (void)d;
    (void)key;
    if (readfail())
        return -1;
    float* p = (float*)out;
    for (unsigned i = 0; i < 16; i++)
        p[i] = (float)i;
    return 0;
}
static GHR getvc(void* d, u32 i, const float* out, u32 n)
{
    (void)d;
    HOST_CHECK(!i && n == 8);
    if (readfail())
        return -1;
    memcpy((void*)out, constants, sizeof constants);
    return 0;
}
static GHR setvc(void* d, u32 i, const float* in, u32 n)
{
    (void)d;
    HOST_CHECK(!i && n == 8);
    if (writefail())
        return -1;
    memcpy(constants, in, sizeof constants);
    return 0;
}
static GHR setvs(void* d, void* p)
{
    (void)d;
    if (writefail())
        return -1;
    bound_vs = p;
    return 0;
}
static GHR setps(void* d, void* p)
{
    (void)d;
    if (writefail())
        return -1;
    bound_ps = p;
    return 0;
}
static GHR getpc(void* d, u32 i, const float* out, u32 n)
{
    (void)d;
    HOST_CHECK(i == 75 && n == 3);
    if (readfail())
        return -1;
    memcpy((void*)out, pc, sizeof pc);
    return 0;
}
static GHR setpc(void* d, u32 i, const float* in, u32 n)
{
    (void)d;
    HOST_CHECK(i == 75 && n == 3);
    if (writefail())
        return -1;
    memcpy(pc, in, sizeof pc);
    return 0;
}
static GHR getrs(void* d, u32 i, u32* out)
{
    (void)d;
    HOST_CHECK(i == 28);
    if (readfail())
        return -1;
    *out = fog;
    return 0;
}
static GHR setrs(void* d, u32 i, u32 v)
{
    (void)d;
    HOST_CHECK(i == 28);
    if (writefail())
        return -1;
    fog = v;
    return 0;
}
static void reset(void)
{
    refs = read_calls = write_calls = fail_read = fail_write = fail_restore = missing = pl_fault = wb_faults = 0;
    pl_enabled = 1;
    g_capture_modes.active = 0;
    bad_fog = 0;
    fog = initial_fog;
    for (unsigned i = 0; i < 12; i++)
        original_pc[i] = pc[i] = 100 + i;
    bound_vs = bound_ps = 0;
    for (unsigned i = 0; i < 3; i++)
    {
        wb_vs[i] = &vs[i];
        wb_ps[i] = &ps[i];
    }
    for (unsigned i = 0; i < 32; i++)
        original[i] = constants[i] = i + .25f;
}
static void restored(void)
{
    HOST_CHECK(!refs && !bound_vs && !bound_ps && !memcmp(constants, original, sizeof constants) &&
           !memcmp(pc, original_pc, sizeof pc) && fog == initial_fog);
}
int main(void)
{
    void *vt[120] = {0}, **d = vt;
    WBChange c;
    vt[90] = getfvf;
    vt[93] = getvs;
    vt[108] = getps;
    vt[38] = getrt;
    vt[45] = getmat;
    vt[95] = getvc;
    vt[94] = setvc;
    vt[92] = setvs;
    vt[107] = setps;
    vt[110] = getpc;
    vt[109] = setpc;
    vt[58] = getrs;
    vt[57] = setrs;
    const unsigned fvfs[] = {0x42, 0x142, 0x1c2};
    unsigned readcases = 0, writecases = 0;
    for (initial_fog = 0; initial_fog < 2; initial_fog++)
        for (unsigned k = 0; k < 3; k++)
        {
            reset();
            fvf = fvfs[k];
            HOST_CHECK(wb_begin(&d, &c) && c.mode == k && bound_vs == &vs[k] && bound_ps == &ps[k] && !fog &&
                   pc[3] == (initial_fog ? 3.f : 0.f));
            unsigned n = read_calls, m = write_calls;
            HOST_CHECK(wb_end(&d, &c));
            restored();
            for (unsigned i = 1; i <= n; i++)
            {
                reset();
                fail_read = i;
                HOST_CHECK(!wb_begin(&d, &c) && !write_calls);
                restored();
                readcases++;
            }
            for (unsigned i = 1; i <= m; i++)
            {
                reset();
                fail_write = i;
                HOST_CHECK(!wb_begin(&d, &c) && wb_faults == (1u << k));
                restored();
                writecases++;
            }
        }
    initial_fog = 1;
    reset();
    bad_fog = 1;
    HOST_CHECK(!wb_begin(&d, &c) && !write_calls);
    restored();
    reset();
    missing = 1;
    HOST_CHECK(!wb_begin(&d, &c) && !write_calls);
    restored();
    reset();
    bound_vs = &native_vs;
    HOST_CHECK(!wb_begin(&d, &c) && !write_calls && bound_vs == &native_vs && !refs);
    reset();
    g_capture_modes.active = 1;
    HOST_CHECK(!wb_begin(&d, &c) && !read_calls);
    restored();
    reset();
    HOST_CHECK(wb_begin(&d, &c));
    fail_restore = 1;
    HOST_CHECK(!wb_end(&d, &c) && pl_fault && wb_faults && !refs);
    printf("world base: %u read and %u bind failures, native shader exclusion, restore and capture guards PASS\n",
           readcases, writecases);
    return 0;
}
