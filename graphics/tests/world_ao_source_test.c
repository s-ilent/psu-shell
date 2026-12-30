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
typedef void* HANDLE;
#define WIN
#define GM(o, i, T) ((T)(*(void***)(o))[i])
typedef GHR (*G0)(void*);
typedef u32 (*GU0)(void*);
typedef GHR (*Gobj)(void*, u32, void**);
typedef GHR (*Gtex_create)(void*, u32, u32, u32, u32, u32, u32, void**, HANDLE*);
typedef GHR (*Gstretch)(void*, void*, const void*, void*, const void*, u32);
typedef GHR (*Gshader)(void*, const u32*, void**);
typedef void* (*GBPointer)(void*);
typedef GHR (*GBCompile)(const void*, u32, const char*, const void*, void*, const char*, const char*, u32, u32, void**,
                         void**);
typedef struct
{
    u32 format, type, usage, pool, ms, quality, w, h;
} GDesc;
typedef struct Obj
{
    void** vt;
    GDesc desc;
    unsigned refs, content;
    struct Obj* surface;
} Obj;
static void *vt[20], *dv[120];
static Obj pool[64], native, ms, logical_tex, device;
static unsigned used, allocs, copies, resolves, inside = 1, fail_alloc, fail_copy, fail_begin, fail_end, fail_resolve,
                                                fail_compile, compile_calls, variant;
static void *ms_color[1], *ms_logical[1];
static int ms_active;
#define MS_NATIVE_SURFACE(i) (&native)
#define MS_NATIVE_TEXTURE(i) (&logical_tex)
static const char pl_ps_source[] = "mock";
static u32 add(void* p)
{
    return ++((Obj*)p)->refs;
}
static u32 rel(void* p)
{
    Obj* o = p;
    HOST_CHECK(o->refs);
    if (!--o->refs && o->surface)
        rel(o->surface);
    return o->refs;
}
static void ms_release(void** p)
{
    if (*p)
    {
        rel(*p);
        *p = 0;
    }
}
static Obj* make(unsigned fmt, unsigned w, unsigned h)
{
    HOST_CHECK(used < 64);
    Obj* o = &pool[used++];
    *o = (Obj){.vt = vt, .desc = {fmt, 1, 0, 0, 0, 0, w, h}, .refs = 1};
    return o;
}
static int ms_desc(void* p, GDesc* x)
{
    if (!p)
        return 0;
    *x = ((Obj*)p)->desc;
    return 1;
}
static int ms_native_slot(void* p)
{
    return p == &native ? 0 : -1;
}
static int ms_resolve(void* d, int i, int scene)
{
    HOST_CHECK(d == &device && !i && scene && inside);
    resolves++;
    if (fail_resolve)
        return 0;
    native.content = ms.content;
    return 1;
}
static GHR surface(void* p, u32 i, void** out)
{
    Obj* o = p;
    HOST_CHECK(!i && o->surface);
    *out = o->surface;
    add(*out);
    return 0;
}
static GHR create(void* d, u32 w, u32 h, u32 levels, u32 usage, u32 fmt, u32 poolid, void** out, HANDLE* shared)
{
    HOST_CHECK(d == &device && levels == 1 && usage == 1 && !poolid && !shared);
    allocs++;
    if (fail_alloc)
        return -1;
    Obj* o = make(fmt, w, h);
    o->surface = make(fmt, w, h);
    *out = o;
    return 0;
}
static GHR end(void* d)
{
    HOST_CHECK(d == &device && inside);
    if (fail_end)
        return -1;
    inside = 0;
    return 0;
}
static GHR begin(void* d)
{
    HOST_CHECK(d == &device && !inside);
    if (fail_begin)
        return -1;
    inside = 1;
    return 0;
}
static GHR stretch(void* d, void* s, const void* r, void* t, const void* q, u32 f)
{
    HOST_CHECK(d == &device && !inside && s != t && !r && !q && !f);
    copies++;
    if (fail_copy)
        return -1;
    ((Obj*)t)->content = ((Obj*)s)->content;
    return 0;
}
static void* blob_ptr(void* p)
{
    return p;
}
static GHR compile(const void* s, u32 n, const char* name, const void* m, void* i, const char* entry,
                   const char* profile, u32 f, u32 e, void** out, void** err)
{
    (void)m;
    (void)i;
    (void)f;
    (void)e;
    (void)err;
    HOST_CHECK(s && n && name && !strcmp(profile, "ps_3_0"));
    variant = !strcmp(entry, "WorldColourAO")         ? 1
              : !strcmp(entry, "WorldTextureAO")      ? 2
              : !strcmp(entry, "WorldTwoStageAO")     ? 3
              : !strcmp(entry, "WorldFixedColourAO")  ? 4
              : !strcmp(entry, "WorldFixedTextureAO") ? 5
                                                      : 6;
    compile_calls++;
    if (fail_compile == variant)
        return -1;
    *out = make(0, 0, 0);
    return 0;
}
static GBCompile gb_get_compiler(void)
{
    return compile;
}
static GHR shader(void* d, const u32* c, void** out)
{
    HOST_CHECK(d == &device && c);
    *out = make(0, 0, 0);
    return 0;
}
static void gp_compiler_diagnostic(void* e, const char* p)
{
    (void)e;
    (void)p;
}
static void g_msg(const char* s)
{
    HOST_CHECK(s && *s);
}
#include "world_ao_policy.inc"
#include "graphics_world_ao.inc"
int main(void)
{
    void *p, *q;
    int scene;
    u32 multi;
    vt[1] = add;
    vt[2] = rel;
    vt[3] = blob_ptr;
    vt[18] = surface;
    dv[23] = create;
    dv[34] = stretch;
    dv[41] = begin;
    dv[42] = end;
    dv[106] = shader;
    device.vt = dv;
    native = (Obj){.vt = vt, .desc = {36, 1, 0, 0, 0, 0, 3840, 2160}, .refs = 2, .content = 17};
    ms = native;
    ms.refs = 1;
    ms.desc.ms = 8;
    logical_tex = (Obj){.vt = vt, .refs = 1, .surface = &native};
    ms_color[0] = &ms;
    ms_logical[0] = &native;
    HOST_CHECK((p = wa_scene(&device, &native, &scene, &multi)) && scene && !multi && inside && allocs == 1 &&
           copies == 1 && ((Obj*)p)->surface->content == 17);
    ms_release(&p);
    native.content = 42;
    HOST_CHECK((p = wa_scene(&device, &native, &scene, &multi)) && allocs == 1 && copies == 2 &&
           ((Obj*)p)->surface->content == 42);
    ms_release(&p);
    ms_active = 1;
    ms.content = 99;
    HOST_CHECK((p = wa_scene(&device, &ms, &scene, &multi)) == &logical_tex && scene && multi && resolves == 1 &&
           native.content == 99 && copies == 2);
    ms_release(&p);
    fail_resolve = 1;
    HOST_CHECK(!wa_scene(&device, &ms, &scene, &multi) && !scene && wa_copy_fault);
    wa_free();
    fail_resolve = ms_active = 0;
    fail_copy = 1;
    HOST_CHECK(!wa_scene(&device, &native, &scene, &multi) && scene && inside && wa_copy_fault);
    unsigned old = copies;
    HOST_CHECK(!wa_scene(&device, &native, &scene, &multi) && copies == old);
    wa_free();
    fail_copy = 0;
    fail_begin = 1;
    HOST_CHECK(!wa_scene(&device, &native, &scene, &multi) && !scene && !inside);
    wa_free();
    fail_begin = 0;
    inside = 1;
    fail_end = 1;
    HOST_CHECK(!wa_scene(&device, &native, &scene, &multi) && !scene && inside);
    wa_free();
    fail_end = 0;
    fail_alloc = 1;
    HOST_CHECK(!wa_scene(&device, &native, &scene, &multi) && scene && inside);
    wa_free();
    fail_alloc = 0;
    HOST_CHECK(!wa_shader(&device, RP_NATIVE_N) && !wa_shader(&device, RP_NATIVE_T1N));
    fail_compile = 2;
    HOST_CHECK(!wa_shader(&device, RP_WORLD_TEXTURE) && wa_shader_faults == 2);
    HOST_CHECK(!wa_shader(&device, RP_WORLD_TEXTURE) && compile_calls == 1);
    HOST_CHECK((p = wa_shader(&device, RP_WORLD_COLOUR)) && (q = wa_shader(&device, RP_WORLD_TWO_STAGE)) && p != q &&
           compile_calls == 3);
    HOST_CHECK(wa_shader(&device, RP_WORLD_COLOUR) == p && compile_calls == 3);
    wa_free();
    fail_compile = 0;
    HOST_CHECK(wa_shader(&device, RP_WORLD_TEXTURE) && compile_calls == 4);
    HOST_CHECK(wa_shader(&device, RP_WORLD_FIXED_COLOUR) && wa_shader(&device, RP_WORLD_FIXED_TEXTURE) &&
           wa_shader(&device, RP_WORLD_FIXED_TWO_STAGE) && compile_calls == 7);
    wa_free();
    HOST_CHECK(native.refs == 2 && logical_tex.refs == 1);
    for (unsigned i = 0; i < used; i++)
        HOST_CHECK(!pool[i].refs);
    puts("world AO source: cached native-format copy, MSAA resolve, no feedback, copy/scene/compile failure isolation "
         "and reference cleanup PASS");
    return 0;
}
