/* A8 has the same sampled alpha as A8R8G8B8, with one quarter the storage.
 * Only select it after the D3D9 device explicitly supports texture filtering. */
typedef GHR(WIN* FSMode)(void*, u32, u32*);
typedef GHR(WIN* FSFormat)(void*, u32, u32, u32, u32, u32, u32);
static int fs_cache_a8_supported(void* d)
{
    struct
    {
        u32 adapter, type;
        void* window;
        u32 behavior;
    } c;
    u32 mode[4];
    void* api = 0;
    int ok = 0;
    if (GM(d, 9, Gout)(d, &c) < 0 || GM(d, 6, Gout)(d, &api) < 0 || !api)
        goto done;
    if (GM(api, 8, FSMode)(api, c.adapter, mode) >= 0 &&
        GM(api, 10, FSFormat)(api, c.adapter, c.type, mode[3], 0x20000u, 3, 28) >= 0)
        ok = 1;
done:
    ms_release(&api);
    return ok;
}
static int fs_cache_create_size(void* d, void** field, u32* bpp, int prefer_a8, u32 size)
{
    GDesc desc;
    u32 format;
    *bpp = 0;
    for (u32 i = prefer_a8 ? 0 : 1; i < 2; i++)
    {
        format = i ? 21 : 28;
        if (GM(d, 23, Gtex_create)(d, size, size, 1, 0, format, 1, field, 0) >= 0 && *field &&
            GM(*field, 17, GHR(WIN*)(void*, u32, GDesc*))(*field, 0, &desc) >= 0 && desc.format == format &&
            desc.type == 1 && desc.pool == 1 && !desc.usage && !desc.ms && desc.w == size && desc.h == size)
        {
            *bpp = i ? 4 : 1;
            return 1;
        }
        ms_release(field);
    }
    return 0;
}
/* Return -1 only if the resource can no longer safely be used. */
static int fs_cache_upload_size(void* field, u32 bpp, u32 cell, const u8* data, u32 tile)
{
    FSLocked dst;
    int rect[4], ok = 0;
    if (!field || !data || (bpp != 1 && bpp != 4) || cell >= FS_CELLS || (tile != 80 && tile != 112))
        return 0;
    rect[0] = (cell % 12) * tile;
    rect[1] = (cell / 12) * tile;
    rect[2] = rect[0] + tile;
    rect[3] = rect[1] + tile;
    if (GM(field, 19, FSLock)(field, 0, &dst, rect, 0) < 0)
        return 0;
    if (dst.bits && dst.pitch >= (int)(tile * bpp) && dst.pitch <= 16384)
    {
        for (u32 y = 0; y < tile; y++)
        {
            u8* row = (u8*)dst.bits + y * dst.pitch;
            if (bpp == 1)
            {
                for (u32 x = 0; x < tile; x++)
                    row[x] = data[y * tile + x];
            }
            else
                for (u32 x = 0; x < tile; x++)
                {
                    row[x * 4] = row[x * 4 + 1] = row[x * 4 + 2] = 255;
                    row[x * 4 + 3] = data[y * tile + x];
                }
        }
        ok = 1;
    }
    if (GM(field, 20, FSUnlock)(field, 0) < 0)
        return -1;
    return ok;
}

/* Keep the original fixed-size helpers for the legacy cache tests. */
static int fs_cache_create(void* d, void** field, u32* bpp, int prefer_a8)
{
    return fs_cache_create_size(d, field, bpp, prefer_a8, FS_ATLAS);
}
static int fs_cache_upload(void* field, u32 bpp, u32 cell, const u8* data)
{
    return fs_cache_upload_size(field, bpp, cell, data, FS_TILE);
}
