/* D3D9 mock: run actual candidate COM dispatch with reference ownership checks. */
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
#include "../research/aoti-offline/shadow_capacity.h"

typedef struct Obj
{
    void** vt;
    int refs;
    ScDesc desc;
    struct Obj* surface;
} Obj;
static Obj device, oldtex, olddepth, oldsurface, newtex, newdepth, newsurface;
static void *texture, *depth, *surface, *published;
static void *devvt[30], *texvt[19], *survt[13];
static int step, fail_at, null_at, bad_at, stale_at;
static unsigned maxw, maxh, target, format;
static int created, depth_created, committed, old_released;
static int hit(void)
{
    ++step;
    return step == fail_at;
}
static void check_old(void)
{
    HOST_CHECK(texture == &oldtex && depth == &olddepth && surface == &oldsurface && published == &oldtex);
}
static unsigned release_obj(void* p)
{
    Obj* o = p;
    HOST_CHECK(o->refs > 0);
    --o->refs;
    if (o == &oldtex || o == &olddepth || o == &oldsurface)
    {
        if (o->refs == 0 || (o == &oldsurface && o->refs == 1 && texture == &newtex))
        {
            HOST_CHECK(texture == &newtex && depth == &newdepth && surface == &newsurface && published == &newtex);
            ++old_released;
            committed = 1;
        }
    }
    if (o->refs == 0 && o->surface)
    {
        HOST_CHECK(o->surface->refs > 0);
        --o->surface->refs;
    }
    return (unsigned)o->refs;
}
static int getdesc(void* p, ScDesc* d)
{
    Obj* o = p;
    HOST_CHECK(o->refs > 0);
    if (hit())
        return -1;
    *d = o->desc;
    if (step == bad_at)
        ++d->width;
    if (step == stale_at)
        published = 0;
    return 0;
}
static int getleveldesc(void* p, unsigned i, ScDesc* d)
{
    HOST_CHECK(i == 0);
    return getdesc(p, d);
}
static int getsurface(void* p, unsigned i, void** out)
{
    Obj* o = p;
    HOST_CHECK(i == 0 && o->refs > 0 && o->surface && o->surface->refs > 0);
    int fail = hit();
    if (step == null_at)
        return 0;
    *out = o->surface;
    ++o->surface->refs;
    return fail ? -1 : 0;
}
static int getcaps(void* p, ScCaps* c)
{
    HOST_CHECK(p == &device);
    if (hit())
        return -1;
    memset(c, 0, sizeof(*c));
    c->max_width = maxw;
    c->max_height = maxh;
    return 0;
}
static ScDesc make_desc(unsigned size, unsigned fmt, unsigned usage)
{
    ScDesc d = {fmt, 1, usage, 0, 0, 0, size, size};
    return d;
}
static int create_texture(void* p, unsigned w, unsigned h, unsigned levels, unsigned usage, unsigned fmt, unsigned pool,
                          void** out, void** shared)
{
    HOST_CHECK(p == &device && w == target && h == w && levels == 1 && usage == 1 && fmt == format && pool == 0 && !shared);
    check_old();
    int fail = hit();
    if (step == null_at)
        return 0;
    HOST_CHECK(!newtex.refs && !newsurface.refs);
    newtex.refs = 1;
    newsurface.refs = 1;
    newtex.desc = newsurface.desc = make_desc(w, fmt, 1);
    *out = &newtex;
    ++created;
    return fail ? -1 : 0;
}
static int create_depth(void* p, unsigned w, unsigned h, unsigned fmt, unsigned ms, unsigned q, int discard, void** out,
                        void** shared)
{
    HOST_CHECK(p == &device && w == target && h == w && fmt == 75 && !ms && !q && discard == 1 && !shared);
    check_old();
    int fail = hit();
    if (step == null_at)
        return 0;
    HOST_CHECK(!newdepth.refs);
    newdepth.refs = 1;
    newdepth.desc = make_desc(w, fmt, 2);
    *out = &newdepth;
    ++depth_created;
    return fail ? -1 : 0;
}
static ScSlots slots(void)
{
    ScSlots s = {&texture, &depth, &surface, &published};
    return s;
}
static void init(unsigned size, unsigned fmt)
{
    target = size;
    format = fmt;
    step = fail_at = null_at = bad_at = stale_at = created = depth_created = committed = old_released = 0;
    maxw = maxh = 4096;
    device = (Obj){devvt, 1, {0}, 0};
    oldtex = (Obj){texvt, 1, make_desc(1024, fmt, 1), &oldsurface};
    oldsurface = (Obj){survt, 2, make_desc(1024, fmt, 1), 0};
    olddepth = (Obj){survt, 1, make_desc(1024, 75, 2), 0};
    newtex = (Obj){texvt, 0, {0}, &newsurface};
    newdepth = (Obj){survt, 0, {0}, 0};
    newsurface = (Obj){survt, 0, {0}, 0};
    texture = published = &oldtex;
    depth = &olddepth;
    surface = &oldsurface;
}
static void check_failure(void)
{
    check_old();
    HOST_CHECK(oldtex.refs == 1 && olddepth.refs == 1 && oldsurface.refs == 2 && !newtex.refs && !newdepth.refs &&
           !newsurface.refs && !committed && !old_released);
}
static void check_success(ScResult r)
{
    HOST_CHECK(r.status == SC_APPLIED && r.size == target && committed && old_released == 3);
    HOST_CHECK(!oldtex.refs && !olddepth.refs && !oldsurface.refs && newtex.refs == 1 && newdepth.refs == 1 &&
           newsurface.refs == 2);
    HOST_CHECK(texture == &newtex && depth == &newdepth && surface == &newsurface && published == &newtex);
}
int main(void)
{
    devvt[7] = (void*)getcaps;
    devvt[23] = (void*)create_texture;
    devvt[29] = (void*)create_depth;
    texvt[2] = survt[2] = (void*)release_obj;
    texvt[17] = (void*)getleveldesc;
    texvt[18] = (void*)getsurface;
    survt[12] = (void*)getdesc;
    unsigned successes = 0, failures = 0;
    for (unsigned size = 2048; size <= 4096; size *= 2)
        for (unsigned fmt = 111; fmt <= 114; fmt += 3)
        {
            init(size, fmt);
            ScResult r = sc_replace_pair(&device, slots(), size);
            check_success(r);
            HOST_CHECK(step == 11);
            ++successes;
            /* Every failing HRESULT, including a driver returning a nonnull owned
           object on failure. Old pair remains complete, new refs all released. */
            for (int i = 1; i <= 11; ++i)
            {
                init(size, fmt);
                fail_at = i;
                r = sc_replace_pair(&device, slots(), size);
                HOST_CHECK(r.status != SC_APPLIED);
                check_failure();
                ++failures;
            }
            for (int i = 4; i <= 8; ++i)
            {
                if (i == 5)
                    continue;
                init(size, fmt);
                null_at = i;
                r = sc_replace_pair(&device, slots(), size);
                HOST_CHECK(r.status != SC_APPLIED);
                check_failure();
                ++failures;
            }
            for (int i = 1; i <= 11; ++i)
            {
                if (i == 4 || (i >= 5 && i <= 8))
                    continue;
                init(size, fmt);
                bad_at = i;
                r = sc_replace_pair(&device, slots(), size);
                HOST_CHECK(r.status != SC_APPLIED);
                check_failure();
                ++failures;
            }
            init(size, fmt);
            maxw = size - 1;
            r = sc_replace_pair(&device, slots(), size);
            HOST_CHECK(r.status == SC_CAPS && r.size == 1024 && !created);
            check_failure();
            ++failures;
            init(size, fmt);
            maxh = size - 1;
            r = sc_replace_pair(&device, slots(), size);
            HOST_CHECK(r.status == SC_CAPS && !created);
            check_failure();
            ++failures;
            init(size, fmt);
            stale_at = 11;
            r = sc_replace_pair(&device, slots(), size);
            HOST_CHECK(r.status == SC_STALE && r.size == 0 && !published && !newtex.refs && !newdepth.refs &&
                   !newsurface.refs);
            HOST_CHECK(texture == &oldtex && depth == &olddepth && surface == &oldsurface && oldtex.refs == 1 &&
                   olddepth.refs == 1 && oldsurface.refs == 2);
            ++failures;
        }
    init(1024, 111);
    HOST_CHECK(sc_replace_pair(0, (ScSlots){0}, 1024).status == SC_STOCK && !step);
    check_failure();
    HOST_CHECK(sc_replace_pair(0, (ScSlots){0}, 8192).status == SC_INVALID && !step);
    init(2048, 111);
    published = 0;
    HOST_CHECK(sc_replace_pair(&device, slots(), 2048).status == SC_SOURCE && !step);
    init(2048, 111);
    surface = 0;
    HOST_CHECK(sc_replace_pair(&device, slots(), 2048).status == SC_SOURCE && !step);
    init(2048, 111);
    olddepth.desc.width = 512;
    HOST_CHECK(sc_replace_pair(&device, slots(), 2048).status == SC_SOURCE && !created);
    check_failure();
    init(2048, 21);
    HOST_CHECK(sc_replace_pair(&device, slots(), 2048).status == SC_SOURCE && !created);
    check_failure();
    /* The exact 24 vertices, in native draw order, are validated against
       independently written original coordinates rather than generated by helper. */
    static const float xy[24][2] = {{0, 0},    {1024, 0},    {0, 1},       {1024, 0},    {0, 1},       {1024, 1},
                                    {0, 0},    {1, 0},       {0, 1024},    {1, 0},       {0, 1024},    {1, 1024},
                                    {0, 1023}, {1024, 1023}, {0, 1024},    {1024, 1023}, {0, 1024},    {1024, 1024},
                                    {1023, 0}, {1024, 0},    {1023, 1024}, {1024, 0},    {1023, 1024}, {1024, 1024}};
    ScVertex input[24], output[24], untouched[24];
    for (unsigned i = 0; i < 24; ++i)
        input[i] = (ScVertex){xy[i][0], xy[i][1], -1, 1, 0xffffffff};
    for (unsigned size = 1024; size <= 4096; size *= 2)
    {
        HOST_CHECK(sc_resize_border(input, output, size, 1));
        for (unsigned i = 0; i < 24; ++i)
        {
            float x = xy[i][0], y = xy[i][1];
            HOST_CHECK(output[i].x == (x >= 1023 ? x + size - 1024 : x) &&
                   output[i].y == (y >= 1023 ? y + size - 1024 : y) && output[i].z == -1 && output[i].rhw == 1 &&
                   output[i].color == 0xffffffff);
        }
    }
    memset(output, 0xa5, sizeof(output));
    memcpy(untouched, output, sizeof(output));
    input[15].x = 31;
    HOST_CHECK(!sc_resize_border(input, output, 4096, 1) && !memcmp(output, untouched, sizeof(output)));
    printf("Shadow pair: %u format/size successes, %u injected failures, strict stock no-op, exact 24-vertex one-texel "
           "borders PASS\n",
           successes, failures);
}
