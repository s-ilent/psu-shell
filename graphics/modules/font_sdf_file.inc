/* Read only the sorted SHA256 index into RAM; tile reads are bounded.
 * Open on the final device lifecycle, never under DllMain. */
typedef u32(WIN* FSSeek)(HANDLE, u32, void*, u32);
static HANDLE fs_pack_file;
static FSSeek fs_seek;
static u8* fs_pack_index;
static u32 fs_pack_count, fs_pack_version;
static u8* fs_pack_offsets;
static u32 fs_pack_payload;
#include "font_sdf_compress.inc"
static int fs_pack_read(HANDLE f, u8* out, u32 size)
{
    while (size)
    {
        u32 got = 0;
        if (!ReadFile(f, out, size, &got, 0) || !got || got > size)
            return 0;
        out += got;
        size -= got;
    }
    return 1;
}
static void fs_pack_close(void)
{
    if (fs_pack_file)
    {
        CloseHandle(fs_pack_file);
        fs_pack_file = 0;
    }
    if (fs_pack_index)
    {
        HeapFree(GetProcessHeap(), 0, fs_pack_index);
        fs_pack_index = 0;
    }
    if (fs_pack_offsets)
    {
        HeapFree(GetProcessHeap(), 0, fs_pack_offsets);
        fs_pack_offsets = 0;
    }
    fs_pack_payload = fs_pack_count = fs_pack_version = 0;
}
static int fs_pack_open(HANDLE module)
{
    unsigned short path[1024];
    static const unsigned short name[] = {'p', 's', 'u', '-', 'f', 'o', 'n', 't', '.', 's', 'd', 'f', 0};
    u8 header[16];
    u32 n, size, i, version, length;
    fs_pack_close();
    n = GetModuleFileNameW(module, path, COUNT(path));
    if (!n || n >= COUNT(path))
        goto bad;
    while (n && path[n - 1] != '\\' && path[n - 1] != '/')
        n--;
    if (!n || n + COUNT(name) > COUNT(path))
        goto bad;
    for (i = 0; i < COUNT(name); i++)
        path[n + i] = name[i];
    {
        HANDLE lib = GetModuleHandleA("kernel32.dll");
        fs_seek = lib ? (FSSeek)GetProcAddress(lib, "SetFilePointer") : 0;
    }
    if (!fs_seek)
        goto bad;
    fs_pack_file = CreateFileW(path, 0x80000000u, 1, 0, 3, 0x80, 0);
    if (fs_pack_file == (HANDLE)-1)
    {
        fs_pack_file = 0;
        goto bad;
    }
    if (!fs_pack_read(fs_pack_file, header, 16) || (n = fs_pack_header(header)) == 0)
        goto bad;
    version = fs_pack_kind(header);
    size = 16 + n * (FS_KEY_BYTES + fs_pack_bytes(version));
    length = fs_seek(fs_pack_file, 0, 0, 2);
    if (version == 4)
    {
        fs_pack_payload = 16 + n * FS_KEY_BYTES + 4 * (2 * n + 1);
        if (length <= fs_pack_payload || length - fs_pack_payload > n * FS_OUTLINE_BYTES)
            goto bad;
    }
    else if (length != size)
        goto bad;
    if (fs_seek(fs_pack_file, 16, 0, 0) != 16)
        goto bad;
    fs_pack_index = (u8*)HeapAlloc(GetProcessHeap(), 0, n * FS_KEY_BYTES);
    if (!fs_pack_index || !fs_pack_read(fs_pack_file, fs_pack_index, n * FS_KEY_BYTES) ||
        !fs_pack_keys(fs_pack_index, n))
        goto bad;
    if (version == 4)
    {
        u32 bytes = 4 * (2 * n + 1);
        fs_pack_offsets = (u8*)HeapAlloc(GetProcessHeap(), 0, bytes);
        if (!fs_pack_offsets || !fs_pack_read(fs_pack_file, fs_pack_offsets, bytes) ||
            !fs_compressed_index(fs_pack_offsets, n, length - fs_pack_payload))
            goto bad;
    }
    fs_pack_count = n;
    fs_pack_version = version;
    g_msg("prebaked SDF pack ready");
    return 1;
bad:
    fs_pack_close();
    g_msg("SDF pack absent or invalid; native fallback");
    return 0;
}
static int fs_pack_read_tile(u32 i, u8* out)
{
    if (!fs_pack_file || i >= fs_pack_count)
        return 0;
    if (fs_pack_version == 4)
    {
        static u8 block[FS_OUTLINE_BYTES];
        u32 a = fs_le(fs_pack_offsets + 4 * i), b = fs_le(fs_pack_offsets + 4 * (i + 1)), offset = fs_pack_payload + a;
        return fs_seek(fs_pack_file, offset, 0, 0) == offset && fs_pack_read(fs_pack_file, block, b - a) &&
               fs_decode_tile(block, b - a, out, fs_le(fs_pack_offsets + 4 * (fs_pack_count + 1 + i)));
    }
    u32 bytes = fs_pack_bytes(fs_pack_version), offset = 16 + fs_pack_count * FS_KEY_BYTES + i * bytes;
    return fs_seek(fs_pack_file, offset, 0, 0) == offset && fs_pack_read(fs_pack_file, out, bytes);
}
