/* Capture-only exact range snapshots. Never read WRITEONLY allocations.
 * The verified diagnostic allocation policy clears only WRITEONLY, retaining
 * DYNAMIC and all other native usage bits. Replay buffers are independent,
 * immutable for the remainder of the comparison frame. */
#define RP_PACKET_MAX (8u * 1024u * 1024u)
#define RP_TOTAL_MAX (64u * 1024u * 1024u)
typedef GHR(WIN* RPCreateBuffer)(void*, u32, u32, u32, u32, void**, HANDLE*);
typedef GHR(WIN* RPLock)(void*, u32, u32, void**, u32);
typedef struct
{
    u32 format, type, usage, pool, size, fvf;
} RPDesc;
typedef struct
{
    u32 vertex_offset, vertex_bytes, index_offset, index_bytes, index_size;
} RPRange;
enum
{
    RP_OK,
    RP_DESCRIPTOR,
    RP_RANGE,
    RP_BUDGET,
    RP_ALLOC,
    RP_READ,
    RP_WRITE,
    RP_INDEX,
    RP_UNLOCK,
    RP_BLOCKED,
    RP_REASON_COUNT
};
static u32 rp_bytes, rp_buffer_fault, rp_reason, rp_reasons[RP_REASON_COUNT];
static int rp_range(RPRange* r, const RPDesc* v, const RPDesc* i, u32 offset, u32 stride, u32 type, int base, u32 min,
                    u32 verts, u32 start, u32 count)
{
    u32 first, indices, is;
    if (v->type != 6 || i->type != 7 || (v->usage & 8) || (i->usage & 8) || !stride || !verts || !count)
        return 0;
    is = i->format == 101 ? 2 : i->format == 102 ? 4 : 0;
    if (!is)
        return 0;
    if (type == 4)
    {
        if (count > 0xffffffffu / 3u)
            return 0;
        indices = count * 3u;
    }
    else if (type == 5)
    {
        if (count > 0xfffffffdu)
            return 0;
        indices = count + 2u;
    }
    else
        return 0;
    if (base < 0)
    {
        u32 back = 0u - (u32)base;
        if (min < back)
            return 0;
        first = min - back;
    }
    else
    {
        if (min > 0xffffffffu - (u32)base)
            return 0;
        first = min + (u32)base;
    }
    if (min > 0xffffffffu - (verts - 1) || offset > v->size || first > (v->size - offset) / stride)
        return 0;
    r->vertex_offset = offset + first * stride;
    if (verts > (v->size - r->vertex_offset) / stride)
        return 0;
    r->vertex_bytes = verts * stride;
    if (start > i->size / is)
        return 0;
    r->index_offset = start * is;
    if (indices > (i->size - r->index_offset) / is)
        return 0;
    r->index_bytes = indices * is;
    r->index_size = is;
    return r->vertex_bytes <= RP_PACKET_MAX && r->index_bytes <= RP_PACKET_MAX - r->vertex_bytes;
}
static int rp_describe(void* o, u32 type, RPDesc* d)
{
    RPDesc empty = {0, 0, 0, 0, 0, 0};
    *d = empty;
    return o && GM(o, 13, Gout)(o, d) >= 0 && d->type == type && d->size && !(d->usage & 8);
}
static u32 rp_index(const u8* p, u32 bytes)
{
    u32 n = (u32)p[0] | ((u32)p[1] << 8);
    if (bytes == 4)
        n |= ((u32)p[2] << 16) | ((u32)p[3] << 24);
    return n;
}
static int rp_copy(void* d, void* src, const RPDesc* desc, u32 offset, u32 size, u32 index_size, u32 min, u32 verts,
                   void** out)
{
    void *dst = 0, *from = 0, *to = 0;
    int read_locked = 0, write_locked = 0, ok = 0;
    GHR hr;
    /* Create a fresh non-dynamic default-pool buffer; preserve software
       processing compatibility, not the original update/placement hints. */
    rp_reason = RP_ALLOC;
    hr = GM(d, desc->type == 6 ? 26 : 27, RPCreateBuffer)(d, size, 8u | (desc->usage & 0x10u),
                                                          desc->type == 6 ? 0 : desc->format, 0, &dst, 0);
    if (hr < 0 || !dst)
        goto end;
    rp_reason = RP_READ;
    hr = GM(src, 11, RPLock)(src, offset, size, &from, 0x10);
    if (hr < 0)
        goto end;
    read_locked = 1;
    if (!from)
        goto end;
    rp_reason = RP_WRITE;
    hr = GM(dst, 11, RPLock)(dst, 0, size, &to, 0);
    if (hr < 0)
        goto end;
    write_locked = 1;
    if (!to)
        goto end;
    rp_reason = RP_INDEX;
    if (index_size)
    {
        for (u32 j = 0; j < size; j += index_size)
        {
            u32 index = rp_index((const u8*)from + j, index_size);
            if (index < min || index - min >= verts)
                goto end;
            index -= min;
            for (u32 k = 0; k < index_size; k++)
                ((u8*)to)[j + k] = (u8)(index >> (8 * k));
        }
    }
    else
        for (u32 j = 0; j < size; j++)
            ((u8*)to)[j] = ((const u8*)from)[j];
    ok = 1;
    rp_reason = RP_OK;
end:
    if (write_locked && GM(dst, 12, G0)(dst) < 0)
    {
        rp_reason = RP_UNLOCK;
        ok = 0;
    }
    if (read_locked && GM(src, 12, G0)(src) < 0)
    {
        rp_buffer_fault = 1;
        rp_reason = RP_UNLOCK;
        ok = 0;
        g_msg("packet snapshot source unlock failed; replay disabled");
    }
    if (ok)
    {
        *out = dst;
        return 1;
    }
    ms_release(&dst);
    return 0;
}
static int rp_snapshot(void* d, void* vb, void* ib, u32 offset, u32 stride, u32 type, int base, u32 min, u32 verts,
                       u32 start, u32 count, void** copy_vb, void** copy_ib)
{
    RPDesc vd, id;
    RPRange range;
    u32 bytes;
    rp_reason = RP_BLOCKED;
    if (rp_buffer_fault)
        return 0;
    rp_reason = RP_DESCRIPTOR;
    if (!rp_describe(vb, 6, &vd) || !rp_describe(ib, 7, &id))
        return 0;
    rp_reason = RP_RANGE;
    if (!rp_range(&range, &vd, &id, offset, stride, type, base, min, verts, start, count))
        return 0;
    bytes = range.vertex_bytes + range.index_bytes;
    rp_reason = RP_BUDGET;
    if (rp_bytes > RP_TOTAL_MAX || bytes > RP_TOTAL_MAX - rp_bytes)
        return 0;
    if (!rp_copy(d, vb, &vd, range.vertex_offset, range.vertex_bytes, 0, 0, 0, copy_vb) ||
        !rp_copy(d, ib, &id, range.index_offset, range.index_bytes, range.index_size, min, verts, copy_ib))
    {
        ms_release(copy_vb);
        ms_release(copy_ib);
        return 0;
    }
    rp_bytes += bytes;
    rp_reason = RP_OK;
    return 1;
}
