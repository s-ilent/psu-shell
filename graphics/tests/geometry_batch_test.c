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
#define COUNT(a) (sizeof(a) / sizeof((a)[0]))
#define GM(o, n, T) ((T)(*(void***)(o))[n])
typedef GHR (*Gcode)(void*, void*, u32*);
typedef GHR (*G0)(void*);
typedef u32 (*GU0)(void*);
typedef GHR (*Gget)(void*, u32, u32*);
typedef GHR (*Gset)(void*, u32, u32);
typedef GHR (*Gobj)(void*, u32, void**);
typedef GHR (*Gout)(void*, void*);
typedef GHR (*GBGetStream)(void*, u32, void**, u32*, u32*);
typedef GHR (*GBSetStream)(void*, u32, void*, u32, u32);
typedef GHR (*GBStateBlock)(void*, u32, void**);
typedef GHR (*Gclear)(void*, u32, const void*, u32, u32, float, u32);
typedef GHR (*Gdrawidx)(void*, u32, int, u32, u32, u32, u32);
typedef struct
{
    u32 format, type, usage, pool, ms, quality, w, h;
} GDesc;
static void *vt[120], *ov[6], **device = vt;
typedef struct
{
    void *vb, *ib, *ps;
    u32 off, stride, rs[256], vp[6], projection;
} S;
static S live, baseline;
typedef struct
{
    void** vt;
    unsigned refs;
    S state;
} O;
static O main_rt, main_ds, side_rt, side_ds, shader, fast_shader, decl, vbs[3], ibs[3], packets[3], boundary;
static void *rt, *ds, *rp_target, *rp_native_depth, *dn_surf = &side_rt, *dn_depth = &side_ds;
static u32 g_frames = 4, g_capture_active, g_recording, dn_fault, dn_closed, rp_live_fault, rp_buffer_fault,
           rp_frame = 4, rp_count, rp_geom_pending, dn_w = 1920, dn_h = 1080, dn_frame = ~0u, dn_draws,
           dn_projection_valid, pl_fault;
static struct RPDraw
{
    void *state, *vb, *ib, *geometry_ps;
    u32 offset, stride, type, min, verts, start, count, material;
    int base;
    u32 texture_guarded;
} rp_draw[3];
static u32 stream_frequency = 1, decl_stream;
static unsigned fast_available, expect_fast;
static void* rp_batch_opaque_shader(void* d, u32 family)
{
    HOST_CHECK(family < 3);
    return fast_available ? &fast_shader : 0;
}
static unsigned pair_calls, restore_calls, clears, draws, fail_draw, fail_apply, fail_restore, fail_admit, fail_alloc,
    fail_capture, fail_set, apply_calls, active = 1, projection_count;
static u32 add(void* p)
{
    return ++((O*)p)->refs;
}
static u32 rel(void* p)
{
    O* o = p;
    HOST_CHECK(o->refs > 1);
    return --o->refs;
}
static void ms_release(void** p)
{
    if (*p)
    {
        GM(*p, 2, GU0)(*p);
        *p = 0;
    }
}
static int gp_live_active(void)
{
    return active;
}
static int ms_desc(void* p, GDesc* x)
{
    if (p != &main_rt)
        return 0;
    *x = (GDesc){21, 1, 1, 0, 8, 0, 1920, 1080};
    return 1;
}
static int dn_alloc(void* d, u32 w, u32 h)
{
    HOST_CHECK(w == 1920 && h == 1080);
    return !fail_alloc;
}
static void dn_error(const char* s)
{
    HOST_CHECK(s);
    dn_fault = 1;
}
static void dn_projection_record(void* d, const u32* vp)
{
    HOST_CHECK(vp[2] == 1920 && vp[3] == 1080 && live.projection == 11 + projection_count);
    projection_count++;
    dn_projection_valid = 1;
}
static void rp_free(void)
{
    for (u32 i = 0; i < rp_count; i++)
    {
        ms_release(&rp_draw[i].state);
        ms_release(&rp_draw[i].geometry_ps);
    }
    rp_count = rp_geom_pending = 0;
}
static void rp_record_ex(void* d, u32 type, int base, u32 min, u32 verts, u32 start, u32 count, int liveflag, u32 kind,
                         u32 world)
{
    if (fail_admit)
        return;
    HOST_CHECK(rp_count < 3 && liveflag);
    u32 i = rp_count++;
    packets[i].state = live;
    add(&packets[i]);
    rp_draw[i] =
        (struct RPDraw){&packets[i], &vbs[i], &ibs[i], 0, 16 + i, 36, type, min, verts, start, count, kind, base};
    rp_target = rt;
    rp_native_depth = ds;
}
#include "world_ao_policy.inc"
static GHR getfreq(void* d, u32 slot, u32* out)
{
    HOST_CHECK(!slot);
    *out = stream_frequency;
    return 0;
}
static GHR getdecl(void* d, void* out)
{
    *(void**)out = &decl;
    add(&decl);
    return 0;
}
static GHR declaration(void* d, void* out, u32* n)
{
    HOST_CHECK(*n >= 2);
    *n = 2;
    if (out)
    {
        u32 e[4] = {decl_stream, 2, 0xff, 0x11};
        memcpy(out, e, sizeof e);
    }
    return 0;
}
static GHR getrs(void* d, u32 k, u32* p)
{
    *p = live.rs[k];
    return 0;
}
static GHR setrs(void* d, u32 k, u32 v)
{
    if (fail_set)
    {
        fail_set = 0;
        return -1;
    }
    live.rs[k] = v;
    return 0;
}
static GHR getrt(void* d, u32 slot, void** p)
{
    *p = slot ? 0 : rt;
    if (*p)
        add(*p);
    return slot ? -1 : 0;
}
static GHR getds(void* d, void* p)
{
    *(void**)p = ds;
    add(ds);
    return 0;
}
static GHR getvp(void* d, void* p)
{
    memcpy(p, live.vp, sizeof live.vp);
    return 0;
}
static GHR setvp(void* d, void* p)
{
    memcpy(live.vp, p, sizeof live.vp);
    return 0;
}
static GHR getstream(void* d, u32 i, void** p, u32* off, u32* stride)
{
    HOST_CHECK(!i);
    *p = live.vb;
    if (*p)
        add(*p);
    *off = live.off;
    *stride = live.stride;
    return 0;
}
static GHR setstream(void* d, u32 i, void* p, u32 off, u32 stride)
{
    HOST_CHECK(!i);
    live.vb = p;
    live.off = off;
    live.stride = stride;
    return 0;
}
static GHR getib(void* d, void* p)
{
    *(void**)p = live.ib;
    if (live.ib)
        add(live.ib);
    return 0;
}
static GHR setib(void* d, void* p)
{
    live.ib = p;
    return 0;
}
static GHR setps(void* d, void* p)
{
    live.ps = p;
    return 0;
}
static GHR capture(void* d, u32 k, void** p)
{
    HOST_CHECK(k == 1);
    if (fail_capture)
        return -1;
    boundary.state = live;
    *p = &boundary;
    add(*p);
    return 0;
}
static GHR apply(void* p)
{
    apply_calls++;
    if (fail_apply == apply_calls)
        return -1;
    live = ((O*)p)->state;
    return 0;
}
static GHR ms_pair(void* d, void* r, void* z)
{
    pair_calls++;
    rt = r;
    ds = z;
    memset(live.vp, 0, sizeof live.vp);
    return 0;
}
static GHR ms_restore_pair(void* d, void* r, void* z)
{
    restore_calls++;
    rt = r;
    ds = z;
    return 0;
}
static GHR ms_restore_block(void* p)
{
    HOST_CHECK(p == &boundary);
    if (fail_restore)
        return -1;
    return apply(p);
}
static GHR clear(void* d, u32 n, const void* r, u32 flags, u32 c, float z, u32 st)
{
    HOST_CHECK(rt == dn_surf && ds == dn_depth && flags == 3 && z == 1 && live.vp[2] == 1920);
    clears++;
    return 0;
}
static GHR draw(void* d, u32 type, int base, u32 min, u32 verts, u32 start, u32 count)
{
    unsigned i = draws++;
    HOST_CHECK(i < 3 && rt == dn_surf && ds == dn_depth && live.ps == (expect_fast && i != 1 ? &fast_shader : &shader) &&
           live.vb == &vbs[i] && live.ib == &ibs[i] && live.off == 16 + i && live.stride == 36 && live.vp[2] == 1920 &&
           live.projection == 11 + i);
    HOST_CHECK(type == 5 && base == (int)i && min == 2 && verts == 9 && start == 4 && count == 3);
    if(rp_draw[i].texture_guarded){static const u32 ref[]={73,127,0},func[]={5,7,8};HOST_CHECK(live.rs[15]==1&&live.rs[24]==ref[i]&&live.rs[25]==func[i]);}
    HOST_CHECK(!live.rs[27] && !live.rs[52] && live.rs[168] == 15 && !live.rs[194] && !live.rs[161] && !live.rs[206] &&
           !live.rs[28]);
    return fail_draw == draws ? -1 : 0;
}
static int rp_forward_vertex(void*d,const struct RPDraw*q){(void)d;(void)q;return 1;}
static u32 tagged_mask;
static int fw_texture_slots(void*d,u32 mask){HOST_CHECK(d==&device);return (mask&tagged_mask)==mask;}
#include "graphics_geometry_batch.inc"
static void reset(void)
{
    O* all[] = {&main_rt, &main_ds, &side_rt, &side_ds, &shader, &fast_shader, &decl,       &boundary,  &vbs[0],
                &vbs[1],  &vbs[2],  &ibs[0],  &ibs[1],  &ibs[2], &packets[0],  &packets[1], &packets[2]};
    for (unsigned i = 0; i < COUNT(all); i++)
    {
        HOST_CHECK(!all[i]->refs || all[i]->refs == 1);
        all[i]->vt = ov;
        all[i]->refs = 1;
    }
    memset(&live, 0, sizeof live);
    live.vp[2] = 1920;
    live.vp[3] = 1080;
    live.vp[5] = 0x3f800000;
    live.rs[27] = live.rs[52] = live.rs[194] = live.rs[161] = live.rs[206] = live.rs[28] = 1;
    live.rs[168] = 7;
    rt = &main_rt;
    ds = &main_ds;
    rp_count = rp_geom_pending = 0;
    rp_frame = g_frames;
    dn_frame = ~0u;
    dn_draws = dn_projection_valid = dn_fault = dn_closed = pl_fault = 0;
    fast_available = expect_fast = tagged_mask = 0;
    stream_frequency = 1;
    decl_stream = 0;
    pair_calls = restore_calls = clears = draws = fail_draw = fail_apply = fail_restore = fail_admit = fail_alloc =
        fail_capture = fail_set = apply_calls = projection_count = 0;
}
static void queue(unsigned n)
{
    for (unsigned i = 0; i < n; i++)
    {
        live.projection = 11 + i;
        HOST_CHECK(rp_stage_geometry(&device, 5, i, 2, 9, 4, 3,
                                 i == 0   ? RP_LIT
                                 : i == 1 ? RP_WORLD_FIXED_TEXTURE
                                          : RP_BAKED_C1T1,
                                 i != 0, &shader) == 1);
    }
    HOST_CHECK(rp_geom_pending == n && shader.refs == 1 + n && !draws && !pair_calls);
    live.projection = 99;
    live.vb = &vbs[2];
    live.ib = &ibs[2];
    live.off = 99;
    live.stride = 48;
    baseline = live;
}
int main(void)
{
    ov[1] = add;
    ov[2] = rel;
    ov[5] = apply;
    ov[4] = declaration;
    vt[103] = getfreq;
    vt[88] = getdecl;
    vt[58] = getrs;
    vt[57] = setrs;
    vt[38] = getrt;
    vt[40] = getds;
    vt[48] = getvp;
    vt[47] = setvp;
    vt[101] = getstream;
    vt[100] = setstream;
    vt[105] = getib;
    vt[104] = setib;
    vt[107] = setps;
    vt[59] = capture;
    vt[43] = clear;
    vt[82] = draw;
    reset();
    live.rs[15] = 1;
    HOST_CHECK(!rp_stage_geometry(&device, 5, 0, 2, 9, 4, 3, 0, 0, &shader));
    live.rs[15] = 0;
    live.vp[2] = 100;
    HOST_CHECK(!rp_stage_geometry(&device, 5, 0, 2, 9, 4, 3, 0, 0, &shader));
    live.vp[2] = 1920;
    stream_frequency = 0x40000001u;
    HOST_CHECK(!rp_stage_geometry(&device, 5, 0, 2, 9, 4, 3, 0, 0, &shader));
    stream_frequency = 1;
    decl_stream = 1;
    HOST_CHECK(!rp_stage_geometry(&device, 5, 0, 2, 9, 4, 3, 0, 0, &shader) && decl.refs == 1);
    decl_stream = 0;
    fail_admit = 1;
    HOST_CHECK(rp_stage_geometry(&device, 5, 0, 2, 9, 4, 3, 0, 0, &shader) == -1 && !rp_geom_pending);
    fail_admit = 0;
    queue(3);
    HOST_CHECK(rp_flush_geometry(&device) && draws == 3 && dn_draws == 3 && clears == 1 && pair_calls == 1 &&
           restore_calls == 1 && rp_geom_pending == 0 && rp_count == 3 && shader.refs == 1 && rt == &main_rt &&
           ds == &main_ds && !memcmp(&live, &baseline, sizeof live));
    HOST_CHECK(rp_flush_geometry(&device) && pair_calls == 1);
    for (u32 i = 0; i < 3; i++)
        HOST_CHECK(rp_geom_family_draws[i] == 1 && rp_geom_family_queued[i] == 1);
    rp_free();
    for (unsigned f = 1; f <= 9; f++)
    {
        reset();
        queue(3);
        if (f <= 3)
            fail_draw = f;
        else if (f <= 6)
            fail_apply = f - 3;
        else if (f == 7)
            fail_set = 1;
        else if (f == 8)
            fail_capture = 1;
        else
            fail_alloc = 1;
        HOST_CHECK(!rp_flush_geometry(&device) && dn_fault && !pl_fault && !rp_geom_pending && shader.refs == 1 &&
               rt == &main_rt && ds == &main_ds && !memcmp(&live, &baseline, sizeof live));
        rp_free();
    }
    reset();
    fast_available = expect_fast = 1;
    for (u32 i = 0; i < 3; i++)
    {
        live.projection = 11 + i;
        live.rs[15] = (i == 1);
        HOST_CHECK(rp_stage_geometry(&device, 5, i, 2, 9, 4, 3,
                                 i == 0   ? RP_LIT
                                 : i == 1 ? RP_WORLD_FIXED_COLOUR
                                          : RP_BAKED_C1T1,
                                 i != 0, &shader) == 1);
    }
    HOST_CHECK(shader.refs == 2 && fast_shader.refs == 3 && rp_geom_vertex_alpha == 1 && rp_geom_texture_free == 2);
    baseline = live;
    HOST_CHECK(rp_flush_geometry(&device) && draws == 3 && shader.refs == 1 && fast_shader.refs == 1 &&
           !memcmp(&live, &baseline, sizeof live));
    rp_free();
    reset();
    live.rs[15] = 1;
    HOST_CHECK(!rp_stage_geometry(&device,5,0,2,9,4,3,RP_WORLD_FIXED_TEXTURE,1,&shader));
    HOST_CHECK(!rp_stage_geometry(&device,5,0,2,9,4,3,RP_WORLD_FIXED_TWO_STAGE,1,&shader));
    tagged_mask = 1;
    HOST_CHECK(!rp_stage_geometry(&device,5,0,2,9,4,3,RP_WORLD_FIXED_TWO_STAGE,1,&shader));
    HOST_CHECK(!rp_stage_geometry(&device,5,0,2,9,4,3,RP_LIT,0,&shader));
    fast_available = 1;
    live.rs[24] = 73; live.rs[25] = 5; live.projection = 11;
    HOST_CHECK(rp_stage_geometry(&device,5,0,2,9,4,3,RP_WORLD_FIXED_TEXTURE,1,&shader)==1);
    tagged_mask=3; live.rs[24]=127; live.rs[25]=7; live.projection=12;
    HOST_CHECK(rp_stage_geometry(&device,5,1,2,9,4,3,RP_WORLD_FIXED_TWO_STAGE,1,&shader)==1);
    live.rs[24]=0; live.rs[25]=8; live.projection=13;
    HOST_CHECK(rp_stage_geometry(&device,5,2,2,9,4,3,RP_BAKED_C1T1,1,&shader)==1);
    HOST_CHECK(rp_geom_pending==3&&rp_geom_texture_alpha==3&&rp_geom_alpha_untagged==3&&
               rp_draw[0].texture_guarded&&rp_draw[1].texture_guarded&&rp_draw[2].texture_guarded&&fast_shader.refs==1);
    baseline=live;
    HOST_CHECK(rp_flush_geometry(&device)&&draws==3&&pair_calls==1&&!memcmp(&live,&baseline,sizeof live));
    rp_free();
    reset();
    queue(3);
    fail_restore = 1;
    HOST_CHECK(!rp_flush_geometry(&device) && dn_fault && pl_fault && !rp_geom_pending && shader.refs == 1);
    rp_free();
    puts("retained geometry: three ordered draws / one pair, immutable packet references, alpha/viewport/admission "
         "rejection, nine recoverable failures and restoration failure PASS");
    return 0;
}
