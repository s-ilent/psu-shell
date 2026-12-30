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
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t u32;
typedef int32_t GHR;
typedef void* HANDLE;
#define WIN
#define HOST_TEST 1
#define MT_MASK_BUDGET 128u
#define GM(o, i, T) ((T)(*(void***)(o))[i])
typedef u32 (*GU0)(void*);
typedef struct
{
    u32 format, type, usage, pool, ms, quality, w, h;
} GDesc;
typedef struct
{
    int pitch;
    void* bits;
} MTLocked;
typedef GHR (*MTLock)(void*, u32, MTLocked*, const void*, u32);
typedef GHR (*MTUnlock)(void*, u32);
static void* render_device;
static u32 render_generation = 1;
static unsigned allocs, fail_alloc;
static void* GetProcessHeap(void)
{
    return 0;
}
static void* HeapAlloc(void* h, u32 f, u32 n)
{
    (void)h;
    (void)f;
    if (fail_alloc)
        return 0;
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
static void ms_release(void** p)
{
    if (*p)
    {
        GM(*p, 2, GU0)(*p);
        *p = 0;
    }
}
static int gu_owner(void*, void*);
#include "material_probe_core.inc"
#include "skin_mask_core.inc"
#include "skin_palette_write.inc"
#include "material_ranges.inc"
#include "material_generation.inc"
#include "material_sidecar.inc"
typedef struct Obj
{
    void** vt;
    GDesc desc;
    unsigned refs, locked;
    void* lease;
    unsigned char pixels[128];
} Obj;
static void *vt[24], *dvt[24];
static Obj source, device, masks[256];
static unsigned created, fail_create, fail_lock, fail_unlock, fail_set, fail_free;
static u32 add(void* v)
{
    return ++((Obj*)v)->refs;
}
static u32 release(void* v)
{
    Obj* o = v;
    HOST_CHECK(o->refs);
    if (!--o->refs && o->lease)
    {
        ms_release(&o->lease);
    }
    return o->refs;
}
static int gu_owner(void* v, void* d)
{
    return v && d == &device;
}
static GHR getdesc(void* v, u32 level, GDesc* d)
{
    HOST_CHECK(!level);
    *d = ((Obj*)v)->desc;
    return 0;
}
static u32 levels(void* v)
{
    (void)v;
    return 1;
}
static GHR lock(void* v, u32 l, MTLocked* out, const void* r, u32 f)
{
    Obj* o = v;
    HOST_CHECK(!l && !r && !f && !o->locked);
    if (fail_lock)
        return -1;
    o->locked = 1;
    out->bits = o->pixels;
    out->pitch = 20;
    return 0;
}
static GHR unlock(void* v, u32 l)
{
    Obj* o = v;
    HOST_CHECK(!l && o->locked);
    o->locked = 0;
    return fail_unlock ? -1 : 0;
}
static GHR create(void* d, u32 w, u32 h, u32 l, u32 use, u32 fmt, u32 pool, void** out, HANDLE* share)
{
    HOST_CHECK(d == &device && w == 4 && h == 4 && l == 1 && !use && fmt == 21 && pool == 1 && !share);
    if (fail_create)
        return -1;
    HOST_CHECK(created < 256);
    Obj* o = &masks[created++];
    *o = (Obj){.vt = vt, .desc = {21, 1, 0, 1, 0, 0, w, h}, .refs = 1};
    memset(o->pixels, 0x39, sizeof o->pixels);
    *out = o;
    return 0;
}
static GHR set(void* v, const void* g, const void* data, u32 n, u32 flags)
{
    Obj* o = v;
    HOST_CHECK(!memcmp(g, mt_mask_guid, 16) && flags == 1 && n == sizeof(void*) && !o->lease);
    if (fail_set)
        return -1;
    o->lease = (void*)data;
    GM(o->lease, 1, GU0)(o->lease);
    return 0;
}
static GHR get(void* v, const void* g, void* out, u32* n)
{
    Obj* o = v;
    HOST_CHECK(!memcmp(g, mt_mask_guid, 16));
    if (!o->lease)
        return MT_NOTFOUND;
    HOST_CHECK(*n == sizeof(void*));
    *(void**)out = o->lease;
    GM(o->lease, 1, GU0)(o->lease);
    return 0;
}
static GHR rem(void* v, const void* g)
{
    Obj* o = v;
    HOST_CHECK(!memcmp(g, mt_mask_guid, 16));
    if (fail_free)
        return -1;
    if (!o->lease)
        return MT_NOTFOUND;
    ms_release(&o->lease);
    return 0;
}
#define BASE 0x10000u
static unsigned char mem[8192];
static int readmem(unsigned int a, void* out, unsigned int n)
{
    if (a < BASE || a - BASE > sizeof mem || n > sizeof mem - (a - BASE))
        return 0;
    memcpy(out, mem + (a - BASE), n);
    return 1;
}
static void put(unsigned off, unsigned v)
{
    memcpy(mem + off, &v, 4);
}
static MTScan s;
static MTLocked native_lock = {16, (void*)(uintptr_t)0x30000};
static void setup(void)
{
    unsigned i, j;
    mg_reset();
    mt_mask_reset();
    HOST_CHECK(!allocs && !mt_live_bytes());
    mt_mask_count = mt_mask_reject = mt_mask_fault = 0;
    render_device = &device;
    vt[1] = add;
    vt[2] = release;
    vt[4] = set;
    vt[5] = get;
    vt[6] = rem;
    vt[13] = levels;
    vt[17] = getdesc;
    vt[19] = lock;
    vt[20] = unlock;
    dvt[23] = create;
    device.vt = dvt;
    source = (Obj){.vt = vt, .desc = {21, 1, 0, 1, 0, 0, 4, 4}, .refs = 1};
    put(0, BASE + 64);
    put(4, 1);
    put(8, 0);
    put(80, BASE + 112);
    put(112, 0x20000);
    put(116, 4);
    put(120, 256);
    put(124, BASE + 1024);
    for (i = 0; i < 256; i++)
        for (j = 0; j < 4; j++)
            mem[1024 + 4 * i + j] = (unsigned char)(i * 7 + j * 3);
    for (i = 0; i < 16; i++)
    {
        mem[4096 + i] = (unsigned char)i;
        memcpy(mem + 5120 + 4 * i, mem + 1024 + 4 * i, 4);
    }
    HOST_CHECK(mg_register(readmem, BASE) == 1);
    for (i = 1; i <= 9; i++)
        mg_find(BASE + 112)->value.tags.groups[i] = (unsigned short)mr_groups[i - 1];
    s = (MTScan){.collection = BASE,
                 .palette = BASE + 112,
                 .indices = BASE + 4096,
                 .expanded = BASE + 5120,
                 .texture = MT_ADDR(&source),
                 .w = 4,
                 .h = 4,
                 .bytes = 64};
}
static void prepare(void)
{
    HOST_CHECK(mt_prepare_mask(readmem, &s));
    HOST_CHECK(mt_mask_lock(&source, 0, 0, 0, 0, &native_lock));
    HOST_CHECK(mt_mask_copy(readmem, native_lock.bits, (void*)(uintptr_t)s.expanded, s.bytes));
}
int main(void)
{
    void* m = 0;
    MTMeta meta;
    unsigned i, j;
    setup();
    prepare();
    HOST_CHECK(mt_mask_publish(&source, 0, 0) && allocs == 1 && source.lease && mt_live_bytes() == 64);
    HOST_CHECK(mt_mask_get(&source, &m, &meta) && m == ((MTLease*)source.lease)->mask);
    Obj* o = m;
    HOST_CHECK(o->refs == 2);
    for (i = 0; i < 16; i++)
        for (j = 0; j < 4; j++)
        {
            static const unsigned phys[] = {2, 1, 0, 3};
            unsigned c;
            for (c = 0; c < meta.layout.count[j]; c++)
                HOST_CHECK(mr_weight(o->pixels[(i / 4) * 20 + (i % 4) * 4 + phys[j]], meta.layout.count[j], c + 1) ==
                       (i == meta.layout.family[j][c] ? 1.f : 0.f));
        }
    for (i = 0; i < 4; i++)
        for (j = 16; j < 20; j++)
            HOST_CHECK(o->pixels[i * 20 + j] == 0x39);
    ms_release(&m);
    HOST_CHECK(o->refs == 1);
    ++mg_find(BASE + 112)->revision;
    HOST_CHECK(!mt_mask_get(&source, &m, &meta));
    prepare();
    HOST_CHECK(o->refs == 0);
    HOST_CHECK(mt_mask_publish(&source, 0, 0));
    ++render_generation;
    HOST_CHECK(!mt_mask_get(&source, &m, &meta));
    prepare();
    HOST_CHECK(mt_mask_publish(&source, 0, 0));
    mg_drop(BASE);
    HOST_CHECK(!mt_mask_get(&source, &m, &meta));
    HOST_CHECK(mt_mask_invalidate(&source) && !source.lease);
    HOST_CHECK(!allocs);
    setup();
    for (i = 0; i < 64; i++)
    {
        HOST_CHECK(mt_prepare_mask(readmem, &s));
        HOST_CHECK(mt_mask_lock(&source, 0, 0, 0, 0, &native_lock));
        mem[5120 + i] ^= 1;
        HOST_CHECK(!mt_mask_copy(readmem, native_lock.bits, (void*)(uintptr_t)s.expanded, s.bytes));
        mem[5120 + i] ^= 1;
        HOST_CHECK(!mt_mask_publish(&source, 0, 0) && !source.lease && !allocs);
    }
    HOST_CHECK(mt_prepare_mask(readmem, &s));
    HOST_CHECK(!mt_mask_lock(&source, 0, 0, 0, -1, &native_lock) && !allocs);
    native_lock.pitch = 20;
    HOST_CHECK(mt_prepare_mask(readmem, &s));
    HOST_CHECK(!mt_mask_lock(&source, 0, 0, 0, 0, &native_lock) && !allocs);
    native_lock.pitch = 16;
    prepare();
    HOST_CHECK(!mt_mask_publish(&source, 0, -1) && !source.lease && !allocs);
    fail_create = 1;
    prepare();
    HOST_CHECK(!mt_mask_publish(&source, 0, 0) && !source.lease && !allocs);
    fail_create = 0;
    fail_lock = 1;
    prepare();
    HOST_CHECK(!mt_mask_publish(&source, 0, 0) && !source.lease && !allocs);
    fail_lock = 0;
    fail_unlock = 1;
    prepare();
    HOST_CHECK(!mt_mask_publish(&source, 0, 0) && !source.lease && !allocs);
    fail_unlock = 0;
    fail_set = 1;
    prepare();
    HOST_CHECK(!mt_mask_publish(&source, 0, 0) && !source.lease && !allocs);
    fail_set = 0;
    prepare();
    HOST_CHECK(mt_mask_publish(&source, 0, 0));
    fail_free = 1;
    HOST_CHECK(mt_prepare_mask(readmem, &s));
    HOST_CHECK(!mt_mask_lock(&source, 0, 0, 0, 0, &native_lock) && mt_mask_fault && allocs == 1);
    HOST_CHECK(!mt_mask_get(&source, &m, &meta));
    fail_free = 0;
    HOST_CHECK(mt_mask_invalidate(&source));
    for (i = 0; i < created; i++)
        HOST_CHECK(!masks[i].refs && !masks[i].locked);
    HOST_CHECK(!allocs && !mt_live_bytes());
    setup();
    for (i = 0; i < 100; i++)
    {
        prepare();
        HOST_CHECK(mt_mask_publish(&source, 0, 0) && mt_live_bytes() == 64 && allocs == 1);
    }
    /* A retained draw reference survives native texture destruction. */
    HOST_CHECK(mt_mask_get(&source, &m, &meta));
    o = m;
    HOST_CHECK(o->refs == 2);
    HOST_CHECK(!release(&source) && !mt_live_bytes() && !allocs && o->refs == 1);
    ms_release(&m);
    HOST_CHECK(!o->refs);
    setup();
    prepare();
    HOST_CHECK(mt_mask_publish(&source, 0, 0));
    Obj other = {.vt = vt, .desc = {21, 1, 0, 1, 0, 0, 4, 4}, .refs = 1}, third = other;
    s.texture = MT_ADDR(&other);
    HOST_CHECK(mt_prepare_mask(readmem, &s));
    HOST_CHECK(mt_mask_lock(&other, 0, 0, 0, 0, &native_lock));
    HOST_CHECK(mt_mask_copy(readmem, native_lock.bits, (void*)(uintptr_t)s.expanded, s.bytes));
    HOST_CHECK(mt_mask_publish(&other, 0, 0) && mt_live_bytes() == 128);
    s.texture = MT_ADDR(&third);
    HOST_CHECK(mt_prepare_mask(readmem, &s));
    HOST_CHECK(mt_mask_lock(&third, 0, 0, 0, 0, &native_lock));
    HOST_CHECK(mt_mask_copy(readmem, native_lock.bits, (void*)(uintptr_t)s.expanded, s.bytes));
    HOST_CHECK(!mt_mask_publish(&third, 0, 0) && mt_live_bytes() == 128 && !third.lease);
    /* Replacing an existing lease at the full budget must succeed. */
    s.texture = MT_ADDR(&source);
    prepare();
    HOST_CHECK(mt_live_bytes() == 64);
    HOST_CHECK(mt_mask_publish(&source, 0, 0) && mt_live_bytes() == 128);
    HOST_CHECK(!release(&other) && mt_live_bytes() == 64);
    HOST_CHECK(!release(&source) && !mt_live_bytes() && !allocs);
    s.texture = MT_ADDR(&third);
    HOST_CHECK(mt_prepare_mask(readmem, &s));
    HOST_CHECK(mt_mask_lock(&third, 0, 0, 0, 0, &native_lock));
    HOST_CHECK(mt_mask_copy(readmem, native_lock.bits, (void*)(uintptr_t)s.expanded, s.bytes));
    HOST_CHECK(mt_mask_publish(&third, 0, 0) && mt_live_bytes() == 64);
    {
        MTLease* l = third.lease;
        void* q = 0;
        const unsigned char iid[16] = {0, 0, 0, 0, 0, 0, 0, 0, 0xc0, 0, 0, 0, 0, 0, 0, 0x46}, bad[16] = {0};
        HOST_CHECK(l->vt->query(l, iid, &q) == 0 && q == l && l->refs == 2);
        HOST_CHECK(l->vt->query(l, bad, &q) < 0 && !q && l->refs == 2);
        HOST_CHECK(!release(&third) && mt_live_bytes() == 64);
        HOST_CHECK(!mt_lease_release(l) && !mt_live_bytes() && !allocs);
    }
    for (i = 0; i < created; i++)
        HOST_CHECK(!masks[i].refs && !masks[i].locked);
    puts("sidecar transaction: 64 corrupt copies, stale revision/epoch/owner, native and sidecar failures, COM "
         "ownership and pitch, 100 budget-recycling uploads, full-budget replacement and IUnknown lifetime PASS");
    return 0;
}
