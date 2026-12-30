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
typedef int GHR;
#define COUNT(a) (sizeof(a) / sizeof((a)[0]))
#define GM(o, n, T) ((T)(*(void***)(o))[n])
typedef GHR (*Gout)(void*, void*);
typedef GHR (*Gbind)(void*, u32, void*);
typedef GHR (*Gobj)(void*, u32, void**);
typedef GHR (*Gget)(void*, u32, u32*);
typedef GHR (*Gset)(void*, u32, u32);
typedef GHR (*G0)(void*);
static void *dv[60], *bv[6], **device = dv, **block = bv;
typedef struct
{
    int refs;
    float depth;
} Obj;
static Obj main_rt = {1, 0}, main_ds = {1, .4f}, side_rt = {1, 0}, side_ds = {1, 1};
static Obj *rt = &main_rt, *ds = &main_ds;
static u32 rs[256], original[256], vp[6], original_vp[6] = {0, 0, 1920, 1080, 0, 0x3f800000};
static int bind_calls, fail_first, fail_second, state_writes, fail_state = -1, fail_get = -1, block_calls, block_fail;
static void g_msg(const char* s)
{
    (void)s;
}
static void ms_release(void** p)
{
    if (*p)
    {
        HOST_CHECK(((Obj*)*p)->refs > 1);
        --((Obj*)*p)->refs;
        *p = 0;
    }
}
static GHR bind_error(void)
{
    ++bind_calls;
    return bind_calls == fail_first || bind_calls == fail_second ? -1 : 0;
}
static GHR setrt(void* d, u32 i, void* p)
{
    HOST_CHECK(!i && p);
    if (bind_error() < 0)
        return -1;
    rt = p;
    memset(vp, 0, sizeof vp);
    return 0;
}
static GHR setds(void* d, void* p)
{
    if (bind_error() < 0)
        return -1;
    ds = p;
    return 0;
}
static GHR getrt(void* d, u32 i, void** p)
{
    HOST_CHECK(!i);
    *p = rt;
    if (rt)
        rt->refs++;
    return rt ? 0 : -1;
}
static GHR getds(void* d, void* p)
{
    *(void**)p = ds;
    if (ds)
        ds->refs++;
    return ds ? 0 : -1;
}
static GHR getvp(void* d, void* p)
{
    memcpy(p, vp, sizeof vp);
    return 0;
}
static GHR setvp(void* d, void* p)
{
    memcpy(vp, p, sizeof vp);
    return 0;
}
static GHR get(void* d, u32 i, u32* p)
{
    if ((int)i == fail_get)
        return -1;
    *p = rs[i];
    return 0;
}
static GHR set(void* d, u32 i, u32 v)
{
    state_writes++;
    if ((int)i == fail_state)
        return -1;
    rs[i] = v;
    return 0;
}
static GHR apply(void* b)
{
    ++block_calls;
    if (block_fail)
    {
        --block_fail;
        return -1;
    }
    return 0;
}
#include "../modules/graphics_restore.inc"
#include "../modules/graphics_boundary_guard.inc"
static void reset(void)
{
    rt = &main_rt;
    ds = &main_ds;
    main_ds.depth = .4f;
    side_ds.depth = 1;
    memcpy(vp, original_vp, sizeof vp);
    memcpy(rs, original, sizeof rs);
    bind_calls = fail_first = fail_second = state_writes = 0;
    fail_state = fail_get = -1;
}
/* Model native LEQUAL and alpha blend. This is a logical check, not a GPU. */
static int translucent(float z)
{
    HOST_CHECK(rs[7] == 1 && rs[23] == 4 && rs[14] == 0 && rs[27] == 1 && rs[19] == 5 && rs[20] == 6);
    return ds && z <= ds->depth;
}
static void intact(void)
{
    HOST_CHECK(rt == &main_rt && ds == &main_ds && main_ds.depth == .4f && !memcmp(vp, original_vp, sizeof vp) &&
           !memcmp(rs, original, sizeof rs));
    HOST_CHECK(!translucent(.6f) && translucent(.3f));
    HOST_CHECK(main_rt.refs == 1 && main_ds.refs == 1 && side_rt.refs == 1 && side_ds.refs == 1);
}
int main(void)
{
    GPBoundary c;
    dv[37] = setrt;
    dv[39] = setds;
    dv[38] = getrt;
    dv[40] = getds;
    dv[47] = setvp;
    dv[48] = getvp;
    dv[57] = set;
    dv[58] = get;
    bv[5] = apply;
    original[7] = original[27] = 1;
    original[23] = 4;
    original[19] = 5;
    original[20] = 6;
    reset();
    HOST_CHECK(gp_boundary_save(&device, &c) && gp_boundary_restore(&device, &c) && !bind_calls && !state_writes);
    intact();
    for (int i = 1; i <= 3; i++)
    {
        reset();
        HOST_CHECK(gp_boundary_save(&device, &c));
        rt = &side_rt;
        ds = &side_ds;
        memset(vp, 0, sizeof vp);
        rs[7] = 0;
        rs[14] = 1;
        rs[23] = 8;
        rs[27] = 0;
        fail_first = i;
        HOST_CHECK(gp_boundary_restore(&device, &c));
        HOST_CHECK(bind_calls == i + 3 && state_writes == 4);
        intact();
    }
    for (u32 i = 0; i < COUNT(gp_boundary_keys); i++)
    {
        reset();
        HOST_CHECK(gp_boundary_save(&device, &c));
        rs[gp_boundary_keys[i]] ^= 1;
        HOST_CHECK(gp_boundary_restore(&device, &c) && state_writes == 1 && !bind_calls);
        intact();
    }
    reset();
    fail_get = 23;
    HOST_CHECK(!gp_boundary_save(&device, &c) && main_rt.refs == 1 && main_ds.refs == 1 && !bind_calls && !state_writes);
    reset();
    HOST_CHECK(gp_boundary_save(&device, &c));
    rs[7] = 0;
    fail_state = 7;
    HOST_CHECK(!gp_boundary_restore(&device, &c) && main_rt.refs == 1 && main_ds.refs == 1);
    reset();
    HOST_CHECK(gp_boundary_save(&device, &c));
    rt = &side_rt;
    ds = &side_ds;
    fail_first = 3;
    fail_second = 6;
    HOST_CHECK(!gp_boundary_restore(&device, &c) && main_rt.refs == 1 && main_ds.refs == 1);
    block_fail = 1;
    block_calls = 0;
    HOST_CHECK(ms_restore_block(&block) >= 0 && block_calls == 2);
    block_fail = 2;
    block_calls = 0;
    HOST_CHECK(ms_restore_block(&block) < 0 && block_calls == 2);
    puts("native translucent depth continuity, 3 attachment failure stages, 12 state mismatches, capture and "
         "persistent restore failures, state-block retry PASS");
    return 0;
}
