/* Dedicated immutable ASCII texture, populated outside the per-frame budget.
 * Identity is still checked against the live native source on every draw. */
#define FS_ASCII_COUNT 94u
static void* fs_ascii_field;
static int fs_ascii_indices[FS_ASCII_COUNT];
static void fs_ascii_free(void)
{
    ms_release(&fs_ascii_field);
    for (u32 i = 0; i < FS_ASCII_COUNT; i++)
        ((volatile int*)fs_ascii_indices)[i] = -1;
}
static int fs_ascii_slot(int index)
{
    const u8* key;
    u32 slot;
    if (!fs_ascii_field || index < 0 || (u32)index >= fs_pack_count)
        return -1;
    key = fs_pack_index + 32 * (u32)index;
    if (key[0] || key[2] || key[3] < 33 || key[3] > 126)
        return -1;
    slot = key[3] - 33;
    return fs_ascii_indices[slot] == index ? (int)slot : -1;
}
static int fs_ascii_preload(void* d, int prefer_a8)
{
    static u8 tile[FS_OUTLINE_BYTES];
    u32 bpp = 0, count = 0;
    fs_ascii_free();
    if (fs_pack_version < 3)
        return 0;
    for (u32 i = 0; i < fs_pack_count; i++)
    {
        const u8* key = fs_pack_index + 32 * i;
        u32 slot;
        if (key[0] || key[2] || key[3] < 33 || key[3] > 126)
            continue;
        slot = key[3] - 33;
        if (fs_ascii_indices[slot] != -1)
            goto bad;
        fs_ascii_indices[slot] = (int)i;
        count++;
    }
    if (count != FS_ASCII_COUNT || !fs_cache_create_size(d, &fs_ascii_field, &bpp, prefer_a8, FS_OUTLINE_ATLAS))
        goto bad;
    for (u32 i = 0; i < FS_ASCII_COUNT; i++)
        if (!fs_pack_read_tile((u32)fs_ascii_indices[i], tile) ||
            fs_cache_upload_size(fs_ascii_field, bpp, i, tile, FS_OUTLINE_TILE) != 1)
            goto bad;
    return 1;
bad:
    fs_ascii_free();
    return 0;
}
