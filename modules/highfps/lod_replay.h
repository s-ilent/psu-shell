/* Native TPlayerLODModelShader uses six persistent instance arrays. The
   ordinary pass advances word +22 and writes byte +42; group 20 consumes
   count +0c. Replay only the same live arrays, never restore pointers. */
#define B_LOD_N 6u
#define B_LOD_MAX 512u
#define B_LOD_STRIDE 68u
typedef struct
{
    u32 identity, base, capacity, count;
    u8* data;
    unsigned short* live_count;
} BLodView;
typedef struct
{
    u32 identity, base, capacity, count;
    u8 before[B_LOD_MAX * B_LOD_STRIDE], after[B_LOD_MAX * B_LOD_STRIDE];
} BLodArray;
typedef struct
{
    u32 owner, state;
    BLodArray a[B_LOD_N];
} BLodSnapshot;
static int b_lod_valid_view(const BLodView* v)
{
    return v->identity && v->capacity <= B_LOD_MAX && v->count <= v->capacity && v->live_count &&
           (!v->capacity || (v->base && v->data));
}
static int b_lod_same(const BLodArray* a, const BLodView* v)
{
    return b_lod_valid_view(v) && a->identity == v->identity && a->base == v->base && a->capacity == v->capacity;
}
static int b_lod_mutable(u32 j)
{
    j %= B_LOD_STRIDE;
    return j == 0x22 || j == 0x23 || j == 0x42;
}
/* Byte assembly avoids alignment and aliasing assumptions; on little-endian
   x86 the compiler can lower each four-byte read to a single load. Only the
   verified mutable bytes (+22,+23,+42) are ignored or restored. */
static u32 b_lod_word(const u8* p)
{
    return (u32)p[0] | (u32)p[1] << 8 | (u32)p[2] << 16 | (u32)p[3] << 24;
}
static int b_lod_equal_records(const u8* a, const u8* b, u32 count, int ignore_mutable)
{
    u32 i, j;
    for (i = 0; i < count; i++, a += B_LOD_STRIDE, b += B_LOD_STRIDE)
    {
        for (j = 0; j < B_LOD_STRIDE; j += 4)
        {
            u32 diff = b_lod_word(a + j) ^ b_lod_word(b + j);
            if (ignore_mutable)
            {
                if (j == 0x20)
                    diff &= 0x0000ffffu;
                else if (j == 0x40)
                    diff &= 0xff00ffffu;
            }
            if (diff)
                return 0;
        }
    }
    return 1;
}
static void b_lod_restore_fields(u8* dst, const u8* src, u32 count)
{
    u32 i;
    for (i = 0; i < count; i++, dst += B_LOD_STRIDE, src += B_LOD_STRIDE)
    {
        dst[0x22] = src[0x22];
        dst[0x23] = src[0x23];
        dst[0x42] = src[0x42];
    }
}
static int b_lod_save(BLodSnapshot* s, u32 owner, const BLodView* v)
{
    u32 i, j;
    s->state = 0;
    if (!owner)
        return 0;
    for (i = 0; i < B_LOD_N; i++)
        if (!b_lod_valid_view(v + i))
            return 0;
    for (i = 0; i < B_LOD_N; i++)
    {
        BLodArray* a = s->a + i;
        a->identity = v[i].identity;
        a->base = v[i].base;
        a->capacity = v[i].capacity;
        a->count = v[i].count;
        for (j = 0; j < a->count * B_LOD_STRIDE; j++)
            a->before[j] = v[i].data[j];
    }
    s->owner = owner;
    s->state = 1;
    return 1;
}
static int b_lod_seal(BLodSnapshot* s, u32 owner, const BLodView* v)
{
    u32 i, j;
    if (s->state != 1 || s->owner != owner)
        return 0;
    for (i = 0; i < B_LOD_N; i++)
    {
        BLodArray* a = s->a + i;
        if (!b_lod_same(a, v + i) || v[i].count)
            return 0;
        if (!b_lod_equal_records(a->before, v[i].data, a->count, 1))
            return 0;
        for (j = 0; j < a->count * B_LOD_STRIDE; j++)
            ((volatile u8*)a->after)[j] = v[i].data[j];
    }
    s->state = 2;
    return 1;
}
static int b_lod_ready(const BLodSnapshot* s, u32 owner, const BLodView* v)
{
    u32 i;
    if (s->state != 2 || owner != s->owner)
        return 0;
    for (i = 0; i < B_LOD_N; i++)
    {
        const BLodArray* a = s->a + i;
        if (!b_lod_same(a, v + i) || v[i].count)
            return 0;
        if (!b_lod_equal_records(a->after, v[i].data, a->count, 0))
            return 0;
    }
    return 1;
}
static int b_lod_restore(BLodSnapshot* s, u32 owner, const BLodView* v)
{
    u32 i;
    if (!b_lod_ready(s, owner, v))
        return 0;
    for (i = 0; i < B_LOD_N; i++)
    {
        BLodArray* a = s->a + i;
        b_lod_restore_fields(v[i].data, a->before, a->count);
        *v[i].live_count = (unsigned short)a->count;
    }
    s->state = 3;
    return 1;
}
/* Restore only identified arrays with unchanged nonmutable storage. */
static int b_lod_finish(BLodSnapshot* s, u32 owner, const BLodView* v)
{
    u32 i;
    int ok = 1;
    if (s->state != 3 || owner != s->owner)
        return 0;
    for (i = 0; i < B_LOD_N; i++)
    {
        BLodArray* a = s->a + i;
        if (!b_lod_same(a, v + i))
        {
            ok = 0;
            continue;
        }
        if (v[i].count)
            ok = 0;
        if (!b_lod_equal_records(a->after, v[i].data, a->count, 1))
        {
            ok = 0;
            continue;
        }
        b_lod_restore_fields(v[i].data, a->after, a->count);
        *v[i].live_count = 0;
    }
    s->state = 4;
    return ok;
}
static int b_lod_rearm(BLodSnapshot* s, u32 owner, const BLodView* v)
{
    if (s->state == 4)
        s->state = 2;
    return b_lod_ready(s, owner, v);
}
