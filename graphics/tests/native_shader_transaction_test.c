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
#include <stdlib.h>
#include <string.h>
typedef uint32_t u32;
typedef uint8_t u8;
typedef int32_t GHR;
#define WIN
#define COUNT(a) (sizeof(a) / sizeof((a)[0]))
#define GM(o, i, T) ((T)(*(void***)(o))[i])
typedef u32 (*GU0)(void*);
typedef GHR (*Gout)(void*, void*);
typedef GHR (*Gget)(void*, u32, u32*);
typedef GHR (*Gset)(void*, u32, u32);
typedef GHR (*GBConst)(void*, u32, const float*, u32);
typedef GHR (*Gcode)(void*, void*, u32*);
typedef GHR (*Gshader)(void*, const u32*, void**);
typedef void* (*GBPointer)(void*);
typedef GHR (*GBCompile)(const void*, u32, const char*, const void*, void*, const char*, const char*, u32, u32, void**,
                         void**);
static u32 pl_fault, pl_enabled = 1, g_recording, g_multithread, gd_name_owner = 1, mock_owner = 1;
static struct
{
    u32 active;
} g_capture_modes;
static int mt_debug_active(void)
{
    return 0;
}
static const char* gd_names[] = {"ShadowPlayerRigid",
                                 "ShadowPlayerBone",
                                 "SceneC1T0",
                                 "SceneC2T0",
                                 "SceneC1T1",
                                 "SceneC2T1",
                                 "SceneC1T2",
                                 "SceneC1T2_Desert",
                                 "SceneC2T2",
                                 "SceneN",
                                 "SceneT1N",
                                 "SceneT1",
                                 "SceneUserMatCallback",
                                 "SceneC2T1Add",
                                 "VelocityPlayerRigid",
                                 "VelocityPlayerBone",
                                 "VelocityMap",
                                 "GlareFirstStage",
                                 "GlareSecondStage"};
static void *gd_name_objects[2][19], *live_objects[2][19];
#define NS_OWNER mock_owner
#define NS_LIVE_SLOT(o, s, p) ((void)(o), live_objects[p][s])
static void* GetProcessHeap(void)
{
    return 0;
}
static unsigned allocs;
static void* HeapAlloc(void* h, u32 f, u32 n)
{
    (void)h;
    (void)f;
    void* p = malloc(n);
    if (p)
        allocs++;
    return p;
}
static int HeapFree(void* h, u32 f, void* p)
{
    (void)h;
    (void)f;
    HOST_CHECK(allocs && p);
    allocs--;
    free(p);
    return 1;
}
static void g_msg(const char* s)
{
    HOST_CHECK(s && *s);
}
static void gp_compiler_diagnostic(void* e, const char* s)
{
    (void)e;
    (void)s;
}
typedef struct
{
    void** vt;
    const u32* words;
    u32 count, refs;
} Obj;
static Obj original[2], alternate[2], replacement[2], blob, dev;
static void *vt[5], *dv[120];
static void* bound[2];
static unsigned reads, writes, fail_read, fail_write, fail_all, compile_calls, compile_fail, create_fail, stage, fog,
    code_reads, fail_code;
static u32 add(void* p)
{
    return ++((Obj*)p)->refs;
}
static void ms_release(void** p)
{
    if (*p)
    {
        Obj* o = *p;
        HOST_CHECK(o->refs);
        o->refs--;
        *p = 0;
    }
}
static void* blob_ptr(void* p)
{
    return p;
}
static GHR getcode(void* p, void* out, u32* n)
{
    Obj* o = p;
    if (++code_reads == fail_code)
        return -1;
    if (!out)
    {
        *n = o->count * 4;
        return 0;
    }
    HOST_CHECK(*n == o->count * 4);
    memcpy(out, o->words, *n);
    return 0;
}
static GHR compile(const void* s, u32 n, const char* name, const void* m, void* i, const char* entry,
                   const char* profile, u32 f, u32 e, void** out, void** err)
{
    (void)m;
    (void)i;
    (void)f;
    (void)e;
    (void)err;
    HOST_CHECK(s && n && name && entry && *entry);
#if !defined(PSU_NATIVE_SHARED_CANDIDATE) || !PSU_NATIVE_SHARED_CANDIDATE
    HOST_CHECK(!strcmp(entry, "main"));
#endif
    stage = !strcmp(profile, "ps_3_0");
    compile_calls++;
    if (compile_fail == stage + 1)
        return -1;
    *out = &blob;
    blob.refs++;
    return 0;
}
static GBCompile gb_get_compiler(void)
{
    return compile;
}
static GHR create(void* d, const u32* c, void** out)
{
    HOST_CHECK(d == &dev && c);
    if (create_fail == stage + 1)
        return -1;
    *out = &replacement[stage];
    replacement[stage].refs++;
    return 0;
}
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
static unsigned mock_fog_ok, mock_pixel_ok;
static float mock_vertex_light[48], mock_pixel_light[24];
static float mock_fog_values[12], mock_pixel_constants[12];
static int de_native_fog_read(void* d, float* out)
{
    HOST_CHECK(d == &dev);
    if (!mock_fog_ok)
        return 0;
    memcpy(out, mock_fog_values, sizeof mock_fog_values);
    return 1;
}
#endif
#include "graphics_native_shader.inc"
static int rf(void)
{
    return ++reads == fail_read;
}
static int wf(void)
{
    return ++writes == fail_write || fail_all;
}
static GHR getvs(void* d, void* out)
{
    HOST_CHECK(d == &dev);
    if (rf())
        return -1;
    *(void**)out = bound[0];
    if (bound[0])
        ((Obj*)bound[0])->refs++;
    return 0;
}
static GHR getps(void* d, void* out)
{
    HOST_CHECK(d == &dev);
    if (rf())
        return -1;
    *(void**)out = bound[1];
    if (bound[1])
        ((Obj*)bound[1])->refs++;
    return 0;
}
static GHR getstate(void* d, u32 s, u32* out)
{
    HOST_CHECK(d == &dev && s == 28);
    if (rf())
        return -1;
    *out = fog;
    return 0;
}
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
static GHR getlight(void* d, u32 start, const float* out, u32 n)
{
    HOST_CHECK(d == &dev && start == 39 && n == 12);
    if (!mock_pixel_ok || rf())
        return -1;
    memcpy((void*)out, mock_vertex_light, sizeof mock_vertex_light);
    return 0;
}
static GHR setstate(void* d, u32 state, u32 value)
{
    HOST_CHECK(d == &dev && state == 28);
    if (wf())
        return -1;
    fog = value;
    return 0;
}
static GHR getconst(void* d, u32 start, const float* out, u32 n)
{
    HOST_CHECK(d == &dev && ((start == 75 && n == 3) || (start == 80 && n == 6)));
    if (rf())
        return -1;
    memcpy((void*)out, start == 75 ? mock_pixel_constants : mock_pixel_light, n * 4 * sizeof(float));
    return 0;
}
static GHR setconst(void* d, u32 start, const float* in, u32 n)
{
    HOST_CHECK(d == &dev && ((start == 75 && n == 3) || (start == 80 && n == 6)));
    if (wf())
        return -1;
    memcpy(start == 75 ? mock_pixel_constants : mock_pixel_light, in, n * 4 * sizeof(float));
    return 0;
}
#endif
static GHR setvs(void* d, void* p)
{
    HOST_CHECK(d == &dev);
    if (wf())
        return -1;
    bound[0] = p;
    return 0;
}
static GHR setps(void* d, void* p)
{
    HOST_CHECK(d == &dev);
    if (wf())
        return -1;
    bound[1] = p;
    return 0;
}
static void setup(unsigned slot, const char* name)
{
    ns_free();
    memset(gd_name_objects, 0, sizeof gd_name_objects);
    memset(live_objects, 0, sizeof live_objects);
    pl_fault = 0;
    pl_enabled = 1;
    mock_owner = gd_name_owner = 1;
    reads = writes = fail_read = fail_write = fail_all = compile_calls = compile_fail = create_fail = fog = code_reads =
        fail_code = 0;
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    mock_fog_ok = mock_pixel_ok = 0;
    for (unsigned i = 0; i < 48; i++) mock_vertex_light[i] = i * .125f;
    for (unsigned i = 0; i < 24; i++) mock_pixel_light[i] = -(float)i * .25f;
    memset(mock_fog_values, 0, sizeof mock_fog_values);
    for (unsigned i = 0; i < 12; i++)
        mock_pixel_constants[i] = (float)i + 0.25f;
#endif
    for (unsigned i = 0; i < COUNT(ns_programs); i++)
    {
        const NSProgram* p = &ns_programs[i];
        if (!strcmp(p->name, name))
        {
            unsigned j = p->pixel;
            original[j] = (Obj){vt, p->words, p->count, 1};
            gd_name_objects[j][slot] = live_objects[j][slot] = bound[j] = &original[j];
        }
    }
    HOST_CHECK(bound[0] == &original[0] && bound[1] == &original[1]);
}
static unsigned cached(void* p)
{
    unsigned n = 0;
    for (unsigned i = 0; i < NS_IDENTITY_COUNT; i++)
        for (unsigned j = 0; j < 2; j++)
            n += ns_identity[i][j] == p;
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    for (unsigned i = 0; i < COUNT(ns_archive_misses); i++)
        for (unsigned j = 0; j < 2; j++)
            n += ns_archive_misses[i][j] == p;
#endif
    return n;
}
static void restored(void)
{
    HOST_CHECK(bound[0] == &original[0] && bound[1] == &original[1] && original[0].refs == 1 + cached(&original[0]) &&
           original[1].refs == 1 + cached(&original[1]) && !allocs && !blob.refs);
}
int main(void)
{
    NSChange c;
    unsigned n = 0;
    vt[1] = add;
    vt[3] = blob_ptr;
    vt[4] = getcode;
    blob.vt = vt;
    dev.vt = dv;
    dv[58] = getstate;
    dv[93] = getvs;
    dv[108] = getps;
    dv[91] = dv[106] = create;
    dv[92] = setvs;
    dv[107] = setps;
    for (unsigned i = 0; i < 19; i++)
    {
        setup(i, gd_names[i]);
        HOST_CHECK(ns_begin(&dev, &c) && c.slot == i && bound[0] == &replacement[0] && bound[1] == &replacement[1]);
        HOST_CHECK(!ns_finish(&dev, &c, 0));
        restored();
        HOST_CHECK(code_reads == 4 && compile_calls == 2);
        HOST_CHECK(ns_begin(&dev, &c) && !ns_finish(&dev, &c, 0));
        HOST_CHECK(code_reads == 4 && compile_calls == 2);
        restored();
        n++;
    }
    setup(12, "SceneUserMatCallback_Desert");
    HOST_CHECK(ns_begin(&dev, &c) && !ns_finish(&dev, &c, 0));
    restored();
    n++;
    for (unsigned i = 1; i <= 3; i++)
    {
        setup(2, gd_names[2]);
        fail_read = i;
        HOST_CHECK(!ns_begin(&dev, &c) && !writes);
        restored();
    }
    for (unsigned i = 1; i <= 2; i++)
    {
        setup(2, gd_names[2]);
        fail_write = i;
        HOST_CHECK(!ns_begin(&dev, &c) && !ns_fault && ns_slot_faults == (1u << 2));
        restored();
    }
    for (unsigned i = 1; i <= 2; i++)
    {
        setup(2, gd_names[2]);
        compile_fail = i;
        HOST_CHECK(!ns_begin(&dev, &c) && !writes && c.slot == 2 && ns_live_pair(c.slot, bound[0], bound[1]));
        restored();
        unsigned tries = compile_calls;
        HOST_CHECK(!ns_begin(&dev, &c) && compile_calls == tries);
        setup(2, gd_names[2]);
        create_fail = i;
        HOST_CHECK(!ns_begin(&dev, &c) && !writes);
        restored();
    }
    setup(2, gd_names[2]);
    fog = 1;
    HOST_CHECK(!ns_begin(&dev, &c) && !code_reads && !writes);
    restored();
    setup(2, gd_names[2]);
    live_objects[0][2] = 0;
    HOST_CHECK(!ns_begin(&dev, &c) && !code_reads && !writes);
    restored();
    setup(2, gd_names[2]);
    original[0].count--;
    HOST_CHECK(!ns_begin(&dev, &c) && !writes && ns_unmatched);
    restored();
    setup(2, gd_names[2]);
    HOST_CHECK(ns_begin(&dev, &c) && ns_finish(&dev, &c, -1) && !ns_fault && ns_slot_faults == (1u << 2));
    restored();
    setup(2, gd_names[2]);
    HOST_CHECK(ns_begin(&dev, &c));
    fail_all = 1;
    HOST_CHECK(ns_finish(&dev, &c, -1) == -1 && ns_fault && pl_fault && original[0].refs == 2 && original[1].refs == 2);
    /* Valid shaders may have been created before any observer was installed. */
    setup(4, gd_names[4]);
    gd_name_owner = 0;
    memset(gd_name_objects, 0, sizeof gd_name_objects);
    HOST_CHECK(ns_begin(&dev, &c) && c.slot == 4);
    HOST_CHECK(!ns_finish(&dev, &c, 0));
    restored();
    HOST_CHECK(ns_live_pair(4, bound[0], bound[1]));
    HOST_CHECK(ns_begin(&dev, &c) && !ns_finish(&dev, &c, 0) && code_reads == 4);
    restored();
    /* The cache owns the originals until the live pair changes. A different
  * object in the same manager slot is independently verified. */
    for (unsigned j = 0; j < 2; j++)
    {
        alternate[j] = original[j];
        alternate[j].refs = 1;
        live_objects[j][4] = bound[j] = &alternate[j];
        HOST_CHECK(original[j].refs == 2);
        original[j].refs--;
    }
    HOST_CHECK(ns_begin(&dev, &c) && c.slot == 4 && code_reads == 8);
    HOST_CHECK(!ns_finish(&dev, &c, 0));
    HOST_CHECK(!original[0].refs && !original[1].refs && alternate[0].refs == 2 && alternate[1].refs == 2);
    HOST_CHECK(ns_live_pair(4, bound[0], bound[1]));
    mock_owner = 0;
    HOST_CHECK(!ns_begin(&dev, &c) && alternate[0].refs == 1 && alternate[1].refs == 1 &&
           !ns_live_pair(4, bound[0], bound[1]));
    setup(4, gd_names[4]);
    fail_code = 2;
    HOST_CHECK(!ns_begin(&dev, &c) && !ns_checked[4] && !writes && !allocs);
    restored();
    HOST_CHECK(ns_begin(&dev, &c) && !ns_finish(&dev, &c, 0));
    restored();
    /* A driver rejecting one material cannot disable an unrelated pair. */
    setup(2, gd_names[2]);
    HOST_CHECK(ns_begin(&dev, &c) && ns_finish(&dev, &c, -1));
    restored();
    HOST_CHECK(ns_slot_faults == (1u << 2) && !ns_fault);
    HOST_CHECK(ns_live_pair(2, bound[0], bound[1]));
    HOST_CHECK(!ns_begin(&dev, &c) && c.slot == 2);
    HOST_CHECK(ns_live_pair(c.slot, bound[0], bound[1]));
    restored();
    for (unsigned i = 0; i < COUNT(ns_programs); i++)
    {
        const NSProgram* p = &ns_programs[i];
        if (!strcmp(p->name, gd_names[4]))
        {
            unsigned j = p->pixel;
            alternate[j] = (Obj){vt, p->words, p->count, 1};
            live_objects[j][4] = bound[j] = &alternate[j];
        }
    }
    HOST_CHECK(ns_begin(&dev, &c) && c.slot == 4 && !ns_finish(&dev, &c, 0) && !ns_fault && ns_slot_faults == (1u << 2));
    HOST_CHECK(alternate[0].refs == 2 && alternate[1].refs == 2);
    ns_free();
    HOST_CHECK(alternate[0].refs == 1 && alternate[1].refs == 1 && !ns_slot_faults);
    /* A pair may appear in a nonmatching alias slot. Continue to the exact
  * named pair rather than caching a global negative result. */
    setup(4, gd_names[4]);
    live_objects[0][2] = bound[0];
    live_objects[1][2] = bound[1];
    HOST_CHECK(ns_begin(&dev, &c) && c.slot == 4 && ns_checked[2] && !ns_vs[2]);
    HOST_CHECK(!ns_finish(&dev, &c, 0));
    restored();
    HOST_CHECK(code_reads == 8);
    ns_forget_slot(2);
    restored();
    ns_free();
    HOST_CHECK(original[0].refs == 1 && original[1].refs == 1);
    HOST_CHECK(!replacement[0].refs && !replacement[1].refs && !allocs);
    printf("%u manager/alias shader pair transactions; compiler, bind, identity, discovery, pair fault isolation, "
           "pointer lifetime, fog and restoration failure PASS\n",
           n);
    return 0;
}
