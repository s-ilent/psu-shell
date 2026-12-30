#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef uint8_t u8;
typedef uint32_t u32;
#define COUNT(x) (sizeof(x) / sizeof((x)[0]))
static u8* image;
static size_t size;
static u32 writes, failed_stage;
static u32 loc[6], length[6];
static u8 patched[6][32];
static int match(u32 va, const u8* b, u32 n)
{
    return va >= 0x400000 && va - 0x400000 + n <= size && !memcmp(image + va - 0x400000, b, n);
}
static void encode_u32(u8* b, u32 v)
{
    for (int i = 0; i < 4; i++)
        b[i] = (u8)(v >> (i * 8));
}
static int stage_patch(u32 va, const u8* b, u32 n)
{
    if (writes == failed_stage)
        return 0;
    HOST_CHECK(writes < 6 && n <= 32);
    loc[writes] = va;
    length[writes] = n;
    memcpy(patched[writes++], b, n);
    return 1;
}
#include "../profiles/clementine_render.inc"
int main(int argc, char** argv)
{
    HOST_CHECK(argc == 2);
    FILE* f = fopen(argv[1], "rb");
    HOST_CHECK(f);
    fseek(f, 0, SEEK_END);
    size = ftell(f);
    rewind(f);
    image = malloc(size);
    HOST_CHECK(image && fread(image, 1, size, f) == size);
    fclose(f);
    u32 targets[] = {0x10000000, 0x10001000, 0x10002000, 0x10003000, 0x10004000, 0x10005000};
    failed_stage = 99;
    HOST_CHECK(prepare_clementine_render(targets) == 1 && writes == 6);
    for (u32 i = 0; i < 6; i++)
    {
        u32 p = clementine_render_sites[i].prefix_size, delta = 0;
        HOST_CHECK(loc[i] == clementine_render_sites[i].va && length[i] == clementine_render_sites[i].size);
        HOST_CHECK(!memcmp(patched[i], clementine_render_sites[i].prefix, p) && patched[i][p] == 0xe8);
        for (u32 j = 0; j < 4; j++)
            delta |= (u32)patched[i][p + 1 + j] << (j * 8);
        HOST_CHECK(loc[i] + p + 5 + delta == targets[i]);
        for (u32 j = p + 5; j < length[i]; j++)
            HOST_CHECK(patched[i][j] == 0x90);
    }
    u32 mutations = 0;
    for (u32 i = 0; i < COUNT(clementine_render_guards); i++)
        for (u32 j = 0; j < clementine_render_guards[i].size; j++)
        {
            u8* b = image + clementine_render_guards[i].va - 0x400000 + j;
            *b ^= 1;
            writes = 0;
            HOST_CHECK(prepare_clementine_render(targets) == -1 && writes == 0);
            *b ^= 1;
            mutations++;
        }
    for (u32 i = 0; i < 6; i++)
        for (u32 j = 0; j < clementine_render_sites[i].size; j++)
        {
            u8* b = image + clementine_render_sites[i].va - 0x400000 + j;
            *b ^= 1;
            writes = 0;
            HOST_CHECK(prepare_clementine_render(targets) == -1 && writes == 0);
            *b ^= 1;
            mutations++;
        }
    for (u32 i = 0; i < 6; i++)
    {
        writes = 0;
        failed_stage = i;
        HOST_CHECK(prepare_clementine_render(targets) == -1 && writes == i);
    }
    printf("6 adapters, %zu guards, %u individual byte mutations, 6 stage failures PASS\n",
           COUNT(clementine_render_guards), mutations);
    free(image);
    return 0;
}
