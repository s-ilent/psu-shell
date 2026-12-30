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
#include <stdlib.h>
typedef uint32_t u32;
typedef uint8_t u8;
typedef int32_t GHR;
typedef void* HANDLE;
#define WIN
#define GM(o, n, T) ((T)(*(void***)(o))[n])
#define FS_ATLAS 1024
#define FS_TILE 80
#define FS_CELLS 144
typedef struct
{
    u32 format, type, usage, pool, ms, quality, w, h;
} GDesc;
typedef struct
{
    int pitch;
    void* bits;
} FSLocked;
typedef GHR (*Gout)(void*, void*);
typedef GHR (*Gtex_create)(void*, u32, u32, u32, u32, u32, u32, void**, HANDLE*);
typedef GHR (*FSLock)(void*, u32, FSLocked*, const void*, u32);
typedef GHR (*FSUnlock)(void*, u32);
typedef struct
{
    void** vt;
    u32 refs;
    GDesc desc;
} Obj;
static void *dv[24], *av[11], *tv[21];
static Obj dev = {dv, 1}, api = {av, 1}, texture = {tv, 0};
static u8* pixels;
static u32 target_size = 1024, target_tile = 80;
static int pitch, locked, fail_format, fail_create, wrong_desc, fail_lock, fail_unlock, bad_pitch;
static u32 requests[2], query_usage;
static void ms_release(void** p)
{
    if (*p)
    {
        Obj* o = *p;
        HOST_CHECK(o->refs);
        o->refs--;
        *p = 0;
    }
}
static GHR get_creation(void* d, void* out)
{
    struct
    {
        u32 adapter, type;
        void* window;
        u32 behavior;
    } c = {2, 1, 0, 0};
    memcpy(out, &c, sizeof c);
    return 0;
}
static GHR get_api(void* d, void* out)
{
    api.refs++;
    *(void**)out = &api;
    return 0;
}
static GHR mode(void* a, u32 adapter, u32* m)
{
    HOST_CHECK(adapter == 2);
    m[3] = 22;
    return 0;
}
static GHR format(void* a, u32 adapter, u32 type, u32 fmt, u32 usage, u32 resource, u32 target)
{
    HOST_CHECK(adapter == 2 && type == 1 && fmt == 22 && resource == 3 && target == 28);
    query_usage = usage;
    return fail_format ? -1 : 0;
}
static GHR create(void* d, u32 w, u32 h, u32 levels, u32 usage, u32 fmt, u32 pool, void** out, HANDLE* shared)
{
    HOST_CHECK(w == target_size && h == target_size && levels == 1 && !usage && pool == 1 && !shared && !texture.refs);
    HOST_CHECK(fmt == 21 || fmt == 28);
    requests[fmt == 21]++;
    if (fail_create && (fmt == 28 || fail_create == 2))
        return -1;
    texture.refs = 1;
    texture.desc = (GDesc){fmt, 1, 0, 1, 0, 0, w, h};
    if (wrong_desc && fmt == 28)
        texture.desc.format = 21;
    *out = &texture;
    pitch = w * (fmt == 21 ? 4 : 1) + 16;
    return 0;
}
static GHR desc(void* t, u32 level, GDesc* d)
{
    HOST_CHECK(!level);
    *d = ((Obj*)t)->desc;
    return 0;
}
static GHR lock(void* t, u32 level, FSLocked* out, const void* r, u32 flags)
{
    HOST_CHECK(!level && !flags && !locked);
    if (fail_lock)
        return -1;
    const int* rect = r;
    int bpp = texture.desc.format == 21 ? 4 : 1;
    HOST_CHECK(rect[2] - rect[0] == (int)target_tile && rect[3] - rect[1] == (int)target_tile && rect[0] >= 0 &&
           rect[3] <= (int)(12 * target_tile));
    locked = 1;
    out->bits = pixels + rect[1] * pitch + rect[0] * bpp;
    out->pitch = bad_pitch ? 1 : pitch;
    return 0;
}
static GHR unlock(void* t, u32 level)
{
    HOST_CHECK(!level && locked);
    locked = 0;
    return fail_unlock ? -1 : 0;
}
#include "font_sdf_cache.inc"
int main(void)
{
    dv[9] = get_creation;
    dv[6] = get_api;
    dv[23] = create;
    av[8] = mode;
    av[10] = format;
    tv[17] = desc;
    tv[19] = lock;
    tv[20] = unlock;
    pixels = malloc(2048 * 8208);
    HOST_CHECK(pixels);
    u8 tile[6400];
    for (u32 i = 0; i < 6400; i++)
        tile[i] = (u8)(i * 17);
    void* f = 0;
    u32 bpp = 0;
    HOST_CHECK(fs_cache_a8_supported(&dev) && query_usage == 0x20000 && api.refs == 1);
    fail_format = 1;
    HOST_CHECK(!fs_cache_a8_supported(&dev) && api.refs == 1);
    fail_format = 0;
    for (int use = 0; use <= 1; use++)
    {
        HOST_CHECK(fs_cache_create(&dev, &f, &bpp, use) && bpp == (use ? 1 : 4));
        memset(pixels, 0x7e, 1024 * pitch);
        HOST_CHECK(fs_cache_upload(f, bpp, 143, tile) == 1);
        for (u32 y = 0; y < 1024; y++)
            for (u32 x = 0; x < (u32)pitch; x++)
            {
                u8 want = 0x7e;
                if (y >= 880 && y < 960 && x >= 880 * bpp && x < 960 * bpp)
                {
                    u32 i = (y - 880) * 80 + (x - 880 * bpp) / bpp;
                    want = bpp == 1 || x % 4 == 3 ? tile[i] : 255;
                }
                HOST_CHECK(pixels[y * pitch + x] == want);
            }
        HOST_CHECK(!fs_cache_upload(f, bpp, 144, tile) && !fs_cache_upload(f, 2, 0, tile));
        bad_pitch = 1;
        HOST_CHECK(!fs_cache_upload(f, bpp, 0, tile) && !locked);
        bad_pitch = 0;
        fail_lock = 1;
        HOST_CHECK(!fs_cache_upload(f, bpp, 0, tile) && !locked);
        fail_lock = 0;
        fail_unlock = 1;
        HOST_CHECK(fs_cache_upload(f, bpp, 0, tile) == -1 && !locked);
        fail_unlock = 0;
        ms_release(&f);
    }
    fail_create = 1;
    HOST_CHECK(fs_cache_create(&dev, &f, &bpp, 1) && bpp == 4);
    ms_release(&f);
    fail_create = 0;
    wrong_desc = 1;
    HOST_CHECK(fs_cache_create(&dev, &f, &bpp, 1) && bpp == 4);
    ms_release(&f);
    wrong_desc = 0;
    fail_create = 2;
    HOST_CHECK(!fs_cache_create(&dev, &f, &bpp, 1) && !f && !bpp);
    HOST_CHECK(api.refs == 1 && !texture.refs && !locked);
    fail_create = 0;
    target_size = 2048;
    target_tile = 112;
    u8 wide[12544];
    for (u32 i = 0; i < 12544; i++)
        wide[i] = (u8)(i * 17);
    for (int use = 0; use <= 1; use++)
    {
        HOST_CHECK(fs_cache_create_size(&dev, &f, &bpp, use, 2048) && bpp == (use ? 1 : 4));
        memset(pixels, 0x7e, 2048 * pitch);
        HOST_CHECK(fs_cache_upload_size(f, bpp, 143, wide, 112) == 1);
        for (u32 y = 0; y < 2048; y++)
            for (u32 x = 0; x < (u32)pitch; x++)
            {
                u8 want = 0x7e;
                if (y >= 1232 && y < 1344 && x >= 1232 * bpp && x < 1344 * bpp)
                {
                    u32 i = (y - 1232) * 112 + (x - 1232 * bpp) / bpp;
                    want = bpp == 1 || x % 4 == 3 ? wide[i] : 255;
                }
                HOST_CHECK(pixels[y * pitch + x] == want);
            }
        HOST_CHECK(!fs_cache_upload_size(f, bpp, 143, wide, 111));
        ms_release(&f);
    }
    HOST_CHECK(api.refs == 1 && !texture.refs && !locked);
    free(pixels);
    puts("A8 filtering capability, RGBA fallback, descriptor rejection, padded pitch, tile isolation, lock/unlock "
         "failures PASS");
}
