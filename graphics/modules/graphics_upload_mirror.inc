/* Mirror verified native CPU upload writes, not the GPU's write-only memory.
 * The original Lock, copy instructions and Unlock always execute exactly once.
 * Full native locks retain immutable observed bytes and exact coverage metadata.
 * Partial mirrors never supply an unobserved byte to an admitted draw.
 * A private-data IUnknown reference follows the native resource's lifetime;
 * packets hold their own references to immutable versions. */
#ifdef HOST_TEST
typedef uintptr_t GUAddress;
#else
typedef u32 GUAddress;
#endif
#define GU_MAX_BYTES (16u * 1024u * 1024u)
#define GU_MAX_ACTIVE 8
#define GU_SCRATCH_MAX (64u * 1024u * 1024u)
static const u32 gu_guid[4] = {0x5a1d9e37, 0x4a0d0cb1, 0x83f5a392, 0x24d17960};
static const u32 gu_info_guid[4] = {0x5a1d9e38, 0x4a0d0cb1, 0x83f5a392, 0x24d17960};
static const u32 gu_bits_guid[4] = {0x5a1d9e39, 0x4a0d0cb1, 0x83f5a392, 0x24d17960};
#include "upload_coverage.inc"
#include "upload_mark.inc"
typedef GHR(WIN* GUPrivateSet)(void*, const void*, const void*, u32, u32);
typedef GHR(WIN* GUPrivateGet)(void*, const void*, void*, u32*);
typedef GHR(WIN* GUPrivateFree)(void*, const void*);
typedef struct
{
    void* resource;
    u8 *mapped, *data, *bits;
    RPDesc desc;
    u32 covered, budget, invalid;
} GUUpload;
static GUUpload gu_uploads[GU_MAX_ACTIVE];
static u32 gu_scratch, gu_mirrored, gu_incomplete, gu_failed, gu_fault, gu_partial, gu_coverage_rejects;
typedef struct
{
    void* mirror;
    u8* bits;
    u32 bytes;
} GUCoverCache;
static GUCoverCache gu_cover_cache[2];
static void gu_cover_drop(GUCoverCache* c)
{
    ms_release(&c->mirror);
    if (c->bits)
        HeapFree(GetProcessHeap(), 0, c->bits);
    c->bits = 0;
    c->bytes = 0;
}
static void gu_drop(GUUpload* t)
{
    if (t->data)
        HeapFree(GetProcessHeap(), 0, t->data);
    if (t->bits)
        HeapFree(GetProcessHeap(), 0, t->bits);
    gu_scratch -= t->budget;
    t->resource = 0;
    t->mapped = t->data = t->bits = 0;
    t->covered = t->budget = t->invalid = 0;
}
static void gu_reset(void)
{
    for (u32 i = 0; i < GU_MAX_ACTIVE; i++)
        gu_drop(&gu_uploads[i]);
    for (u32 i = 0; i < 2; i++)
        gu_cover_drop(&gu_cover_cache[i]);
}
static GUUpload* gu_find(void* o)
{
    if (!o)
        return 0;
    for (u32 i = 0; i < GU_MAX_ACTIVE; i++)
        if (gu_uploads[i].resource == o)
            return &gu_uploads[i];
    return 0;
}
static int gu_owner(void* o, void* d)
{
    void* owner = 0;
    int ok = o && GM(o, 3, Gout)(o, &owner) >= 0 && owner == d;
    ms_release(&owner);
    return ok;
}
static int gu_desc(void* o, RPDesc* x)
{
    x->fvf = 0;
    return o && GM(o, 13, Gout)(o, x) >= 0 && (x->type == 6 || x->type == 7) && x->size && x->size <= GU_MAX_BYTES &&
           (x->type == 6 || x->format == 101 || x->format == 102);
}
static GHR WIN gu_lock(void* o, u32 offset, u32 size, void** mapped, u32 flags)
{
    GHR hr = GM(o, 11, RPLock)(o, offset, size, mapped, flags);
    RPDesc desc;
    GUUpload* t = 0;
    u32 bitbytes, budget;
    if (hr < 0 || !render_ready || !render_device || g_multithread || (flags & 0x10))
        return hr;
    /* A write lock invalidates an earlier mirror even if this upload cannot be tracked. */
    if (GM(o, 6, GUPrivateFree)(o, gu_guid) < 0)
    {
        void* prior = 0;
        u32 bytes = sizeof(void*);
        if (GM(o, 5, GUPrivateGet)(o, gu_guid, &prior, &bytes) >= 0)
        {
            ms_release(&prior);
            gu_fault = 1;
        }
    }
    if ((t = gu_find(o)))
        gu_drop(t);
    if (gu_fault || !gu_desc(o, &desc) || !gu_owner(o, render_device))
        return hr;
    if (!mapped || !*mapped || offset || (size && size != desc.size))
        return hr;
    for (u32 i = 0; i < GU_MAX_ACTIVE; i++)
        if (!gu_uploads[i].resource)
        {
            t = &gu_uploads[i];
            break;
        }
    if (!t || t->resource)
        return hr;
    bitbytes = (desc.size + 7) / 8;
    budget = desc.size + bitbytes;
    if (budget > GU_SCRATCH_MAX - gu_scratch)
        return hr;
    t->data = (u8*)HeapAlloc(GetProcessHeap(), 8, desc.size);
    t->bits = (u8*)HeapAlloc(GetProcessHeap(), 8, bitbytes);
    if (!t->data || !t->bits)
    {
        gu_drop(t);
        gu_failed++;
        return hr;
    }
    t->resource = o;
    t->mapped = (u8*)*mapped;
    t->desc = desc;
    t->covered = 0;
    t->budget = budget;
    gu_scratch += budget;
    return hr;
}
static void __cdecl gu_note(void* dest, const void* source, u32 dwords, u32 tail)
{
    u32 bytes;
    if (dwords > 0x3fffffffu || tail > 3)
        return;
    bytes = dwords * 4 + tail;
    if (!bytes)
        return;
    /* Never source bytes from any currently mapped native buffer. */
    for (u32 i = 0; i < GU_MAX_ACTIVE; i++)
    {
        GUUpload* t = &gu_uploads[i];
        if (t->resource)
        {
            GUAddress s = (GUAddress)source, m = (GUAddress)t->mapped;
            if ((s >= m && s - m < t->desc.size) || (m >= s && m - s < bytes))
                return;
        }
    }
    for (u32 i = 0; i < GU_MAX_ACTIVE; i++)
    {
        GUUpload* t = &gu_uploads[i];
        GUAddress d = (GUAddress)dest, m = (GUAddress)t->mapped;
        u32 offset;
        if (!t->resource || t->invalid || d < m || d - m >= t->desc.size)
            continue;
        offset = (u32)(d - m);
        if (bytes > t->desc.size - offset)
        {
            t->invalid = 1;
            gu_failed++;
            return;
        }
        for (u32 j = 0; j < bytes; j++)
            t->data[offset + j] = ((const u8*)source)[j];
        t->covered += gu_mark_span(t->bits, offset, bytes);
        return;
    }
}
static int gu_create_mirror(void* d, GUUpload* t, void** out)
{
    void *mirror = 0, *data = 0;
    GHR h;
    RPDesc got;
    int locked = 0, ok = 0;
    u32 info[2] = {t->desc.size, t->covered};
    if (!d || !t->covered || t->covered > t->desc.size)
        return 0;
    /* Managed immutable mirrors survive classic D3D9 Reset without holding a
       default-pool resource alive. Original resource flags are untouched. */
    h = GM(d, t->desc.type == 6 ? 26 : 27, RPCreateBuffer)(d, t->desc.size, 8u | (t->desc.usage & 0x10u),
                                                           t->desc.type == 6 ? 0 : t->desc.format, 1, &mirror, 0);
    if (h < 0 || !mirror || !gu_desc(mirror, &got) || got.type != t->desc.type || got.size != t->desc.size ||
        got.pool != 1 || (got.usage & 0x200) || (got.type == 7 && got.format != t->desc.format))
        goto end;
    h = GM(mirror, 11, RPLock)(mirror, 0, t->desc.size, &data, 0);
    if (h < 0)
        goto end;
    locked = 1;
    if (!data)
        goto end;
    for (u32 i = 0; i < t->desc.size; i++)
        ((volatile u8*)data)[i] = t->data[i];
    h = GM(mirror, 12, G0)(mirror);
    locked = 0;
    if (h < 0)
        goto end;
    /* Coverage belongs to the immutable mirror version, not its native source.
       Publish neither mirror nor metadata on any private-data failure. */
    if (GM(mirror, 4, GUPrivateSet)(mirror, gu_info_guid, info, sizeof(info), 0) < 0)
        goto end;
    if (t->covered != t->desc.size &&
        GM(mirror, 4, GUPrivateSet)(mirror, gu_bits_guid, t->bits, (t->desc.size + 7) / 8, 0) < 0)
        goto end;
    *out = mirror;
    mirror = 0;
    ok = 1;
end:
    if (locked)
        GM(mirror, 12, G0)(mirror);
    ms_release(&mirror);
    return ok;
}
#include "upload_ticket.inc"
static GHR WIN gu_unlock(void* o)
{
    GUUpload* t = gu_find(o);
    GHR hr = GM(o, 12, G0)(o);
    if (t)
    {
        if (hr >= 0 && !t->invalid && t->covered)
        {
            GUTicket* ticket = gu_ticket_make(render_device, t);
            /* D3DSPD_IUNKNOWN takes the interface pointer, not &pointer. */
            if (!ticket || GM(o, 4, GUPrivateSet)(o, gu_guid, ticket, sizeof(void*), 1) < 0)
                gu_failed++;
            if (ticket)
                gu_ticket_release(ticket);
        }
        else
            gu_incomplete++;
        gu_drop(t);
    }
    return hr;
}
static int gu_mirror(void* d, void* source, u32 type, void** mirror, RPDesc* desc)
{
    RPDesc got;
    u32 size = sizeof(void*);
    void *p = 0, *real = 0;
    GUTicket* t;
    if (gu_fault || !gu_desc(source, desc) || desc->type != type || gu_find(source) || !gu_owner(source, d))
        return 0;
    if (GM(source, 5, GUPrivateGet)(source, gu_guid, &p, &size) < 0 || size != sizeof(void*) || !p ||
        *(const GUTicketVT**)p != &gu_ticket_vt)
        goto fail;
    t = (GUTicket*)p;
    if (t->upload.desc.type != type || t->upload.desc.size != desc->size ||
        (type == 7 && t->upload.desc.format != desc->format))
        goto fail;
    if (!gu_ticket_use(d, t, &real))
        goto fail;
    if (!gu_desc(real, &got) || got.type != type || got.size != desc->size || got.pool != 1 || (got.usage & 0x200) ||
        (type == 7 && got.format != desc->format) || !gu_owner(real, d))
        goto fail;
    *mirror = real;
    ms_release(&p);
    return 1;
fail:
    ms_release(&real);
    ms_release(&p);
    return 0;
}
/* Validate the exact draw range. For partial vertex buffers, only declared
 * stream-0 elements need to be present; unobserved padding remains zero in
 * the private copy. Cache at most one bitmap per buffer type, holding its
 * mirror identity so an address cannot be recycled underneath the cache. */
static int gu_mirror_coverage(void* d, void* m, const RPDesc* desc, u32 offset, u32 bytes, u32 stride, u32 verts)
{
    u32 info[2], size = sizeof(info), need, n = 65, elems[130];
    void* decl = 0;
    int ok = 0;
    GUCoverCache* c;
    if (!m || !desc || (desc->type != 6 && desc->type != 7) || offset > desc->size || bytes > desc->size - offset)
        goto fail;
    if (GM(m, 5, GUPrivateGet)(m, gu_info_guid, info, &size) < 0 || size != sizeof(info) || info[0] != desc->size ||
        !info[1] || info[1] > info[0])
        goto fail;
    if (info[1] == info[0])
        return 1;
    need = (info[0] + 7) / 8;
    c = &gu_cover_cache[desc->type - 6];
    if (c->mirror != m || c->bytes != need)
    {
        gu_cover_drop(c);
        c->bits = (u8*)HeapAlloc(GetProcessHeap(), 0, need);
        if (!c->bits)
            goto fail;
        size = need;
        if (GM(m, 5, GUPrivateGet)(m, gu_bits_guid, c->bits, &size) < 0 || size != need)
        {
            gu_cover_drop(c);
            goto fail;
        }
        GM(m, 1, GU0)(m);
        c->mirror = m;
        c->bytes = need;
    }
    if (gu_covered_span(c->bits, desc->size, offset, bytes))
        return 1;
    if (desc->type != 6 || !stride || !verts || verts != bytes / stride || bytes % stride)
        goto fail;
    if (GM(d, 88, Gout)(d, &decl) >= 0 && decl && GM(decl, 4, Gcode)(decl, 0, &n) >= 0 && n >= 2 && n <= 65 &&
        GM(decl, 4, Gcode)(decl, elems, &n) >= 0 && n >= 2 && n <= 65)
        ok = gu_covered_vertices(c->bits, desc->size, offset, stride, verts, elems, n);
    ms_release(&decl);
    if (ok)
        return 1;
fail:
    gu_coverage_rejects++;
    return 0;
}
#ifndef HOST_TEST
/* Short COM virtual calls require exact instruction-span adapters. Native
   stdcall cleanup remains 20 bytes for Lock, 4 bytes for Unlock. */
__declspec(naked) static void hook_gu_lock_zero(void)
{
    __asm {
    pop edx
    push 0
    push eax
    push edx
    jmp gu_lock
    }
}
__declspec(naked) static void hook_gu_lock_edi(void)
{
    __asm {
    pop edx
    push edi
    push eax
    push edx
    jmp gu_lock
    }
}
__declspec(naked) static void hook_gu_lock_tail(void)
{
    __asm {
    push dword ptr [esp+20]
    push dword ptr [esp+20]
    push dword ptr [esp+20]
    push dword ptr [esp+20]
    push dword ptr [esp+20]
    call gu_lock
    mov eax,dword ptr [edi]
    ret 20
    }
}
__declspec(naked) static void hook_gu_unlock_eax(void)
{
    __asm {
    pop ecx
    push eax
    push ecx
    jmp gu_unlock
    }
}
__declspec(naked) static void hook_gu_unlock_edi(void)
{
    __asm {
    pop ecx
    push edi
    push ecx
    jmp gu_unlock
    }
}
/* The byte-copy tail uses the original EAX, EDX or EBP length. Preserve all
   native registers/flags while mirroring, then execute the exact overwritten
   REP MOVSD / MOV ECX,reg / AND ECX,3 / REP MOVSB sequence. */
#define GU_COPY_WRAPPER(name, reg)                                                                                     \
    __declspec(naked) static void name(void)                                                                           \
    {                                                                                                                  \
        __asm {pushfd}                                                                                                 \
        __asm                                                                                                          \
        {                                                                                                              \
            pushad                                                                                                     \
        }                                                                                                              \
        __asm {mov eax,reg}                                                                                             \
        __asm {and eax, 3} __asm                                                                                       \
        {                                                                                                              \
            push eax                                                                                                   \
        }                                                                                                              \
        __asm {push ecx}                                                                                                \
        __asm                                                                                                          \
        {                                                                                                              \
            push esi                                                                                                   \
        }                                                                                                              \
        __asm {push edi}                                                                                                \
        __asm                                                                                                          \
        {                                                                                                              \
            call gu_note                                                                                               \
        }                                                                                                              \
        __asm {add esp,16}                                                                                              \
        __asm                                                                                                          \
        {                                                                                                              \
            popad                                                                                                      \
        }                                                                                                              \
        __asm {popfd}                                                                                                  \
        __asm                                                                                                          \
        {                                                                                                              \
            rep movsd                                                                                                  \
        }                                                                                                              \
        __asm {mov ecx,reg}                                                                                             \
        __asm {and ecx, 3} __asm                                                                                       \
        {                                                                                                              \
            rep movsb                                                                                                  \
        }                                                                                                              \
        __asm {ret}                                                                                                    \
    }
GU_COPY_WRAPPER(hook_gu_copy_eax, eax)
GU_COPY_WRAPPER(hook_gu_copy_edx, edx)
GU_COPY_WRAPPER(hook_gu_copy_ebp, ebp)
#undef GU_COPY_WRAPPER
#endif
