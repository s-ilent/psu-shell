/* Capture-only native material diagnostics. Native operations run unchanged.
 * Candidate resource-bound masks only; no shading or GPU readback. */
#include "material_probe_core.inc"
#include "skin_mask_core.inc"
#include "skin_palette_write.inc"
#include "material_ranges.inc"
#include "material_generation.inc"
#include "material_scratch.inc"
typedef BOOL(WIN* MTRpm)(HANDLE, const void*, void*, u32, u32*);
typedef u32(WIN* MTTid)(void);
typedef struct
{
    int pitch;
    void* bits;
} MTLocked;
typedef GHR(WIN* MTLock)(void*, u32, MTLocked*, const void*, u32);
typedef GHR(WIN* MTUnlock)(void*, u32);
#include "material_sidecar.inc"
static MTRpm mt_rpm;
static MTTid mt_tid;
static u32 mt_thread, mt_session_events;
static void mt_start(void)
{
    HANDLE k = GetModuleHandleA("kernel32.dll");
    mt_thread = 0;
    mt_mask_reset();
    mg_reset();
    mst_clear();
    if (!mt_prepared || !k)
        return;
    mt_rpm = (MTRpm)GetProcAddress(k, "ReadProcessMemory");
    mt_tid = (MTTid)GetProcAddress(k, "GetCurrentThreadId");
    if (mt_rpm && mt_tid)
        mt_thread = mt_tid();
}
static void mt_stop(void)
{
    mt_thread = 0;
    mt_mask_reset();
    mg_reset();
    mst_clear();
}
static int mt_tracking(void)
{
    return mt_thread && mt_tid && mt_tid() == mt_thread && render_ready && render_device && !g_multithread &&
           mt_prepared;
}
static int mt_gate(void)
{
    if (!g_limit || !mt_tracking())
        return 0;
    if (g_capture_active)
        return g_trace();
    if (mt_session_events >= 512)
        return 0;
    ++mt_session_events;
    return 1;
}
static int mt_native_read(unsigned int a, void* out, unsigned int n)
{
    u32 got = 0;
    return mt_rpm && mt_rpm(GetCurrentProcess(), (const void*)(u32)a, out, n, &got) && got == n;
}
static void __cdecl mt_note_expand(u32 collection, u32 index)
{
    u32 saved = GetLastError();
    MTScan s;
    unsigned int counts[10], serial, i, log, owned = 0;
    char b[800], *p;
    if (!mt_tracking())
        goto end;
    mst_clear();
    mt_pending_drop();
    log = mt_gate();
    for (i = 0; i < MG_MAX; i++)
        if (mg_entries[i].serial && mg_entries[i].owner == collection)
        {
            owned = 1;
            break;
        }
    if (!log && (!owned || mt_mask_fault))
        goto end;
    if (!(log ? mt_scan(mt_native_read, collection, index, &s) : mt_describe(mt_native_read, collection, index, &s)))
    {
        if (!log)
            goto end;
        p = g_hex(put(b, "material expand unsupported"), " collection=", collection);
        g_emit(b, g_num(p, " slot=", index));
        goto end;
    }
    mt_prepare_mask(mt_native_read, &s);
    if (!log)
        goto end;
    p = g_hex(put(b, "material expand"), " collection=", s.collection);
    p = g_num(p, " slot=", s.index);
    p = g_hex(p, " palette=", s.palette);
    p = g_hex(p, " texture=", s.texture);
    p = g_num(p, " w=", s.w);
    p = g_num(p, " h=", s.h);
    p = g_num(p, " bytes=", s.bytes);
    p = g_num(p, " indices_used=", s.unique);
    p = g_hex(p, " index_hash=", s.index_hash);
    p = g_hex(p, " palette_hash=", s.palette_hash);
    p = g_hex(p, " rgba_hash=", s.expanded_hash);
    p = g_num(p, " generation=", render_generation);
    if (mg_histogram(mt_native_read, &s, counts, &serial))
    {
        p = g_num(p, " palette_serial=", serial);
        for (u32 i = 0; i < 10; i++)
        {
            p = g_num(p, " family=", i);
            p = g_num(p, " texels=", counts[i]);
        }
    }
    g_emit(b, p);
end:
    SetLastError(saved);
}
static unsigned int mt_bank_slot(unsigned int palette)
{
    unsigned int manager, bank, slots[78], i;
    if (!mt_word(mt_native_read, 0xd5dea4u, &manager) || manager > 0xffffffe3u ||
        !mt_word(mt_native_read, manager + 0x1c, &bank) || !mt_read(mt_native_read, bank, slots, sizeof slots))
        return 0xffffffffu;
    for (i = 0; i < 78; i++)
        if (palette && slots[i] == palette)
            return i;
    return 0xffffffffu;
}
/* Saved GPRs/flags followed by context slot, return and original arguments. */
static MGWrite* __cdecl mt_writer_begin(u32 kind, const u32* r)
{
    u32 saved = GetLastError(), dst, src, start, offset, count, n = 0, site, frame;
    MGWrite* w = 0;
    char b[400], *p;
    if (!mt_tracking())
        goto end;
    dst = r[7];
    src = r[kind == 1 ? 6 : 5];
    start = r[11];
    offset = r[12];
    count = kind == 2 ? 0 : r[13];
    if (kind == 2)
    {
        dst = r[5];
        src = r[6];
        count = r[7];
    }
    if (kind == 3)
    {
        dst = r[4];
        src = r[11];
        start = r[12];
        count = r[13];
        offset = 0;
        n = r[7];
    }
    site = r[10] - 5;
    frame = r[3];
    /* Inner blend wrapper reserves 24 bytes and passes 12 bytes; its caller return is r[20]. */
    if (kind == 3 && site == 0x5cccf1u)
        site = r[20] - 5;
    if (site == 0x540715u || site == 0x540789u)
        frame -= 4;
    w = mst_begin(mt_native_read, site, frame, kind, dst, src, start, offset, count, n, mt_bank_slot);
    if (mt_gate())
    {
        p = g_hex(put(b, "material writer attempt"), " site=", site);
        p = g_num(p, " kind=", kind);
        p = g_hex(p, " dst=", dst);
        p = g_hex(p, " src=", src);
        p = g_num(p, " dst_start=", start);
        p = g_num(p, " src_start=", offset);
        p = g_num(p, " count=", count);
        g_emit(b, g_num(p, " audit=", w != 0));
    }
end:
    SetLastError(saved);
    return w;
}
static void __cdecl mt_writer_end(MGWrite* w)
{
    u32 saved = GetLastError();
    unsigned int groups = 0, ok;
    char b[240], *p;
    if (w && w->active)
    {
        if (!mt_tracking())
        {
            mg_invalidate(w->palette);
            mst_clear();
            w->active = 0;
            goto end;
        }
        ok = mst_finish(mt_native_read, w, &groups);
        if (mt_gate())
        {
            p = g_hex(put(b, "material writer result"), " palette=", w->palette);
            p = g_num(p, " serial=", w->serial);
            p = g_hex(p, " groups=", groups);
            g_emit(b, g_num(p, " verified=", ok));
        }
    }
end:
    SetLastError(saved);
}
static void __cdecl mt_collection_new(u32 owner)
{
    u32 saved = GetLastError();
    char b[180], *p;
    unsigned int n;
    if (owner && mt_tracking())
    {
        mst_clear();
        n = mg_register(mt_native_read, owner);
        if (mt_gate())
        {
            p = g_hex(put(b, "material collection new"), " collection=", owner);
            g_emit(b, g_num(p, " palettes=", n));
        }
    }
    SetLastError(saved);
}
static void __cdecl mt_collection_drop(u32 owner)
{
    u32 saved = GetLastError();
    if (mt_tracking())
    {
        mst_clear();
        mg_drop(owner);
        if (mt_gate())
        {
            char b[120];
            g_emit(b, g_hex(put(b, "material collection drop"), " collection=", owner));
        }
    }
    SetLastError(saved);
}
static GHR WIN mt_lock(void* t, u32 level, MTLocked* out, const void* rect, u32 flags)
{
#ifdef FW_TEXTURE_BEFORE_WRITE
    FW_TEXTURE_BEFORE_WRITE(t,flags);
#endif
    GHR hr = GM(t, 19, MTLock)(t, level, out, rect, flags);
    u32 saved = GetLastError();
    char b[400], *p;
    GDesc d;
    MTLocked lock;
    if (mt_tracking())
    {
        int valid = hr >= 0 && mt_read(mt_native_read, (u32)out, &lock, sizeof lock);
        mt_mask_lock(t, level, rect, flags, hr, valid ? &lock : 0);
    }
    if (mt_gate())
    {
        p = g_hex(put(b, "material lock"), " texture=", (u32)t);
        p = g_hex(p, " hr=", (u32)hr);
        p = g_num(p, " level=", level);
        if (hr >= 0 && !level && !rect && !flags && mt_read(mt_native_read, (u32)out, &lock, sizeof lock) &&
            gu_owner(t, render_device) && GM(t, 17, GHR(WIN*)(void*, u32, GDesc*))(t, 0, &d) >= 0)
        {
            p = g_num(p, " pitch=", (u32)lock.pitch);
            p = g_num(p, " format=", d.format);
            p = g_num(p, " pool=", d.pool);
            p = g_num(p, " w=", d.w);
            p = g_num(p, " h=", d.h);
            p = g_num(p, " levels=", GM(t, 13, GU0)(t));
        }
        g_emit(b, p);
    }
    SetLastError(saved);
    return hr;
}
static GHR WIN mt_unlock(void* t, u32 level)
{
    GHR hr = GM(t, 20, MTUnlock)(t, level);
    u32 saved = GetLastError();
    char b[300], *p;
    int published = 0;
    if (mt_tracking())
        published = mt_mask_publish(t, level, hr);
#ifdef FW_TEXTURE_PUBLISH
    if(published) FW_TEXTURE_PUBLISH(t);
#endif
    if (mt_gate())
    {
        p = g_hex(put(b, "material unlock"), " texture=", (u32)t);
        p = g_num(p, " level=", level);
        p = g_hex(p, " hr=", (u32)hr);
        p = g_num(p, " mask_published=", published);
        p = g_num(p, " masks_total=", mt_mask_count);
        p = g_num(p, " mask_bytes=", mt_live_bytes());
        p = g_num(p, " mask_reject=", mt_mask_reject);
        g_emit(b, g_num(p, " mask_fault=", mt_mask_fault));
    }
    SetLastError(saved);
    return hr;
}
static u32 mt_expand_target = 0x5cc8d0u, mt_copy_target = 0x5cca00u, mt_resource_target = 0x5cca50u,
           mt_high_target = 0x5ccaa0u, mt_blend_target = 0x5ccbb0u;
static __declspec(naked) void hook_mt_expand(void)
{
    __asm {
    call dword ptr [mt_expand_target]
    pushfd
    pushad
    push edi
    push esi
    call mt_note_expand
    add esp,8
    popad
    popfd
    ret
    }
}
/* Duplicate stack args for original callee; preserve its final registers and
 * flags, then discard context and original args with the original RET size. */
#define MT_PRE(kind)                                                                                                   \
    __asm {push 0}                                                                                                      \
    __asm                                                                                                              \
    {                                                                                                                  \
        pushfd                                                                                                         \
    }                                                                                                                  \
    __asm {pushad}                                                                                                     \
    __asm                                                                                                              \
    {                                                                                                                  \
        push esp                                                                                                       \
    }                                                                                                                  \
    __asm {push kind}                                                                                                   \
    __asm                                                                                                              \
    {                                                                                                                  \
        call mt_writer_begin                                                                                           \
    }                                                                                                                  \
    __asm {add esp,8}                                                                                                   \
    __asm                                                                                                              \
    {                                                                                                                  \
        mov[esp + 36], eax                                                                                             \
    }                                                                                                                  \
    __asm {popad}                                                                                                      \
    __asm                                                                                                              \
    {                                                                                                                  \
        popfd                                                                                                          \
    }
#define MT_POST                                                                                                        \
    __asm {pushfd}                                                                                                     \
    __asm                                                                                                              \
    {                                                                                                                  \
        pushad                                                                                                         \
    }                                                                                                                  \
    __asm {push dword ptr [esp+36]}                                                                                       \
    __asm                                                                                                              \
    {                                                                                                                  \
        call mt_writer_end                                                                                             \
    }                                                                                                                  \
    __asm {add esp,4}                                                                                                   \
    __asm                                                                                                              \
    {                                                                                                                  \
        popad                                                                                                          \
    }                                                                                                                  \
    __asm {popfd}                                                                                                      \
    __asm                                                                                                              \
    {                                                                                                                  \
        lea esp, [esp + 4]                                                                                             \
    }
#define MT_WRITER3(name, kind, target)                                                                                 \
    static __declspec(naked) void name(void)                                                                           \
    {                                                                                                                  \
        MT_PRE(kind) __asm                                                                                             \
        {                                                                                                              \
            push dword ptr[esp + 16]                                                                                   \
        }                                                                                                              \
        __asm {push dword ptr [esp+16]}                                                                                   \
        __asm                                                                                                          \
        {                                                                                                              \
            push dword ptr[esp + 16]                                                                                   \
        }                                                                                                              \
        __asm {call dword ptr [target]}                                                                                   \
        MT_POST __asm {ret 12}                                                                                         \
    }
MT_WRITER3(hook_mt_copy, 0, mt_copy_target)
MT_WRITER3(hook_mt_resource, 1, mt_resource_target)
MT_WRITER3(hook_mt_blend, 3, mt_blend_target)
static __declspec(naked) void hook_mt_high(void)
{
    MT_PRE(2) __asm
    {
        push dword ptr[esp + 12]
    }
    __asm {push dword ptr [esp+12]}
    __asm {call dword ptr[mt_high_target]} MT_POST __asm {ret 8}
}
#undef MT_PRE
#undef MT_POST
#undef MT_WRITER3
static u32 mt_create_target = 0x5cc1b0u, mt_destroy_target = 0x5cc580u;
static __declspec(naked) void hook_mt_collection_new(void)
{
    __asm {
    push dword ptr [esp+12]
    push dword ptr [esp+12]
    push dword ptr [esp+12]
    call dword ptr [mt_create_target]
    lea esp,[esp+12]
    pushfd
    pushad
    push eax
    call mt_collection_new
    add esp,4
    popad
    popfd
    ret
    }
}
static __declspec(naked) void hook_mt_collection_drop(void)
{
    __asm {
    pushfd
    pushad
    push ebx
    call mt_collection_drop
    add esp,4
    popad
    popfd
    jmp dword ptr [mt_destroy_target]
    }
}
static __declspec(naked) void hook_mt_lock(void)
{
    __asm {pop edx}
    __asm {push 0} __asm
    {
        push eax
    }
    __asm {push edx}
    __asm
    {
        jmp mt_lock
    }
}
static __declspec(naked) void hook_mt_unlock(void)
{
    __asm {pop edx}
    __asm {push 0} __asm
    {
        push ebx
    }
    __asm {push edx}
    __asm
    {
        jmp mt_unlock
    }
}

static void __cdecl mt_note_copy(void* dest, const void* source, u32 bytes)
{
    u32 saved = GetLastError();
    if (mt_tracking())
        mt_mask_copy(mt_native_read, dest, source, bytes);
    SetLastError(saved);
}
static __declspec(naked) void hook_mt_upload_copy(void)
{
    __asm {
    pushfd
    pushad
    mov ebp,esp
    sub esp,528
    and esp,-16
    fxsave [esp]
    push dword ptr [ebp+28]
    push dword ptr [ebp+4]
    push dword ptr [ebp]
    call mt_note_copy
    add esp,12
    fxrstor [esp]
    mov esp,ebp
    popad
    popfd
    rep movsd
    mov ecx,eax
    and ecx,3
    rep movsb
    ret
    }
}
