/* Actual decoder and file-loader tests; optional real corpus comparison. */
#define main legacy_file_test
#include "font_sdf_file_test.c"
#undef main
static void put32(u8* p, u32 x)
{
    for (u32 i = 0; i < 4; i++)
        p[i] = (u8)(x >> (8 * i));
}
static u8 out[FS_OUTLINE_BYTES], raw[FS_OUTLINE_BYTES], block[FS_OUTLINE_BYTES];
static void corpus(const char* old, const char* new)
{
    FILE *a = fopen(old, "rb"), *b = fopen(new, "rb");
    u8 h[16], h2[16];
    HOST_CHECK(a && b && fread(h, 1, 16, a) == 16 && fread(h2, 1, 16, b) == 16);
    u32 n = fs_pack_header(h);
    HOST_CHECK(n && fs_pack_header(h2) == n && fs_pack_kind(h2) == 4);
    u8 *keys = malloc(n * 32), *keys2 = malloc(n * 32), *idx = malloc(4 * (2 * n + 1));
    HOST_CHECK(keys && keys2 && idx);
    HOST_CHECK(fread(keys, 32, n, a) == n && fread(keys2, 32, n, b) == n && !memcmp(keys, keys2, n * 32));
    HOST_CHECK(fread(idx, 4, 2 * n + 1, b) == 2 * n + 1);
    HOST_CHECK(fs_compressed_index(idx, n, fs_le(idx + 4 * n)));
    for (u32 i = 0; i < n; i++)
    {
        u32 size = fs_le(idx + 4 * (i + 1)) - fs_le(idx + 4 * i);
        HOST_CHECK(fread(raw, 1, sizeof raw, a) == sizeof raw && fread(block, 1, size, b) == size);
        HOST_CHECK(fs_decode_tile(block, size, out, fs_le(idx + 4 * (n + 1 + i))) && !memcmp(out, raw, sizeof raw));
        HOST_CHECK(!fs_decode_tile(block, size, out, fs_le(idx + 4 * (n + 1 + i)) ^ 1));
    }
    HOST_CHECK(fgetc(a) == EOF && fgetc(b) == EOF);
    fclose(a);
    fclose(b);
    free(keys);
    free(keys2);
    free(idx);
    printf("%u real tiles bit-exact, checksum rejection PASS\n", n);
}
int main(int argc, char** argv)
{
    legacy_file_test();
    /* One raw tile, one independently compressed all-zero tile. LZ4 token
       1 literal, offset 1, match 12538 bytes, five final literals. */
    memset(file, 0, sizeof file);
    memcpy(file, "PSUSDF4", 7);
    put32(file + 8, 2);
    put32(file + 12, FS_OUTLINE_BYTES);
    file[48] = 1;
    u32 size = 0;
    block[size++] = 0x1f;
    block[size++] = 0;
    block[size++] = 1;
    block[size++] = 0;
    u32 ext = FS_OUTLINE_BYTES - 6 - 19;
    while (ext >= 255)
    {
        block[size++] = 255;
        ext -= 255;
    }
    block[size++] = (u8)ext;
    block[size++] = 0x50;
    for (u32 i = 0; i < 5; i++)
        block[size++] = 0;
    memset(raw, 0, sizeof raw);
    HOST_CHECK(fs_decode_tile(block, size, out, fs_tile_crc(raw, sizeof raw)) && !memcmp(out, raw, sizeof raw));
    for (u32 i = 0; i < size; i++)
        HOST_CHECK(!fs_decode_tile(block, i, out, fs_tile_crc(raw, sizeof raw)));
    memset(raw, 77, sizeof raw);
    put32(file + 80, 0);
    put32(file + 84, sizeof raw);
    put32(file + 88, sizeof raw + size);
    put32(file + 92, fs_tile_crc(raw, sizeof raw));
    memset(raw, 0, sizeof raw);
    put32(file + 96, fs_tile_crc(raw, sizeof raw));
    memset(file + 100, 77, sizeof raw);
    memcpy(file + 100 + sizeof raw, block, size);
    length = 100 + sizeof raw + size;
    HOST_CHECK(fs_pack_open((HANDLE)1) && fs_pack_version == 4 && allocs == 2);
    HOST_CHECK(fs_pack_read_tile(0, out) && out[0] == 77 && out[sizeof out - 1] == 77);
    HOST_CHECK(fs_pack_read_tile(1, out) && !memcmp(out, raw, sizeof raw));
    HOST_CHECK(!fs_pack_read_tile(2, out));
    file[100] ^= 1;
    HOST_CHECK(!fs_pack_read_tile(0, out));
    file[100] ^= 1;
    fs_pack_close();
    HOST_CHECK(!opened && !allocs);
    for (u32 j = 0; j < 3; j++)
    {
        u32 saved = fs_le(file + 80 + 4 * j);
        put32(file + 80 + 4 * j, 0xffffffffu);
        HOST_CHECK(!fs_pack_open((HANDLE)1) && !opened && !allocs);
        put32(file + 80 + 4 * j, saved);
    }
    length--;
    HOST_CHECK(!fs_pack_open((HANDLE)1) && !opened && !allocs);
    length++;
    /* Random malformed blocks exercise bounds under sanitizers. */
    u32 seed = 1;
    for (u32 j = 0; j < 20000; j++)
    {
        u32 n = 1 + j % 256;
        for (u32 i = 0; i < n; i++)
        {
            seed = 1664525u * seed + 1013904223u;
            block[i] = (u8)(seed >> 24);
        }
        fs_decode_tile(block, n, out, 0);
    }
    puts("PSUSDF4 loader, offsets, truncation, CRC and 20000 malformed blocks PASS");
    if (argc == 3)
        corpus(argv[1], argv[2]);
    return 0;
}
