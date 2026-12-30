/* PSUSDF2 is for the statically established mode-0, 16-row tight font.
 * Preserve the native character key, exact metric row and original bitmap
 * fingerprint. Never map an unknown character through native fallback 0x276. */
typedef struct
{
    u32 signature, row;
    const u8* bitmap;
} FSNativeKey;
static u32 fs_metric_key(const u8* record)
{
    return ((u32)record[0] << 8) | record[1];
}
static int fs_metric_valid(const u8* metrics, u32 count)
{
    if (!metrics || !count || count > FS_PACK_MAX)
        return 0;
    for (u32 i = 1; i < count; i++)
        if (fs_metric_key(metrics + 3 * i) <= fs_metric_key(metrics + 3 * (i - 1)))
            return 0;
    return 1;
}
static int fs_native_resolve(const u8* metrics, const u8* bitmaps, u32 count, u32 key, u32 width, u32 mode,
                             FSNativeKey* out)
{
    u32 lo = 0, hi = count;
    if (!metrics || !bitmaps || !out || !count || count > FS_PACK_MAX || key < 0x20 || key > 0xffffu || width > 255 ||
        mode)
        return 0;
    while (lo < hi)
    {
        u32 i = lo + (hi - lo) / 2, got = fs_metric_key(metrics + 3 * i);
        if (got < key)
            lo = i + 1;
        else
            hi = i;
    }
    if (lo >= count || fs_metric_key(metrics + 3 * lo) != key || metrics[3 * lo + 2] != width)
        return 0;
    if ((lo && fs_metric_key(metrics + 3 * (lo - 1)) >= key) ||
        (lo + 1 < count && fs_metric_key(metrics + 3 * (lo + 1)) <= key))
        return 0;
    out->signature = (width << 16) | key;
    out->row = lo;
    out->bitmap = bitmaps + 64 * lo;
    return 1;
}
static int fs_native_same(const FSNativeKey* a, const FSNativeKey* b)
{
    return a->signature == b->signature && a->row == b->row && a->bitmap == b->bitmap;
}
static void fs_native_pack_key(const FSNativeKey* id, u8* out)
{
    u8 hash[32];
    u32 i;
    fs_hash_n(id->bitmap, 64, hash);
    out[0] = 0;
    out[1] = (u8)(id->signature >> 16);
    out[2] = (u8)(id->signature >> 8);
    out[3] = (u8)id->signature;
    for (i = 0; i < 4; i++)
        out[4 + i] = (u8)(id->row >> (24 - i * 8));
    for (i = 0; i < 24; i++)
        out[8 + i] = hash[i];
}
/* Read the same complete manager, board array and cache slot that the native
 * deferred renderer validates. Texture identity must identify exactly one page. */
static int fs_native_board_shape(const u8* m)
{
    return m && fs_le(m) == 0x8aeff0u && fs_le(m + 0x13c) == 0x8aefc0u && fs_le(m + 4) == 4 &&
           fs_le(m + 8) == 0x01000100u && fs_le(m + 0x11c) == 16 && fs_le(m + 0x19a) == 0x000c000cu &&
           fs_le(m + 0x1a0) == 144 && fs_le(m + 0x1eec) == 16;
}
static int fs_native_page_key(const u8* m, const u8* records, u32 texture, u32 cell, const u8* metrics,
                              const u8* bitmaps, u32 count, FSNativeKey* out)
{
    u32 page = 4;
    const u8* slot;
    if (!fs_native_board_shape(m) || !records || !texture || cell >= 144)
        return 0;
    for (u32 i = 0; i < 4; i++)
        if (fs_le(records + i * 96 + 0x20) == texture)
        {
            if (page != 4)
                return 0;
            page = i;
        }
    if (page == 4 || fs_le(m + 0x128 + 4 * page))
        return 0;
    slot = m + 0x1a8 + (page * 144 + cell) * 12;
    return fs_native_resolve(metrics, bitmaps, count, (u32)slot[0] | ((u32)slot[1] << 8), slot[2], fs_le(slot + 4),
                             out);
}

/* Cache the resolved pack index per observed native cell. Recheck the live
 * record identity and all 64 bytes, not just the archive pointer: in-place
 * edits and cell reuse must never select a stale outline. The owner clears
 * valid on page claim; pack replacement always releases all pages first. */
typedef struct
{
    u32 signature, row;
    int index;
    u8 valid, bitmap[64];
} FSNativeLookup;
static int fs_native_cached_index(FSNativeLookup* c, const FSNativeKey* id, const u8* keys, u32 count)
{
    u32 i;
    u8 key[32];
    if (c->valid && c->signature == id->signature && c->row == id->row)
    {
        for (i = 0; i < 64 && c->bitmap[i] == id->bitmap[i]; i++)
        {
        }
        if (i == 64)
            return c->index;
    }
    fs_native_pack_key(id, key);
    c->index = fs_pack_find(keys, count, key);
    c->signature = id->signature;
    c->row = id->row;
    for (i = 0; i < 64; i++)
        c->bitmap[i] = id->bitmap[i];
    c->valid = 1;
    return c->index;
}
