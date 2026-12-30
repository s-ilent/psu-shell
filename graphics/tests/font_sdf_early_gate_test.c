/* Test the actual fs_begin body with mocked D3D9 and font ownership. */
#include <stdint.h>
#include <stdio.h>
#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <string.h>
typedef uint32_t u32;
typedef uint8_t u8;
#define COUNT(a) (sizeof(a) / sizeof((a)[0]))
#define FS_TILE 80
#define FS_ATLAS 1024
#define FS_OUTLINE_TILE 112
#define FS_OUTLINE_ATLAS 2048
#define GM(o, n, T) ((T)methods[n])
typedef int (*Gout)(void*, void*);
typedef int (*Gobj)(void*, u32, void**);
typedef int (*Gget)(void*, u32, u32*);
typedef int (*Gget2)(void*, u32, u32, u32*);
typedef int (*Gbind)(void*, u32, void*);
typedef int (*Gset2)(void*, u32, u32, u32);
typedef int (*FSGetConst)(void*, u32, float*, u32);
typedef FSGetConst GBConst;
typedef struct
{
    float x, y, z, rhw;
    u32 colour;
    float u, v;
} FSVertex;
typedef struct
{
    void* texture;
    u32 values[6];
    float constant[4];
    int changed;
    const void* draw;
    FSVertex outline[4];
} FSChange;
typedef struct
{
    u32 locked, ready, stamp, native_only;
    u8 valid[144];
    int baked[144];
} FSPage;
static void *methods[111], *fs_ps = (void*)3, *selected;
static int texture_gets, state_gets, refs, tiles, quad_ok = 1;
static u32 fs_native_draw_scope;
static u32 fs_enabled = 1, fs_pack_count = 1, fs_fault, fs_clock, fs_skips, fs_draws, fs_pack_version = 4;
static u8 key[32], *fs_pack_index = key;
static struct
{
    int active;
} g_capture_modes;
static FSPage page, discovered_page;
static int live_identity, desc_ok = 1, claims, notes;
static int tile_ready, writes, fail_bind, fail_restore, transient_restore, restoring;
static void *bound_texture = (void*)1, *bound_ps;
static u32 samplers[12], baseline_samplers[12];
static float constant[4], baseline_constant[4];
typedef struct
{
    u32 signature, row;
    const u8* bitmap;
} FSNativeKey;
static void fs_note(u32 bit, const char* msg)
{
    (void)bit;
    (void)msg;
    notes++;
}
static int fs_native_live_identity(void* t, u32 cell, FSNativeKey* out)
{
    (void)out;
    HOST_CHECK(cell == 7);
    return t == (void*)4 && live_identity;
}
static int fs_desc(void* t)
{
    HOST_CHECK(t == (void*)4);
    return desc_ok;
}
static FSPage* fs_claim(void* t)
{
    HOST_CHECK(t == (void*)4);
    claims++;
    return &discovered_page;
}
static const u32 fs_ss[][2] = {{1, 3}, {2, 3}, {5, 2}, {6, 2}, {7, 0}, {11, 0}};
static int texture(void* d, u32 slot, void** out)
{
    (void)d;
    HOST_CHECK(!slot);
    texture_gets++;
    *out = selected;
    if (selected)
        refs++;
    return 0;
}
static int fvf(void* d, void* out)
{
    (void)d;
    state_gets++;
    *(u32*)out = 0x144;
    return 0;
}
static int shader(void* d, void* out)
{
    (void)d;
    state_gets++;
    *(void**)out = 0;
    return 0;
}
static int state(void* d, u32 n, u32* out)
{
    (void)d;
    state_gets++;
    *out = 0;
    return 0;
}
static int pl_state(void* d, u32 a, u32 b)
{
    (void)d;
    state_gets++;
    return 1;
}
static int pl_stage(void* d, u32 a, u32 b, u32 c)
{
    (void)d;
    state_gets++;
    return 1;
}
static void ms_release(void** p)
{
    if (*p)
    {
        HOST_CHECK(refs > 0);
        refs--;
        *p = 0;
    }
}
static FSPage* fs_find(void* t)
{
    return t == (void*)1 ? &page : (t == (void*)4 && claims ? &discovered_page : 0);
}
static int fs_quad(const FSVertex* q)
{
    return quad_ok ? 7 : -1;
}
/* Stop before any modification: testing the guard path and ownership ref. */
static int fs_tile(void* d, FSPage* p, u32 c, void** f, u32* dest, int native_producer)
{
    HOST_CHECK((p == &page || p == &discovered_page) && c == 7);
    tiles++;
    *f = (void*)5;
    *dest = 7;
    return tile_ready;
}
static int fs_compile(void* d)
{
    return tile_ready;
}
static int fs_outline_quad_to(const FSVertex* q, FSVertex* o, u32 c, u32 w, u32 d)
{
    HOST_CHECK(tile_ready && w == 11 && c == 7 && d == 7);
    memcpy(o, q, 4 * sizeof(*o));
    return 1;
}
static int fail_write(void)
{
    writes++;
    if (restoring && transient_restore) { transient_restore = 0; return -1; }
    if (fail_bind && writes == fail_bind) { restoring = 1; return -1; }
    if (restoring && fail_restore) return -1;
    return 0;
}
static int get_sampler(void* d, u32 slot, u32 k, u32* v)
{ HOST_CHECK(slot == 0 && k < 12); *v = samplers[k]; return 0; }
static int set_sampler(void* d, u32 slot, u32 k, u32 v)
{ HOST_CHECK(slot == 0 && k < 12); samplers[k] = v; return fail_write(); }
static int get_constant(void* d, u32 r, float* v, u32 n)
{ HOST_CHECK(r == 0 && n == 1); memcpy(v, constant, sizeof constant); return 0; }
static int set_constant(void* d, u32 r, float* v, u32 n)
{ HOST_CHECK(r == 0 && n == 1); memcpy(constant, v, sizeof constant); return fail_write(); }
static int bind_texture(void* d, u32 slot, void* v)
{ HOST_CHECK(slot == 0); bound_texture = v; return fail_write(); }
static int bind_shader(void* d, void* v)
{ bound_ps = v; return fail_write(); }
static void g_msg(const char* s)
{
    (void)s;
}
#include "font_sdf_begin_actual.inc"
static void draw(void)
{
    FSVertex q[4] = {0};
    FSChange c;
    HOST_CHECK(!fs_begin((void*)9, 0x71d582, 5, 2, q, sizeof(FSVertex), &c));
    HOST_CHECK(!refs && !c.changed && c.draw == q);
}
int main(void)
{
    methods[64] = texture;
    methods[90] = fvf;
    methods[93] = methods[108] = shader;
    methods[58] = state;
    selected = (void*)2;
    for (int i = 0; i < 1000; i++)
        draw();
    HOST_CHECK(texture_gets == 1000 && !state_gets && !tiles);
    selected = 0;
    draw();
    HOST_CHECK(texture_gets == 1001 && !state_gets && !tiles);
    selected = (void*)1;
    page.ready = 1;
    page.valid[7] = 1;
    page.locked = 1;
    draw();
    HOST_CHECK(texture_gets == 1002 && !state_gets && !tiles);
    page.locked = 0;
    page.ready = 0;
    draw();
    HOST_CHECK(texture_gets == 1003 && !state_gets && !tiles);
    page.ready = 1;
    page.valid[7] = 0;
    draw();
    HOST_CHECK(texture_gets == 1004 && !state_gets && !tiles);
    page.valid[7] = 1;
    quad_ok = 0;
    draw();
    HOST_CHECK(texture_gets == 1004 && !state_gets && !tiles);
    quad_ok = 1;
    draw();
    HOST_CHECK(texture_gets == 1005 && state_gets == 23 && tiles == 1);
    /* No observation history: require exact native key AND descriptor; v1 cannot claim. */
    selected = (void*)4;
    draw();
    HOST_CHECK(!claims && tiles == 1);
    live_identity = 1;
    desc_ok = 0;
    draw();
    HOST_CHECK(!claims && tiles == 1);
    desc_ok = 1;
    fs_pack_version = 1;
    draw();
    HOST_CHECK(!claims && tiles == 1);
    fs_pack_version = 4;
    draw();
    HOST_CHECK(claims == 1 && discovered_page.native_only && tiles == 2 && state_gets == 46);
    draw();
    HOST_CHECK(claims == 1 && tiles == 3 && state_gets == 69);
    discovered_page.native_only = 0;
    draw();
    HOST_CHECK(tiles == 3 && state_gets == 69);
    /* Native producer bypasses redundant snapshot and state classification. */
    fs_native_draw_scope = 1;
    selected = (void*)4;
    desc_ok = 0;
    draw();
    HOST_CHECK(tiles == 4 && state_gets == 72);
    discovered_page.locked = 1;
    draw();
    HOST_CHECK(tiles == 4 && state_gets == 72);
    discovered_page.locked = 0;
    fs_native_draw_scope = 0;
    draw();
    HOST_CHECK(tiles == 4 && state_gets == 72);
    /* Complete native-state transaction with an admitted tile; the actual
       outline geometry is independently covered by test_font_sdf_outline.py. */
    methods[68] = get_sampler;
    methods[69] = set_sampler;
    methods[110] = get_constant;
    methods[109] = set_constant;
    methods[65] = bind_texture;
    methods[107] = bind_shader;
    tile_ready = 1;
    selected = (void*)1;
    key[1] = 11;
    page.ready = page.valid[7] = 1;
    FSVertex q[4] = {0};
    FSChange c;
    for (int i = 0; i < 12; ++i) baseline_samplers[i] = 99;
    /* Two native sampler values already match the desired policy. */
    baseline_samplers[1] = 3; baseline_samplers[7] = 0;
    for (int i = 0; i < 4; ++i) baseline_constant[i] = (float)i;
    for (int scenario = 0; scenario < 11; ++scenario)
    {
        memcpy(samplers, baseline_samplers, sizeof samplers);
        memcpy(constant, baseline_constant, sizeof constant);
        bound_texture = selected; bound_ps = 0;
        writes = restoring = fail_restore = transient_restore = fs_fault = 0;
        fail_bind = scenario >= 1 && scenario <= 7 ? scenario : scenario == 9 ? 3 : 0;
        fail_restore = scenario == 9;
        if (scenario >= 1 && scenario <= 7) transient_restore = 1;
        int result = fs_begin((void*)9, 0x71d582, 5, 2, q, sizeof(FSVertex), &c);
        if (scenario == 0 || scenario == 8 || scenario == 10)
        {
            HOST_CHECK(result == 1 && c.changed && bound_texture == (void*)5 && bound_ps == fs_ps && writes == 7);
            restoring = 1;
            transient_restore = scenario == 8;
            fail_restore = scenario == 10;
            HOST_CHECK(fs_end((void*)9, &c) == (scenario != 10));
            HOST_CHECK(fs_fault == (scenario == 10));
            HOST_CHECK(writes == (scenario == 10 ? 21 : 14 + (scenario == 8)));
        }
        else if (scenario == 9) HOST_CHECK(result == -1 && fs_fault);
        else HOST_CHECK(result == 0 && !fs_fault);
        HOST_CHECK(!refs && !c.changed);
        if (scenario != 9 && scenario != 10)
            HOST_CHECK(bound_texture == selected && !bound_ps && !memcmp(samplers, baseline_samplers, sizeof samplers) &&
                   !memcmp(constant, baseline_constant, sizeof constant));
    }
    puts("11 complete SDF transactions, no-op sampler elision, seven partial binding failures with restore retry, "
         "and persistent restore refusal PASS");
    puts("1000 unrelated draws, legacy and live-key page admission, lock/snapshot gates, state query ordering and "
         "balanced references PASS");
    /* Native producer page batch: first glyph binds the page state, the next
       glyph in the page performs no D3D9 state reads/writes, and the page-end
       flush restores the native bindings. */
    memcpy(samplers, baseline_samplers, sizeof samplers);
    memcpy(constant, baseline_constant, sizeof constant);
    selected = (void*)1;
    bound_texture = selected;
    bound_ps = 0;
    page.ready = page.valid[7] = 1;
    key[1] = 11;
    tile_ready = 1;
    fail_bind = restoring = fail_restore = transient_restore = fs_fault = 0;
    writes = tiles = 0;
    fs_native_draw_scope = 1;
    HOST_CHECK(fs_begin((void*)9, 0x71d582, 5, 2, q, sizeof(FSVertex), &c) == 1 && fs_end((void*)9, &c) == 1);
    HOST_CHECK(writes == 7 && tiles == 1 && refs == 1 && bound_texture == (void*)5 && bound_ps == fs_ps);
    {
        int w = writes, g = state_gets, tg = texture_gets;
        HOST_CHECK(fs_begin((void*)9, 0x71d582, 5, 2, q, sizeof(FSVertex), &c) == 1 && fs_end((void*)9, &c) == 1);
        HOST_CHECK(writes == w && state_gets == g && texture_gets == tg && tiles == 2 && refs == 1);
    }
    HOST_CHECK(fs_flush() == 1);
    HOST_CHECK(writes == 14 && refs == 0 && bound_texture == selected && !bound_ps &&
               !memcmp(samplers, baseline_samplers, sizeof samplers) &&
               !memcmp(constant, baseline_constant, sizeof constant) && !fs_batch.active);
    fs_native_draw_scope = 0;
    puts("native font page batch: first glyph binds, second glyph has no state queries/setters, page flush restores PASS");
    return 0;
}
