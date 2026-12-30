/* Candidate material mask attached to the actual native texture using COM
 * private data. Diagnostic-only: incomplete writer coverage is not shading
 * eligibility. All operations on the existing graphics/device thread. */
#ifdef HOST_TEST
#define MT_ADDR(p) ((u32)(uintptr_t)(p))
#else
#define MT_ADDR(p) ((u32)(p))
#endif
#ifndef MT_MASK_BUDGET
#define MT_MASK_BUDGET (32u * 1024u * 1024u)
#endif
#define MT_NOTFOUND ((GHR)0x88760866u)
static const u32 mt_mask_guid[4] = {0x37f89526, 0x40b1e67c, 0xb50218a2, 0x8b7431d0};

typedef GHR(WIN* MTPrivateSet)(void*, const void*, const void*, u32, u32);
typedef GHR(WIN* MTPrivateGet)(void*, const void*, void*, u32*);
typedef GHR(WIN* MTPrivateFree)(void*, const void*);
typedef GHR(WIN* MTCreate)(void*, u32, u32, u32, u32, u32, u32, void**, HANDLE*);
typedef GHR(WIN* MTDesc)(void*, u32, GDesc*);
typedef struct
{
    unsigned int epoch, owner, palette, serial, revision, w, h;
    MRLayout layout;
} MTMeta;
typedef struct
{
    MTMeta meta;
    MTScan scan;
    unsigned char* buffer;
    void* locked;
    unsigned int phase;
} MTPending;
static MTPending mt_pending;
static u32 mt_mask_bytes, mt_mask_count, mt_mask_reject, mt_mask_fault;
/* One COM private-data owner holds the mask and metadata atomically. Budget
 * counts attached leases, not driver allocations or transient replay refs.
 * Release may run on another thread; only the device thread publishes. */
typedef struct MTLease MTLease;
typedef struct
{
    GHR(WIN* query)(void*, const void*, void**);
    u32(WIN* add)(void*);
    u32(WIN* release)(void*);
} MTLeaseVT;
struct MTLease
{
    const MTLeaseVT* vt;
    u32 refs, bytes;
    void* mask;
    MTMeta meta;
};
static u32 mt_live_bytes(void)
{
    return __atomic_load_n(&mt_mask_bytes, __ATOMIC_RELAXED);
}
static u32 WIN mt_lease_add(void* p)
{
    MTLease* l = p;
    return __atomic_add_fetch(&l->refs, 1, __ATOMIC_RELAXED);
}
static u32 WIN mt_lease_release(void* p)
{
    MTLease* l = p;
    u32 left = __atomic_sub_fetch(&l->refs, 1, __ATOMIC_ACQ_REL);
    if (!left)
    {
        ms_release(&l->mask);
        __atomic_sub_fetch(&mt_mask_bytes, l->bytes, __ATOMIC_RELAXED);
        HeapFree(GetProcessHeap(), 0, l);
    }
    return left;
}
static GHR WIN mt_lease_query(void* p, const void* iid, void** out)
{
    MTLease* l = p;
    static const unsigned char unknown[16] = {0, 0, 0, 0, 0, 0, 0, 0, 0xc0, 0, 0, 0, 0, 0, 0, 0x46};
    if (!out)
        return (GHR)0x80004003u;
    *out = 0;
    if (!iid || !mg_equal(iid, unknown, 16))
        return (GHR)0x80004002u;
    mt_lease_add(l);
    *out = l;
    return 0;
}
static const MTLeaseVT mt_lease_vt = {mt_lease_query, mt_lease_add, mt_lease_release};
static void mt_pending_drop(void)
{
    if (mt_pending.buffer)
        HeapFree(GetProcessHeap(), 0, mt_pending.buffer);
    mt_pending.buffer = 0;
    mt_pending.locked = 0;
    mt_pending.phase = 0;
}
static void mt_mask_reset(void)
{
    mt_pending_drop(); /* attached leases release with native textures, including across Reset */
}
static int mt_meta_current(const MTMeta* m)
{
    MGEntry* e = mg_find(m->palette);
    unsigned int families;
    return !mt_mask_fault && m->epoch == render_generation && e && e->owner == m->owner && e->serial == m->serial &&
           e->revision == m->revision && m->w && m->h && m->w <= MT_LIMIT_PIXELS / m->h &&
           mr_layout_valid(&m->layout, &families) && families;
}
static int mt_prepare_mask(MTRead read, const MTScan* s)
{
    SKSnapshot snap;
    MGEntry* e;
    unsigned int data = 0, n, i, present;
    unsigned char* b;
    mt_pending_drop();
    if (mt_mask_fault || !s || !s->w || !s->h || s->w > MT_LIMIT_PIXELS / s->h)
        return 0;
    n = s->w * s->h;
    e = mg_sync(read, s->palette, &snap, &data, ~0u);
    if (!e || e->owner != s->collection || snap.tags.entries != 256 || n * 4u != s->bytes || n * 4u > MT_MASK_BUDGET)
        return 0;
    for (i = 0; i < 256 && !mr_family(snap.tags.groups[i]); i++)
    {
    }
    if (i == 256)
        return 0;
    b = (unsigned char*)HeapAlloc(GetProcessHeap(), 0, n * 9u);
    if (!b)
        return 0;
    mt_pending.buffer = b;
    if (!mt_read(read, s->indices, b, n) || !mt_read(read, s->expanded, b + n, n * 4u) ||
        !mr_plan(&snap.tags, 1, b, n, s->w, s->h, &mt_pending.meta.layout) ||
        !mr_layout_valid(&mt_pending.meta.layout, &present) || !present ||
        !mr_pack(&snap.tags, &mt_pending.meta.layout, 1, b, n, snap.rgba, 1024, b + n, n * 4u, s->w, s->h, b + n * 5u,
                 n * 4u, s->w * 4u))
        goto fail;
    mt_pending.meta.epoch = render_generation;
    mt_pending.meta.owner = e->owner;
    mt_pending.meta.palette = e->palette;
    mt_pending.meta.serial = e->serial;
    mt_pending.meta.revision = e->revision;
    mt_pending.meta.w = s->w;
    mt_pending.meta.h = s->h;
    mg_copy(&mt_pending.scan, s, sizeof *s);
    mt_pending.phase = 1;
    return 1;
fail:
    mt_pending_drop();
    return 0;
}
/* Remove the single atomic publication. Unexpected COM failure latches
 * diagnostics off; never return a stale mask after failed invalidation. */
static int mt_private_remove(void* t, const u32* guid)
{
    GHR h = GM(t, 6, MTPrivateFree)(t, guid);
    return h >= 0 || h == MT_NOTFOUND;
}
static int mt_mask_invalidate(void* t)
{
    if (!mt_private_remove(t, mt_mask_guid))
    {
        mt_mask_fault = 1;
        return 0;
    }
    return 1;
}
static int mt_mask_lock(void* t, u32 level, const void* rect, u32 flags, GHR hr, const MTLocked* lock)
{
    GDesc d;
    if (hr >= 0 && !mt_mask_invalidate(t))
    {
        mt_pending_drop();
        return 0;
    }
    if (hr < 0 || mt_pending.phase != 1 || MT_ADDR(t) != mt_pending.scan.texture || level || rect || flags || !lock ||
        !lock->bits || lock->pitch != (int)(4u * mt_pending.scan.w) || !mt_meta_current(&mt_pending.meta) ||
        !gu_owner(t, render_device) || GM(t, 17, MTDesc)(t, 0, &d) < 0 || d.type != 1 ||
        (d.format != 21 && d.format != 22) || d.usage & 3u || d.ms || d.w != mt_pending.scan.w ||
        d.h != mt_pending.scan.h)
    {
        mt_pending_drop();
        return 0;
    }
    mt_pending.locked = lock->bits;
    mt_pending.phase = 2;
    return 1;
}
/* Compare CPU source, never read from the write-only native lock mapping. */
static int mt_mask_copy(MTRead read, const void* dest, const void* source, unsigned int bytes)
{
    unsigned int n = mt_pending.scan.bytes / 4u, i, take;
    if (mt_pending.phase != 2)
        return 0;
    if (dest != mt_pending.locked || MT_ADDR(source) != mt_pending.scan.expanded || bytes != n * 4u ||
        !mt_meta_current(&mt_pending.meta))
        goto fail;
    for (i = 0; i < bytes; i += take)
    {
        take = bytes - i;
        if (take > n)
            take = n;
        if (!mt_read(read, mt_pending.scan.expanded + i, mt_pending.buffer, take) ||
            !mg_equal(mt_pending.buffer, mt_pending.buffer + n + i, take))
            goto fail;
    }
    mt_pending.phase = 3;
    return 1;
fail:
    mt_pending_drop();
    return 0;
}
static int mt_mask_publish(void* t, u32 level, GHR hr)
{
    void* mask = 0;
    MTLease* lease = 0;
    GDesc d;
    MTLocked lock;
    GHR h;
    int locked = 0, ok = 0;
    unsigned int n = mt_pending.scan.bytes / 4u, y, x;
    if (hr < 0 || level || mt_pending.phase != 3 || MT_ADDR(t) != mt_pending.scan.texture ||
        !mt_meta_current(&mt_pending.meta) || n * 4u > MT_MASK_BUDGET - mt_live_bytes())
        goto end;
    h = GM(render_device, 23, MTCreate)(render_device, mt_pending.meta.w, mt_pending.meta.h, 1, 0, 21, 1, &mask, 0);
    if (h < 0 || !mask || !gu_owner(mask, render_device) || GM(mask, 17, MTDesc)(mask, 0, &d) < 0 || d.type != 1 ||
        d.format != 21 || d.pool != 1 || d.usage || d.ms || d.w != mt_pending.meta.w || d.h != mt_pending.meta.h ||
        GM(mask, 13, GU0)(mask) != 1)
        goto end;
    h = GM(mask, 19, MTLock)(mask, 0, &lock, 0, 0);
    if (h < 0)
        goto end;
    locked = 1;
    if (!lock.bits || lock.pitch < (int)(4u * d.w) || lock.pitch > 65536)
        goto end;
    for (y = 0; y < d.h; y++)
        for (x = 0; x < d.w * 4u; x++)
            ((volatile unsigned char*)lock.bits)[y * (unsigned int)lock.pitch + x] =
                mt_pending.buffer[n * 5u + y * d.w * 4u + x];
    h = GM(mask, 20, MTUnlock)(mask, 0);
    locked = 0;
    if (h < 0)
        goto end;
    lease = (MTLease*)HeapAlloc(GetProcessHeap(), 0, sizeof *lease);
    if (!lease)
        goto end;
    lease->vt = &mt_lease_vt;
    lease->refs = 1;
    lease->bytes = n * 4u;
    lease->mask = mask;
    mask = 0;
    mg_copy(&lease->meta, &mt_pending.meta, sizeof lease->meta);
    __atomic_add_fetch(&mt_mask_bytes, lease->bytes, __ATOMIC_RELAXED);
    /* D3DSPD_IUNKNOWN: pass interface pointer, not pointer-to-pointer. */
    if (GM(t, 4, MTPrivateSet)(t, mt_mask_guid, lease, sizeof(void*), 1) < 0)
        goto end;
    mt_mask_count++;
    ok = 1;
end:
    if (locked)
        GM(mask, 20, MTUnlock)(mask, 0);
    ms_release(&mask);
    if (lease)
        mt_lease_release(lease);
    if (!ok && mt_pending.phase)
        mt_mask_reject++;
    mt_pending_drop();
    return ok;
}
/* GetPrivateData AddRefs the lease. The native source is never retained.
 * The returned texture reference remains valid after lease removal. */
static int mt_mask_get(void* t, void** mask, MTMeta* m)
{
    u32 n = sizeof(void*);
    MTLease* l = 0;
    void* p;
    int ok = 0;
    if (mt_mask_fault || !t || !mask || !m)
        return 0;
    if (GM(t, 5, MTPrivateGet)(t, mt_mask_guid, &l, &n) < 0)
        return 0;
    if (!l)
        return 0;
    if (n != sizeof(void*) || l->vt != &mt_lease_vt || !mt_meta_current(&l->meta))
        goto end;
    p = l->mask;
    if (!p)
        goto end;
    /* Creation validated format/owner/dimensions; immutable lease and epoch
     * prove they cannot change. Avoid redundant GetDevice/GetLevelDesc. */
    GM(p, 1, GU0)(p);
    *mask = p;
    mg_copy(m, &l->meta, sizeof *m);
    ok = 1;
end:
    GM(l, 2, GU0)(l);
    return ok;
}
