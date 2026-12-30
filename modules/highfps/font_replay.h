/* Same-frame queue preservation: never resurrect external pointers or overwrite
   glyph storage. Only relink a verified, unchanged live pool at its own flush. */
#define B_GLYPH_CAP 2000u
#define B_GLYPH_WORDS 15u
#define B_GLYPH_BYTES 60u
#define B_GLYPH_POOL_BYTES 120000u
typedef struct
{
    u32 manager, base, count, valid, heads[8], records[B_GLYPH_CAP * B_GLYPH_WORDS];
} BFontSnapshot;
static int b_glyph_index(u32 ptr, u32 base, u32 count, u32* index)
{
    u32 offset;
    if (ptr < base)
        return 0;
    offset = ptr - base;
    if (offset % B_GLYPH_BYTES || offset / B_GLYPH_BYTES >= count)
        return 0;
    *index = offset / B_GLYPH_BYTES;
    return 1;
}
static int b_font_save(BFontSnapshot* s, u32 manager, const u32* f, const u32* pool)
{
    u32 i, j, k, n = f[22], base = f[18], visited = 0, ptr, tail, found;
    static volatile u8 seen[B_GLYPH_CAP];
    s->valid = 0;
    if (!base || base > 0xffffffffu - B_GLYPH_POOL_BYTES || n > B_GLYPH_CAP || f[16] != B_GLYPH_POOL_BYTES ||
        f[20] != B_GLYPH_BYTES || f[19] != B_GLYPH_POOL_BYTES - n * B_GLYPH_BYTES || f[21] != base + n * B_GLYPH_BYTES)
        return 0;
    for (i = 0; i < n; ++i)
        seen[i] = 0;
    for (i = 0; i < 4; ++i)
    {
        ptr = f[8 + i];
        tail = f[12 + i];
        found = 0;
        if (!ptr)
        {
            if (tail)
                return 0;
            continue;
        }
        if (!tail)
            return 0;
        while (ptr)
        {
            if (!b_glyph_index(ptr, base, n, &j) || seen[j])
                return 0;
            seen[j] = 1;
            ++visited;
            if (ptr == tail)
                found = 1;
            ptr = pool[j * B_GLYPH_WORDS + 4];
        }
        if (!found)
            return 0;
    }
    if (visited != n)
        return 0;
    for (i = 0; i < 8; ++i)
        s->heads[i] = f[8 + i];
    for (k = 0; k < n * B_GLYPH_WORDS; ++k)
        s->records[k] = pool[k];
    s->manager = manager;
    s->base = base;
    s->count = n;
    s->valid = 1;
    return 1;
}
/* 1 restored (including empty), 2 invalid snapshot, 3 identity/queue mismatch,
   4 storage changed. Failure leaves native queue untouched. */
static u32 b_font_restore(const BFontSnapshot* s, u32 manager, u32* f, const u32* pool)
{
    u32 i;
    if (!s->valid)
        return 2;
    if (s->manager != manager || s->base != f[18] || f[16] != B_GLYPH_POOL_BYTES || f[20] != B_GLYPH_BYTES ||
        f[19] != B_GLYPH_POOL_BYTES || f[21] != s->base || f[22])
        return 3;
    for (i = 0; i < 8; ++i)
        if (f[8 + i])
            return 3;
    for (i = 0; i < s->count * B_GLYPH_WORDS; ++i)
        if (s->records[i] != pool[i])
            return 4;
    for (i = 0; i < 8; ++i)
        f[8 + i] = s->heads[i];
    f[19] = B_GLYPH_POOL_BYTES - s->count * B_GLYPH_BYTES;
    f[21] = s->base + s->count * B_GLYPH_BYTES;
    f[22] = s->count;
    return 1;
}
