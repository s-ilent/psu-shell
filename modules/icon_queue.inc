/* Sidecar for the engine's 255-entry, 48-byte icon queue. The verified
   low-atlas lobby, announcement and status-star domains use owner tags.
   Existing item handling remains authoritative for high-atlas icons.
   Never mutate the source record or queue's native contents. */
#if ICON_QUEUE_SCOPE
typedef struct
{
    OwnerTransform t;
    u32 record[12];
    u32 closed_batch;
} IconTag;
static IconTag icon_tags[255];
static u32 icon_queue_identity, icon_buffer_identity, icon_last_count, icon_epoch;
static u32 icon_low_owned, icon_samples;
/* Synchronous owner scopes only. The stack holds identity tokens, never
   dereferenced after the matching end. A flush invalidates every token. */
static const IconBatch* icon_batches[32];
static u32 icon_batch_depth, icon_batch_generation;
static void clear_icon_tags(void)
{
    u32 i;
    for (i = 0; i < COUNT(icon_tags); i++)
    {
        icon_tags[i].t.kind = 0;
        icon_tags[i].closed_batch = 0;
    }
    icon_batch_depth = 0;
    icon_queue_identity = icon_buffer_identity = icon_last_count = 0;
    icon_low_owned = 0;
    icon_epoch++;
}
static int lobby_icon_id(u32 id)
{
    return (id >= 233 && id <= 280) || id == 374;
}
/* Exact low-atlas domains recovered from the status graphics helpers. */
static int status_icon_id(u32 id)
{
    return (id >= 29 && id <= 31) || id == 50 || id == 51 || id == 89 || id == 94 || (id >= 105 && id <= 119) ||
           id == 122 || id == 123 || id == 151 || id == 301 || id == 302 || (id >= 363 && id <= 369);
}
/* Ability draw has only two enqueue calls. ID 52 is constant; the other
   uses 160, the verified 13-entry table, or 152 + an unsigned byte.
   Exclude the native 2000 sentinel and never widen other status owners. */
static int ability_status_icon_id(u32 id)
{
    return id == 52 || (id >= 152 && id <= 407);
}
/* Job's table has IDs 0..24 plus 371/372; the additional high-atlas
   1095..1099 icons are handled by the existing menu batch. */
static int job_status_icon_id(u32 id)
{
    return id <= 24 || id == 371 || id == 372;
}
/* Product category, element and rating IDs from the native lookup tables.
   The two invalid sentinels 2000/2002 are never admitted. */
static int product_status_icon_id(u32 id)
{
    return id <= 24 || id == 30 || id == 89 || (id >= 98 && id <= 104) ||
           (id >= 108 && id <= 110) || (id >= 178 && id <= 184) ||
           (id >= 186 && id <= 194) || id == 196 || id == 197 ||
           id == 201 || id == 202 || (id >= 204 && id <= 207) ||
           id == 210 || id == 211 || (id >= 289 && id <= 300) ||
           id == 303 || id == 304 || id == 305 || id == 306 ||
           id == 340 || (id >= 370 && id <= 372) || id == 376;
}
/* Capture the range appended within the verified owner method, including
   three inline appenders that bypass the ordinary enqueue function. */
static void begin_icon_batch(IconBatch* b, u32 queue, u32 buffer, u32 count, const OwnerTransform* t, u32 w, u32 h)
{
    float dx, dy;
    int admitted = count < COUNT(icon_tags) && (t->kind == 24 || t->kind == 27 || t->kind == 30 || t->kind == 34 || t->kind == 35) &&
                   owner_transform_delta(t, w, h, &dx, &dy);
    b->t.kind = 0;
    b->status_variant = 0;
    b->queue = 0;
    if (!queue || !buffer || count > COUNT(icon_tags))
    {
        if (icon_batch_depth)
            clear_icon_tags();
        return;
    }
    if (!admitted && !icon_batch_depth)
        return;
    if (queue != icon_queue_identity || buffer != icon_buffer_identity || count < icon_last_count ||
        (!icon_batch_depth && count == 0))
    {
        clear_icon_tags();
        icon_queue_identity = queue;
        icon_buffer_identity = buffer;
    }
    if (icon_batch_depth == COUNT(icon_batches))
    {
        /* No parent may claim a range after the ownership stack overflows. */
        clear_icon_tags();
        return;
    }
    if (!icon_batch_depth && ++icon_batch_generation == 0)
    {
        u32 i;
        for (i = 0; i < COUNT(icon_tags); ++i)
            icon_tags[i].closed_batch = 0;
        icon_batch_generation = 1;
    }
    b->queue = queue;
    b->buffer = buffer;
    b->start = count;
    b->epoch = icon_epoch;
    if (admitted)
        b->t = *t;
    icon_last_count = count;
    icon_batches[icon_batch_depth++] = b;
}
static u32 end_icon_batch(const IconBatch* b, u32 queue, u32 buffer, u32 count, const u32* records, u32 w, u32 h)
{
    u32 slot, i, n = 0;
    float dx, dy;
    int admitted;
    if (!b->queue || b->epoch != icon_epoch)
        return 0;
    if (!icon_batch_depth || icon_batches[icon_batch_depth - 1] != b || !records || queue != b->queue ||
        buffer != b->buffer || queue != icon_queue_identity || buffer != icon_buffer_identity ||
        count > COUNT(icon_tags) || count < b->start || count < icon_last_count)
    {
        clear_icon_tags();
        return 0;
    }
    --icon_batch_depth;
    icon_batches[icon_batch_depth] = 0;
    icon_last_count = count;
    admitted = b->t.kind && owner_transform_delta(&b->t, w, h, &dx, &dy);
    for (slot = b->start; slot < count; slot++)
    {
        IconTag* tag = &icon_tags[slot];
        const u32* src = records + slot * 12;
        /* A closed child interval is authoritative even when it rejected or
           already consumed the record. An ancestor may never reclassify it. */
        if (tag->closed_batch == icon_batch_generation)
            continue;
        tag->closed_batch = icon_batch_generation;
        tag->t.kind = 0;
        if (!admitted)
            continue;
        if (b->t.kind == 34 || b->t.kind == 35)
        {
            if (src[0] >= 2000 || (src[0] >= 408 && src[0] < 1000))
                continue;
        }
        else if (b->t.kind == 30 ? !(b->status_variant == 1 ? ability_status_icon_id(src[0]) :
                             b->status_variant == 2 ? job_status_icon_id(src[0]) :
                             b->status_variant == 3 ? product_status_icon_id(src[0]) :
                             b->status_variant == 4 ? src[0] == 89 : status_icon_id(src[0]))
                           : b->t.kind == 27 ? src[0] != 200 : !lobby_icon_id(src[0]))
            continue;
        for (i = 0; i < 12; i++)
            tag->record[i] = src[i];
        tag->t = b->t;
        n++;
    }
    return n;
}
/* Identity and exact record bytes distinguish slots, not icon ID or screen
   position. Retire the tag at consumption (including culled icons). */
static int consume_icon(u32 queue, u32 buffer, u32 count, u32 slot, const u32* src, u32* dst, u32 w, u32 h)
{
    IconTag* tag;
    u32 i;
    OwnerTransform t;
    icon_low_owned = 0;
    if (!src || !dst || !queue || queue != icon_queue_identity || buffer != icon_buffer_identity ||
        count > COUNT(icon_tags) || slot >= count)
        return 0;
    tag = &icon_tags[slot];
    if (!tag->t.kind)
        return 0;
    t = tag->t;
    tag->t.kind = 0;
    for (i = 0; i < 12; i++)
        if (src[i] != tag->record[i])
            return 0;
    icon_low_owned = 1; /* A known owner icon must never get the HUD fallback. */
    for (i = 0; i < 12; i++)
        dst[i] = src[i];
    if (t.kind == 27)
    {
        /* The announcement background's horizontal extent is already
           computed from physical screen width. Scale only vertical
           position and height. Its default clip is unbounded. */
        float dx, dy;
        union
        {
            u32 u;
            float f;
        } y, sy;
        if (!owner_transform_delta(&t, w, h, &dx, &dy))
            return 0;
        y.u = dst[3];
        sy.u = dst[5];
        if (!(y.f >= -(float)h && y.f <= 2.0f * h && sy.f >= 0 && sy.f <= 1000))
            return 0;
        y.f = ui_display_axis_map(y.f, dy, w, h, 720.0f);
        sy.f *= ui_display_axis_scale(w, h, 720.0f);
        dst[3] = y.u;
        dst[5] = sy.u;
        return 1;
    }
    if ((t.kind == 30 || t.kind == 34 || t.kind == 35) && src[6] == 0 && src[7] == 0 && src[8] == 0x461c3c00 && src[9] == 0x461c3c00)
    {
        /* Preserve the native default clip (0,0,9999,9999). A real
           explicit clip still follows the shared position/extent map. */
        if (!map_icon_record(dst, &t, w, h))
            return 0;
        for (i = 6; i <= 9; i++)
            dst[i] = src[i];
        return 1;
    }
    return map_icon_record(dst, &t, w, h);
}
static int take_low_icon_owned(void)
{
    int owned = icon_low_owned != 0;
    icon_low_owned = 0;
    return owned;
}
#ifndef HOST_TEST
static u32 icon_geometry_target = PSU_ICON_GEOMETRY, icon_flush_target = PSU_ICON_FLUSH_TARGET;
static u32 icon_geometry_copy[12];
static void begin_live_icon_batch(IconBatch* b)
{
    const u32* q = *(const u32**)PSU_ICON_QUEUE_PTR;
    begin_icon_batch(b, (u32)q, q ? q[0x28 / 4] : 0, q ? q[0x24 / 4] : 0, &owner_scope,
                     *(u32*)PSU_SCREEN_WIDTH, *(u32*)PSU_SCREEN_HEIGHT);
}
static void end_live_icon_batch(const IconBatch* b)
{
    const u32* q = *(const u32**)PSU_ICON_QUEUE_PTR;
    end_icon_batch(b, (u32)q, q ? q[0x28 / 4] : 0, q ? q[0x24 / 4] : 0,
                   q ? (const u32*)q[0x28 / 4] : 0, *(u32*)PSU_SCREEN_WIDTH, *(u32*)PSU_SCREEN_HEIGHT);
}
static __declspec(noinline) const u32* __cdecl prepare_low_icon(const u32* q, const u32* src, u32 offset)
{
    u32 w = *(u32*)PSU_SCREEN_WIDTH, h = *(u32*)PSU_SCREEN_HEIGHT;
    icon_low_owned = 0;
    if (!q || q != *(const u32**)PSU_ICON_QUEUE_PTR || !src || !q[0x28 / 4] || (u32)src<q[0x28/4])
        return src;
    offset=(u32)src-q[0x28/4];
    if (offset % 48 || offset / 48 >= 255)
        return src;
    if (!consume_icon((u32)q, q[0x28 / 4], q[0x24 / 4], offset / 48, src, icon_geometry_copy, w, h))
        return src;
    if (icon_samples < 24)
    {
        char line[160], *p = line;
        icon_samples++;
        p = put(p, line + sizeof(line) - 3, "icon owner queue slot=");
        p = dec(p, line + sizeof(line) - 3, offset / 48);
        p = put(p, line + sizeof(line) - 3, " id=");
        p = dec(p, line + sizeof(line) - 3, src[0]);
        p = put(p, line + sizeof(line) - 3, " scaled=1");
        emit("ui", line, p, sizeof(line));
    }
    return icon_geometry_copy;
}
/* Low-atlas geometry ABI: EAX atlas UVs, ECX vertices, EDX record,
   ESI viewport extents, EBX queue, EDI byte offset, stack atlas size.
   The original builder preserves EDX and uses RET 4; its caller reads
   depth from EDX+28h, which is identical in our copy. */
static __declspec(naked) void hook_low_icon_geometry(void)
{
    __asm {
    pushfd
    pushad
    mov ebp,esp
    sub esp,528
    and esp,-16
    fxsave [esp]
    fninit
    push dword ptr [ebp]
    push dword ptr [ebp+20]
    push dword ptr [ebp+16]
    call prepare_low_icon
    add esp,12
    mov [ebp+20],eax
    fxrstor [esp]
    mov esp,ebp
    popad
    popfd
    jmp dword ptr [icon_geometry_target]
    }
}
/* This call is reached only on the normal flush path, immediately before
   the native queue count reset. Inlined appenders cannot inherit tags from
   the previous batch. Early exits retain both queue and tags. */
static __declspec(naked) void hook_icon_flush(void)
{
    __asm {
    pushfd
    pushad
    mov ebp,esp
    sub esp,528
    and esp,-16
    fxsave [esp]
    fninit
    call clear_icon_tags
    fxrstor [esp]
    mov esp,ebp
    popad
    popfd
    jmp dword ptr [icon_flush_target]
    }
}
#endif
#endif
