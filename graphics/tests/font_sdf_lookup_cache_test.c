#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
typedef uint32_t u32;
typedef uint8_t u8;
#include "font_sdf_pack.inc"
static u32 hashes;
static void counted_hash(const u8* p, u32 n, u8* out)
{
    hashes++;
    fs_hash_n(p, n, out);
}
#define fs_hash_n counted_hash
#include "font_sdf_native_key.inc"
#undef fs_hash_n
static u8* load(const char* path, size_t* n)
{
    FILE* f = fopen(path, "rb");
    HOST_CHECK(f);
    HOST_CHECK(!fseek(f, 0, SEEK_END));
    long size = ftell(f);
    HOST_CHECK(size > 0 && !fseek(f, 0, SEEK_SET));
    *n = (size_t)size;
    u8* p = malloc(*n);
    HOST_CHECK(p && fread(p, 1, *n, f) == *n);
    fclose(f);
    return p;
}
static void synthetic(void)
{
    u8 bitmaps[3 * 64] = {0}, keys[64], temp[64], key[32];
    FSNativeKey a = {0x0b0041, 1, bitmaps}, b = {0x0b0042, 2, bitmaps + 64};
    FSNativeLookup cache = {0};
    fs_native_pack_key(&a, keys);
    fs_native_pack_key(&b, keys + 32);
    hashes = 0;
    HOST_CHECK(fs_native_cached_index(&cache, &a, keys, 2) == 0 && hashes == 1);
    for (u32 i = 0; i < 1024; i++)
        HOST_CHECK(fs_native_cached_index(&cache, &a, keys, 2) == 0 && hashes == 1);
    for (u32 i = 0; i < 64; i++)
    {
        bitmaps[i] ^= 1;
        HOST_CHECK(fs_native_cached_index(&cache, &a, keys, 2) == -1);
        u32 before = hashes;
        HOST_CHECK(fs_native_cached_index(&cache, &a, keys, 2) == -1 && hashes == before);
        bitmaps[i] ^= 1;
        HOST_CHECK(fs_native_cached_index(&cache, &a, keys, 2) == 0 && hashes == before + 1);
    }
    /* Equal bytes, different identity or row must not alias. */
    HOST_CHECK(fs_native_cached_index(&cache, &b, keys, 2) == 1);
    b.row++;
    HOST_CHECK(fs_native_cached_index(&cache, &b, keys, 2) == -1);
    b.row--;
    b.signature += 0x10000;
    HOST_CHECK(fs_native_cached_index(&cache, &b, keys, 2) == -1);
    b.signature -= 0x10000;
    HOST_CHECK(fs_native_cached_index(&cache, &b, keys, 2) == 1);
    /* Archive pointer replacement with identical record is safe. */
    memcpy(temp, b.bitmap, 64);
    b.bitmap = temp;
    u32 before = hashes;
    HOST_CHECK(fs_native_cached_index(&cache, &b, keys, 2) == 1 && hashes == before);
    /* Page claim/pack replacement invalidates the memoized index. */
    cache.valid = 0;
    fs_native_pack_key(&b, key);
    before = hashes;
    HOST_CHECK(fs_native_cached_index(&cache, &b, key, 1) == 0 && hashes == before + 1);
    puts(
        "cached positive and negative lookup, all 64 in-place edits, identity/row changes, replacement and reset PASS");
}
static void corpus(const char* m, const char* b, const char* p)
{
    size_t mn, bn, pn;
    u8 *metrics = load(m, &mn), *bitmaps = load(b, &bn), *pack = load(p, &pn);
    u32 n = (u32)(mn / 3), count = fs_pack_header(pack), matched = 0;
    HOST_CHECK(mn == n * 3 && bn == n * 64 && count && pn >= 16 + count * 32 && fs_metric_valid(metrics, n));
    const u8* keys = pack + 16;
    HOST_CHECK(fs_pack_keys(keys, count));
    hashes = 0;
    for (u32 i = 0; i < n; i++)
    {
        FSNativeKey id;
        FSNativeLookup c = {0};
        u8 key[32];
        u32 native = fs_metric_key(metrics + i * 3), width = metrics[i * 3 + 2];
        HOST_CHECK(fs_native_resolve(metrics, bitmaps, n, native, width, 0, &id) && id.row == i);
        fs_native_pack_key(&id, key);
        int expected = fs_pack_find(keys, count, key);
        matched += expected >= 0;
        HOST_CHECK(fs_native_cached_index(&c, &id, keys, count) == expected);
        u32 before = hashes;
        for (u32 j = 0; j < 16; j++)
            HOST_CHECK(fs_native_cached_index(&c, &id, keys, count) == expected && hashes == before);
        bitmaps[i * 64 + (i % 64)] ^= 1;
        HOST_CHECK(fs_native_cached_index(&c, &id, keys, count) == -1);
        bitmaps[i * 64 + (i % 64)] ^= 1;
        HOST_CHECK(fs_native_cached_index(&c, &id, keys, count) == expected);
    }
    HOST_CHECK(matched == count && hashes == 4 * n);
    printf("%u native rows, %u matches, %u repeated draws without hashing; all mutations rejected PASS\n", n, matched,
           16 * n);
    free(metrics);
    free(bitmaps);
    free(pack);
}
int main(int argc, char** argv)
{
    synthetic();
    if (argc == 4)
        corpus(argv[1], argv[2], argv[3]);
    return 0;
}
