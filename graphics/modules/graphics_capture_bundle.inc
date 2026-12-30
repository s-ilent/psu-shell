/* Lossless ZIP: DEFLATE for raw data/logs, STORE for already compressed PNGs.
 * Written only for a requested capture, without helper processes. */
static char g_capture_path[360], g_bundle_path[360], g_picture_path[360], g_compare_paths[4][360],
    g_depth_picture_path[360], g_ao_paths[2][360], g_material_ao_paths[2][360];
static u32 g_picture_ok, g_compare_ok, g_depth_picture_ok, g_ao_ok, g_material_ao_ok;
typedef struct
{
    const char* name;
    u32 crc, size, packed, offset, method;
} GZipEntry;
static u32 gz_len(const char* s)
{
    u32 n = 0;
    while (s[n])
        n++;
    return n;
}
static void gz16(u8* b, u32 p, u32 v)
{
    b[p] = (u8)v;
    b[p + 1] = (u8)(v >> 8);
}
static void gz32(u8* b, u32 p, u32 v)
{
    gz16(b, p, v);
    gz16(b, p + 2, v >> 16);
}
static void gz_zero(u8* b, u32 n)
{
    u32 i;
    for (i = 0; i < n; i++)
        b[i] = 0;
}
static int gz_write(HANDLE f, const void* b, u32 n, u32* pos)
{
    u32 got = 0;
    if (!WriteFile(f, b, n, &got, 0) || got != n)
        return 0;
    *pos += n;
    return 1;
}
#include "zip_deflate.inc"
/* Return 0 for missing optional input, -1 for I/O failure after opening. */
static int gz_add(HANDLE out, const char* path, const char* name, GZipEntry* e, u32* pos, GDeflate* z, const u32* table)
{
    HANDLE in = CreateFileA(path, 0x80000000u, 7, 0, 3, 0x80, 0);
    u8 h[30];
    u32 n = gz_len(name), got, i, crc = 0xffffffffu, size = 0, data_start;
    int ok = 0;
    if (in == (HANDLE)-1)
        return 0;
    e->name = name;
    e->offset = *pos;
    e->method =
        (n >= 4 && name[n - 4] == '.' && name[n - 3] == 'p' && name[n - 2] == 'n' && name[n - 1] == 'g') ? 0 : 8;
    gz_zero(h, 30);
    gz32(h, 0, 0x04034b50);
    gz16(h, 4, 20);
    gz16(h, 6, 8);
    gz16(h, 8, e->method);
    gz16(h, 12, 0x21);
    gz16(h, 26, n);
    if (!gz_write(out, h, 30, pos) || !gz_write(out, name, n, pos))
        goto done;
    data_start = *pos;
    z->file = out;
    z->pos = pos;
    z->used = z->bits = z->nbits = 0;
    z->ok = 1;
    for (;;)
    {
        if (!ReadFile(in, z->in, 65536, &got, 0))
            goto done;
        if (!got)
            break;
        if (got > 128u * 1024 * 1024 - size)
            goto done;
        for (i = 0; i < got; i++)
            crc = (crc >> 8) ^ table[(crc ^ z->in[i]) & 255];
        size += got;
        if (e->method)
        {
            zd_block(z, got);
            if (!z->ok)
                goto done;
        }
        else if (!gz_write(out, z->in, got, pos))
            goto done;
    }
    if (e->method)
    {
        zd_end(z);
        if (!z->ok)
            goto done;
    }
    e->packed = *pos - data_start;
    e->size = size;
    e->crc = ~crc;
    gz32(h, 0, 0x08074b50);
    gz32(h, 4, e->crc);
    gz32(h, 8, e->packed);
    gz32(h, 12, size);
    ok = gz_write(out, h, 16, pos);
done:
    CloseHandle(in);
    return ok ? 1 : -1;
}
static int gz_finish(HANDLE out, const GZipEntry* e, u32 count, u32* pos)
{
    u8 h[46];
    u32 i, n, central = *pos;
    for (i = 0; i < count; i++)
    {
        n = gz_len(e[i].name);
        gz_zero(h, 46);
        gz32(h, 0, 0x02014b50);
        gz16(h, 4, 20);
        gz16(h, 6, 20);
        gz16(h, 8, 8);
        gz16(h, 10, e[i].method);
        gz16(h, 14, 0x21);
        gz32(h, 16, e[i].crc);
        gz32(h, 20, e[i].packed);
        gz32(h, 24, e[i].size);
        gz16(h, 28, n);
        gz32(h, 42, e[i].offset);
        if (!gz_write(out, h, 46, pos) || !gz_write(out, e[i].name, n, pos))
            return 0;
    }
    gz_zero(h, 22);
    gz32(h, 0, 0x06054b50);
    gz16(h, 8, count);
    gz16(h, 10, count);
    gz32(h, 12, *pos - central);
    gz32(h, 16, central);
    return gz_write(out, h, 22, pos);
}
static int gz_bundle(const char* dest, const char** paths, const char** names, u32 count, u32 optional_mask)
{
    GZipEntry entries[12];
    u32 table[256], i, j, c, pos = 0, n = 0;
    GDeflate* z;
    HANDLE out, heap = GetProcessHeap();
    int r, ok = 0;
    if (!count || count > 12)
        return 0;
    z = HeapAlloc(heap, 0, sizeof(*z));
    if (!z)
        return 0;
    for (i = 0; i < 256; i++)
    {
        c = i;
        for (j = 0; j < 8; j++)
            c = (c >> 1) ^ ((c & 1) ? 0xedb88320u : 0);
        table[i] = c;
    }
    out = CreateFileA(dest, 0x40000000u, 1, 0, 1, 0x80, 0);
    if (out == (HANDLE)-1)
    {
        HeapFree(heap, 0, z);
        return 0;
    }
    for (i = 0; i < count; i++)
    {
        r = gz_add(out, paths[i], names[i], &entries[n], &pos, z, table);
        if (r < 0 || (!r && !(optional_mask & (1u << i))))
            goto done;
        if (r)
            n++;
    }
    ok = gz_finish(out, entries, n, &pos);
done:
    /* Do not authorize raw-file deletion if archive finalization fails. */
    if (!CloseHandle(out))
        ok = 0;
    HeapFree(heap, 0, z);
    if (!ok)
        DeleteFileA(dest);
    return ok;
}
/* Capture the game backbuffer, not the desktop. Best effort: a failed PNG
 * save must not prevent the renderer log from being collected. */
typedef GHR(WIN* GBackBuffer)(void*, u32, u32, u32, void**);
typedef GHR(WIN* GSaveSurface)(const char*, u32, void*, const void*, const void*);
static int g_capture_picture_to(void* d, const char* path)
{
    HANDLE lib = GetModuleHandleA("d3dx9_33.dll");
    GSaveSurface save = lib ? (GSaveSurface)GetProcAddress(lib, "D3DXSaveSurfaceToFileA") : 0;
    void* bb = 0;
    GHR h = -1;
    char line[140];
    if (save && GM(d, 18, GBackBuffer)(d, 0, 0, 0, &bb) >= 0 && bb)
    {
        h = save(path, 3, bb, 0, 0);
        GM(bb, 2, GU0)(bb);
    }
    if (h < 0)
        DeleteFileA(path);
    g_emit(line, g_hex(put(line, "capture screenshot"), " hr=", (u32)h));
    return h >= 0;
}
static void g_capture_picture(void* d)
{
    g_picture_ok = g_capture_picture_to(d, g_picture_path);
}
static void g_bundle_complete(void)
{
    const char* paths[12] = {g_capture_path, g_log_path, g_ini_path};
    const char* names[12] = {"capture.log", "session.log", "psu-fix.ini"};
    static const char* views[] = {"original.png", "perpixel.png", "normals.png", "depth-preview.png"};
    char b[400], *p;
    u32 i, n = 3;
    if (g_compare_ok)
    {
        for (i = 0; i < 4; i++)
            if (g_compare_ok & (1u << i))
            {
                paths[n] = g_compare_paths[i];
                names[n++] = views[i];
            }
    }
    else if (g_picture_ok)
    {
        paths[n] = g_picture_path;
        names[n++] = "frame.png";
    }
    if (g_depth_picture_ok)
    {
        paths[n] = g_depth_picture_path;
        names[n++] = "depthnormals.dds";
    }
    for (i = 0; i < 2; i++)
        if (g_ao_ok & (1u << i))
        {
            paths[n] = g_ao_paths[i];
            names[n++] = i ? "ao-filtered.png" : "ao-raw.png";
        }
    for (i = 0; i < 2; i++)
        if (g_material_ao_ok & (1u << i))
        {
            paths[n] = g_material_ao_paths[i];
            names[n++] = i ? "material-ambient-ao.png" : "material-baseline.png";
        }
    /* Only session metadata is optional. Every selected export must be
       archived before deleting any raw capture output. */
    if (gz_bundle(g_bundle_path, paths, names, n, (1u << 1) | (1u << 2)))
    {
        DeleteFileA(paths[0]);
        for (i = 3; i < n; i++)
            DeleteFileA(paths[i]);
        p = put(put(b, "capture bundle: "), g_bundle_path);
        g_emit(b, p);
    }
    else
    {
        g_msg("capture bundle failed; raw capture retained");
    }
}
