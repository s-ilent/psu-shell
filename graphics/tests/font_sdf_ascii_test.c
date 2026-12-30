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
#define FS_OUTLINE_BYTES 12544u
#define FS_OUTLINE_TILE 112u
#define FS_OUTLINE_ATLAS 2048u
static u8 keys[96 * 32], *fs_pack_index = keys;
static u32 fs_pack_count = 96, fs_pack_version = 4;
static int refs, reads, uploads, fail_read, fail_upload, fail_create;
static void ms_release(void** p)
{
    if (*p)
    {
        HOST_CHECK(refs == 1);
        refs--;
        *p = 0;
    }
}
static int fs_cache_create_size(void* d, void** p, u32* bpp, int prefer, u32 size)
{
    HOST_CHECK(!refs && size == 2048);
    if (fail_create)
        return 0;
    *p = d;
    *bpp = prefer ? 1 : 4;
    refs++;
    return 1;
}
static int fs_pack_read_tile(u32 i, u8* out)
{
    reads++;
    if (fail_read == reads)
        return 0;
    HOST_CHECK(i >= 1 && i <= 94);
    memset(out, (int)i, FS_OUTLINE_BYTES);
    return 1;
}
static int fs_cache_upload_size(void* t, u32 bpp, u32 cell, const u8* data, u32 tile)
{
    uploads++;
    HOST_CHECK(t && tile == 112 && (bpp == 1 || bpp == 4) && cell < 94 && data[0] == cell + 1 && data[12543] == cell + 1);
    return fail_upload == uploads ? 0 : 1;
}
#include "font_sdf_ascii.inc"
typedef struct
{
    float x, y, z, rhw;
    u32 colour;
    float u, v;
} FSVertex;
#include "font_sdf_outline.inc"
int main(void)
{
    for (u32 i = 0; i < 96; i++)
    {
        keys[32 * i + 3] = (u8)(32 + i);
    }
    for (int prefer = 0; prefer < 2; prefer++)
    {
        HOST_CHECK(fs_ascii_preload((void*)1, prefer) && refs == 1);
        for (int i = 1; i <= 94; i++)
            HOST_CHECK(fs_ascii_slot(i) == i - 1);
        HOST_CHECK(fs_ascii_slot(-1) < 0 && fs_ascii_slot(0) < 0 && fs_ascii_slot(95) < 0 && fs_ascii_slot(96) < 0);
        for (u32 src = 0; src < 144; src++)
            for (u32 dst = 0; dst < 94; dst++)
            {
                FSVertex q[4], a[4], b[4];
                for (u32 i = 0; i < 4; i++)
                    q[i] = (FSVertex){100 + (i & 1 ? 16 : 0),
                                      80 + (i & 2 ? 16 : 0),
                                      .5f,
                                      1,
                                      0xffffffffu,
                                      ((src % 12) * 20 + (i & 1 ? 15 : 0)) / 256.f,
                                      ((src / 12) * 20 + (i & 2 ? 15 : 0)) / 256.f};
                HOST_CHECK(fs_outline_quad(q, a, src, 16) && fs_outline_quad_to(q, b, src, 16, dst));
                for (u32 i = 0; i < 4; i++)
                {
                    HOST_CHECK(a[i].x == b[i].x && a[i].y == b[i].y &&
                           b[i].u * 2048 == (dst % 12) * 112 + (i & 1 ? 112 : 0) &&
                           b[i].v * 2048 == (dst / 12) * 112 + (i & 2 ? 112 : 0));
                }
            }
        fs_ascii_free();
        HOST_CHECK(!refs && fs_ascii_slot(1) < 0);
    }
    for (int i = 1; i <= 94; i++)
    {
        reads = uploads = 0;
        fail_read = i;
        HOST_CHECK(!fs_ascii_preload((void*)1, 1) && !refs);
        fail_read = 0;
        reads = uploads = 0;
        fail_upload = i;
        HOST_CHECK(!fs_ascii_preload((void*)1, 1) && !refs);
        fail_upload = 0;
    }
    fail_create = 1;
    HOST_CHECK(!fs_ascii_preload((void*)1, 1) && !refs);
    fail_create = 0;
    keys[32 + 3] = 34;
    HOST_CHECK(!fs_ascii_preload((void*)1, 1) && !refs);
    keys[32 + 3] = 33;
    fs_pack_version = 2;
    HOST_CHECK(!fs_ascii_preload((void*)1, 1) && !refs);
    puts("94 ASCII glyphs preloaded, 27072 source/destination remaps, all read/upload failure positions, reset and "
         "duplicate guards PASS");
}
