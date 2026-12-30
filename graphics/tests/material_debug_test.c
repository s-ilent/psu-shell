#include <assert.h>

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
#define WIN
#define COUNT(a) (sizeof(a) / sizeof((a)[0]))
#define GM(o, i, T) ((T)(*(void***)(o))[i])
typedef u32 (*GU0)(void*);
typedef GHR (*Gout)(void*, void*);
typedef GHR (*Gbind)(void*, u32, void*);
typedef GHR (*Gobj)(void*, u32, void**);
typedef GHR (*Gget2)(void*, u32, u32, u32*);
typedef GHR (*Gset2)(void*, u32, u32, u32);
typedef GHR (*GBConst)(void*, u32, const float*, u32);
typedef void* (*GBPointer)(void*);
typedef GHR (*Gshader)(void*, const u32*, void**);
typedef GHR (*GBCompile)(const void*, u32, const char*, const void*, void*, const char*, const char*, u32, u32, void**,
                         void**);
#include "skin_mask_core.inc"
#include "material_ranges.inc"
typedef struct
{
    MRLayout layout;
} MTMeta;
static u32 mt_debug_fault, pl_fault, pl_combiner, pl_third_op, g_recording, g_multithread, enabled = 1, missing,
                                                                                           lighting_enabled = 1;
static void* pl_shader[5];
static int base, mask, prior, shader, normal, refs, lit_shader, ao_shader;
static int mt_debug_active(void)
{
    return enabled && !mt_debug_fault;
}
static int mt_lighting_active(void)
{
    return lighting_enabled;
}
static const char pl_ps_source[] = "mock";
static int mt_mask_get(void* t, void** m, MTMeta* meta)
{
    HOST_CHECK(t == &base);
    if (missing)
        return 0;
    *m = &mask;
    refs++;
    meta->layout = (MRLayout){{3, 2, 1, 3}, {{1, 2, 3}, {4, 5, 0}, {6, 0, 0}, {7, 8, 9}}};
    return 1;
}
static void ms_release(void** p);
static unsigned log_count, compiler_calls, create_calls, blob_refs, compile_failure, create_failure, last_variant;
static char last_log[256];
static void g_msg(const char* s)
{
    log_count++;
    HOST_CHECK(strlen(s) < sizeof last_log);
    strcpy(last_log, s);
}
static const char err_message[] = "mock compiler diagnostic";
static u32 blob_size(void* p)
{
    (void)p;
    return sizeof err_message;
}
static void* blob_ptr(void* p)
{
    (void)p;
    return (void*)err_message;
}
static void *blobvt[5] = {0, 0, 0, blob_ptr, blob_size}, **blobobj = blobvt;
static GHR compile_mock(const void* s, u32 n, const char* name, const void* m, void* i, const char* entry,
                        const char* profile, u32 f, u32 e, void** out, void** err)
{
    (void)m;
    (void)i;
    (void)f;
    (void)e;
    HOST_CHECK(s && n && name && !strcmp(profile, "ps_3_0"));
    compiler_calls++;
    last_variant = !strcmp(entry, "MaterialID") ? 0 : !strcmp(entry, "LitMaterialPS") ? 1 : 2;
    if (compile_failure == last_variant + 1)
    {
        *err = &blobobj;
        blob_refs++;
        return -1;
    }
    *out = &blobobj;
    blob_refs++;
    return 0;
}
static GBCompile gb_get_compiler(void)
{
    return compile_mock;
}
static void ms_release(void** p)
{
    if (*p == &base || *p == &mask || *p == &prior)
        refs--;
    if (*p == &blobobj)
    {
        HOST_CHECK(blob_refs);
        blob_refs--;
    }
    *p = 0;
}
#include "material_debug.inc"
static GHR create_mock(void* d, const u32* code, void** out)
{
    (void)d;
    HOST_CHECK(code);
    create_calls++;
    if (create_failure == last_variant + 1)
        return -1;
    *out = last_variant == 0 ? &shader : last_variant == 1 ? &lit_shader : &ao_shader;
    return 0;
}

static u32 ss[4][12], orig[4][12];
static float pc[52], oldpc[52];
static void *tex3, *ps;
static unsigned reads, writes, fail_at, fail_read, fail_restore;
static int writefail(void)
{
    writes++;
    return writes == fail_at || fail_restore;
}
static int readfail(void)
{
    return ++reads == fail_read;
}
static GHR gettex(void* d, u32 s, void** out)
{
    (void)d;
    if (readfail())
        return -1;
    *out = s == 0 ? &base : tex3;
    if (*out)
        refs++;
    return 0;
}
static GHR settex(void* d, u32 s, void* t)
{
    (void)d;
    HOST_CHECK(s == 3);
    if (writefail())
        return -1;
    tex3 = t;
    return 0;
}
static GHR getss(void* d, u32 s, u32 k, u32* out)
{
    (void)d;
    if (readfail())
        return -1;
    *out = ss[s][k];
    return 0;
}
static GHR setss(void* d, u32 s, u32 k, u32 v)
{
    (void)d;
    HOST_CHECK(s == 3);
    if (writefail())
        return -1;
    ss[s][k] = v;
    return 0;
}
static GHR getpc(void* d, u32 s, const float* p, u32 n)
{
    (void)d;
    HOST_CHECK(s == 62 && n == 13);
    if (readfail())
        return -1;
    memcpy((void*)p, pc, sizeof pc);
    return 0;
}
static GHR setpc(void* d, u32 s, const float* p, u32 n)
{
    (void)d;
    HOST_CHECK(s == 62 && n == 13);
    if (writefail())
        return -1;
    memcpy(pc, p, sizeof pc);
    return 0;
}
static GHR setps(void* d, void* p)
{
    (void)d;
    if (writefail())
        return -1;
    ps = p;
    return 0;
}
static void reset(void)
{
    unsigned i, j;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 12; j++)
            orig[i][j] = ss[i][j] = i * 32 + j;
    ss[0][1] = orig[0][1] = 1;
    ss[0][2] = orig[0][2] = 2;
    for (i = 0; i < 52; i++)
        oldpc[i] = pc[i] = (float)i + .5f;
    tex3 = &prior;
    ps = &normal;
    pl_shader[4] = &normal;
    md_shader = &shader;
    md_lit_shader = &lit_shader;
    md_lit_ao_shader = &ao_shader;
    lighting_enabled = 1;
    md_lit_fault = md_ao_fault = 0;
    reads = writes = fail_at = fail_read = fail_restore = refs = mt_debug_fault = pl_fault = 0;
    enabled = 1;
    missing = pl_combiner = pl_third_op = 0;
}
static void restored(void)
{
    HOST_CHECK(!refs && tex3 == &prior && ps == &normal && !memcmp(pc, oldpc, sizeof pc) && !memcmp(ss, orig, sizeof ss));
}
int main(void)
{
    void *vt[120] = {0}, **d = vt;
    MDChange c;
    unsigned i, reads_ok, writes_ok;
    vt[64] = gettex;
    vt[65] = settex;
    vt[68] = getss;
    vt[69] = setss;
    vt[109] = setpc;
    vt[110] = getpc;
    vt[107] = setps;
    vt[106] = create_mock;
    reset();
    HOST_CHECK(md_begin(&d, &c) && ps == &shader && tex3 == &mask && refs == 1);
    HOST_CHECK(pc[0] == 3 && pc[1] == 2 && pc[2] == 1 && pc[3] == 3);
    HOST_CHECK(pc[4] == 1 && pc[8] == 64 / 255.f && pc[4 + 4 * 11] == 1);
    HOST_CHECK(ss[3][1] == 1 && ss[3][2] == 2 && ss[3][5] == 1 && ss[3][6] == 1 && !ss[3][7] && !ss[3][11]);
    reads_ok = reads;
    writes_ok = writes;
    HOST_CHECK(md_end(&d, &c));
    restored();
    for (i = 1; i <= reads_ok; i++)
    {
        reset();
        fail_read = i;
        HOST_CHECK(!md_begin(&d, &c) && !writes);
        restored();
    }
    for (i = 1; i <= writes_ok; i++)
    {
        reset();
        fail_at = i;
        HOST_CHECK(!md_begin(&d, &c) && mt_debug_fault && !pl_fault);
        restored();
    }
    reset();
    enabled = 0;
    HOST_CHECK(!md_begin(&d, &c) && !reads && !writes);
    restored();
    reset();
    missing = 1;
    HOST_CHECK(!md_begin(&d, &c) && !writes);
    restored();
    reset();
    pl_third_op = 4;
    HOST_CHECK(!md_begin(&d, &c) && !reads && !writes);
    restored();
    reset();
    HOST_CHECK(md_begin(&d, &c));
    fail_restore = 1;
    HOST_CHECK(!md_end(&d, &c) && mt_debug_fault && pl_fault && !refs);
    reset();
    HOST_CHECK(md_begin_lit(&d, &c) && ps == &lit_shader && tex3 == &mask && refs == 1);
    HOST_CHECK(pc[4] == 1 && pc[9] == 1 && pc[14] == 1 && pc[19] == 1 && pc[20] == 0 && ss[3][5] == 2 && ss[3][6] == 2);
    HOST_CHECK(md_replay_current(&d));
    missing = 1;
    HOST_CHECK(!md_replay_current(&d));
    missing = 0;
    HOST_CHECK(md_end(&d, &c));
    restored();
    for (i = 1; i <= reads_ok; i++)
    {
        reset();
        fail_read = i;
        HOST_CHECK(!md_begin_lit(&d, &c) && !writes);
        restored();
    }
    for (i = 1; i <= writes_ok; i++)
    {
        reset();
        fail_at = i;
        HOST_CHECK(!md_begin_lit(&d, &c) && md_lit_fault && !pl_fault);
        restored();
    }
    reset();
    lighting_enabled = 0;
    HOST_CHECK(!md_begin_lit(&d, &c) && !reads && !writes);
    restored();
    reset();
    pl_combiner = 1;
    HOST_CHECK(!md_begin_lit(&d, &c) && !reads && !writes);
    restored();
    /* Exercise real compile dispatch with a failing AO variant and vice versa. */
    reset();
    md_free();
    compile_failure = 3;
    compiler_calls = create_calls = log_count = 0;
    HOST_CHECK(md_lit_compile(&d) && md_lit_shader == &lit_shader && !md_lit_ao_shader && compiler_calls == 1 &&
           create_calls == 1);
    HOST_CHECK(!md_lit_ao_compile(&d) && md_ao_fault && !md_lit_fault && md_lit_shader == &lit_shader &&
           compiler_calls == 2 && log_count == 3 && !blob_refs);
    HOST_CHECK(!md_lit_ao_compile(&d) && md_lit_compile(&d) && compiler_calls == 2);
    HOST_CHECK(md_begin_lit(&d, &c) && md_end(&d, &c));
    restored();
    md_free();
    compile_failure = 2;
    HOST_CHECK(!md_lit_compile(&d) && md_lit_fault && !md_ao_fault);
    HOST_CHECK(md_lit_ao_compile(&d) && md_compile(&d) && !blob_refs);
    md_free();
    compile_failure = 0;
    create_failure = 3;
    HOST_CHECK(md_lit_compile(&d) && !md_lit_ao_compile(&d) && md_ao_fault && !md_lit_fault && !blob_refs);
    md_free();
    create_failure = 0;
    HOST_CHECK(md_lit_compile(&d) && md_lit_ao_compile(&d) && md_compile(&d) && !blob_refs);
    md_free();
    printf("independent shader compilation, failure isolation and reset retry PASS\n");
    printf("material ID and lighting state transactions: %u read failures, %u write failures, normal restore, "
           "no-mask/off/unsupported and restore fault PASS\n",
           reads_ok, writes_ok);
    return 0;
}
