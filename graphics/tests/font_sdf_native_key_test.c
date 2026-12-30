#include <stdint.h>
#include <stdio.h>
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
#include "font_sdf_native_key.inc"
static void put32(u8* p, u32 n)
{
    for (u32 i = 0; i < 4; i++)
        p[i] = (u8)(n >> (8 * i));
}
int main(void)
{
    u8 metrics[] = {0, 0x20, 4, 0, 0x41, 11, 0x25, 0xa0, 15, 0x30, 0x42, 11};
    u8 bitmaps[256], key[32], other[32], header[16] = {'P', 'S', 'U', 'S', 'D', 'F', '2', 0, 1, 0, 0, 0, 0, 25, 0, 0};
    FSNativeKey a, b;
    for (u32 i = 0; i < 256; i++)
        bitmaps[i] = (u8)(i * 17);
    HOST_CHECK(fs_metric_valid(metrics, 4) && !fs_metric_valid(metrics, 0) && !fs_metric_valid(metrics, 20001));
    HOST_CHECK(fs_native_resolve(metrics, bitmaps, 4, 0x41, 11, 0, &a) && a.row == 1 && a.bitmap == bitmaps + 64);
    HOST_CHECK(fs_native_resolve(metrics, bitmaps, 4, 0x3042, 11, 0, &b) && b.row == 3 && !fs_native_same(&a, &b));
    HOST_CHECK(!fs_native_resolve(metrics, bitmaps, 4, 0x42, 11, 0, &b) &&
           !fs_native_resolve(metrics, bitmaps, 4, 0x41, 10, 0, &b) &&
           !fs_native_resolve(metrics, bitmaps, 4, 0x41, 11, 1, &b));
    fs_native_pack_key(&a, key);
    for (u32 i = 0; i < 32; i++)
        printf("%02x", key[i]);
    puts("");
    HOST_CHECK(key[0] == 0 && key[1] == 11 && key[2] == 0 && key[3] == 0x41 && key[7] == 1);
    bitmaps[64] ^= 1;
    fs_native_pack_key(&a, other);
    HOST_CHECK(!memcmp(key, other, 8) && memcmp(key + 8, other + 8, 24));
    bitmaps[64] ^= 1;
    u8 manager[0x4360] = {0}, records[4 * 96] = {0};
    put32(manager, 0x8aeff0);
    put32(manager + 0x13c, 0x8aefc0);
    put32(manager + 4, 4);
    put32(manager + 8, 0x01000100);
    put32(manager + 0x11c, 16);
    put32(manager + 0x19a, 0x000c000c);
    put32(manager + 0x1a0, 144);
    put32(manager + 0x1eec, 16);
    put32(records + 2 * 96 + 0x20, 0x123456);
    u8* slot = manager + 0x1a8 + (2 * 144 + 143) * 12;
    slot[0] = 0x41;
    slot[2] = 11;
    HOST_CHECK(fs_native_page_key(manager, records, 0x123456, 143, metrics, bitmaps, 4, &b) && fs_native_same(&a, &b));
    HOST_CHECK(!fs_native_page_key(manager, records, 0x123456, 144, metrics, bitmaps, 4, &b));
    put32(records + 0x20, 0x123456);
    HOST_CHECK(!fs_native_page_key(manager, records, 0x123456, 143, metrics, bitmaps, 4, &b));
    put32(records + 0x20, 0);
    put32(manager + 0x128 + 8, 1);
    HOST_CHECK(!fs_native_page_key(manager, records, 0x123456, 143, metrics, bitmaps, 4, &b));
    put32(manager + 0x128 + 8, 0);
    put32(slot + 4, 1);
    HOST_CHECK(!fs_native_page_key(manager, records, 0x123456, 143, metrics, bitmaps, 4, &b));
    put32(slot + 4, 0);
    put32(manager + 0x19a, 0);
    HOST_CHECK(!fs_native_page_key(manager, records, 0x123456, 143, metrics, bitmaps, 4, &b));
    metrics[3] = 0;
    metrics[4] = 0x20;
    HOST_CHECK(!fs_metric_valid(metrics, 4) && !fs_native_resolve(metrics, bitmaps, 4, 0x20, 4, 0, &b));
    HOST_CHECK(fs_pack_kind(header) == 2 && fs_pack_header(header) == 1);
    header[6] = '1';
    HOST_CHECK(fs_pack_kind(header) == 1 && fs_pack_header(header) == 1);
    header[6] = '3';
    HOST_CHECK(!fs_pack_header(header));
    return 0;
}
