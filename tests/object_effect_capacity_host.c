/* Mapped PE test of actual startup transaction; only memory writer is mocked. */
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
#include <sys/mman.h>
typedef unsigned int u32;
typedef unsigned char u8;
#define COUNT(x) (sizeof(x) / sizeof((x)[0]))
static u32 failed_address, journal_count, writes;
static int write_patch(u32 site, const u8* bytes, u32 n)
{
    memcpy((void*)(uintptr_t)site, bytes, n);
    ++writes;
    return 1;
}
static int rollback_patches(void)
{
    abort();
}
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wint-to-pointer-cast"
#include "../core/patch_plan.inc"
#pragma clang diagnostic pop
#include "../graphics/features/object_effect_capacity.inc"
static void reset(void)
{
    plan_reset();
    image_base = 0x400000;
    image_size = 0xab0000;
    plan_feature = 15;
    writes = 0;
}
int main(int argc, char** argv)
{
    HOST_CHECK(argc == 2);
    const size_t size = 0xab0000;
    u8* image =
        mmap((void*)0x400000, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    HOST_CHECK(image == (void*)0x400000);
    u8 *original = malloc(size), *expected = malloc(size);
    HOST_CHECK(original && expected);
    FILE* f = fopen(argv[1], "rb");
    HOST_CHECK(f && fread(original, 1, size, f) == size);
    HOST_CHECK(fgetc(f) == EOF);
    fclose(f);
    const u32 capacities[] = {128, 256, 512};
    for (u32 i = 0; i < COUNT(capacities); ++i)
    {
        memcpy(image, original, size);
        memcpy(expected, original, size);
        reset();
        HOST_CHECK(prepare_object_effect_capacity(capacities[i]));
        HOST_CHECK(plan_count == (i ? 1 : 0));
        HOST_CHECK(!writes && !memcmp(image, original, size));
        if (i)
        {
            HOST_CHECK(plan[0].site == 0x50c894 && plan[0].length == 4);
            encode_u32(expected + 0x50c894 - image_base, capacities[i]);
        }
        else
            HOST_CHECK(!verified_count);
        HOST_CHECK(commit_plan() == 1 && writes == (i ? 1 : 0) && !memcmp(image, expected, size));
    }
    memcpy(image, original, size);
    reset();
    HOST_CHECK(!prepare_object_effect_capacity(1024) && !plan_count && !verified_count);
    HOST_CHECK(prepare_object_effect_capacity(512));
    u32 count = verified_count, guards[64], lens[64];
    HOST_CHECK(count < COUNT(guards));
    for (u32 i = 0; i < count; ++i)
    {
        guards[i] = verified[i].site;
        lens[i] = verified[i].length;
    }
    unsigned rejected = 0;
    for (u32 i = 0; i < count; ++i)
        for (u32 j = 0; j < lens[i]; ++j)
        {
            memcpy(image, original, size);
            image[guards[i] + j - image_base] ^= 1;
            reset();
            HOST_CHECK(!prepare_object_effect_capacity(512) && !writes && !plan_count);
            ++rejected;
        }
    memcpy(image, original, size);
    reset();
    HOST_CHECK(prepare_object_effect_capacity(256));
    image[0x50c568 - image_base] ^= 1;
    HOST_CHECK(commit_plan() == -1 && !writes);
    memcpy(image, original, size);
    reset();
    HOST_CHECK(prepare_object_effect_capacity(256));
    plan_feature = 8;
    HOST_CHECK(check_u32(0x50c894, 128));
    HOST_CHECK(commit_plan() == -1 && !writes && conflict_feature == 8);
    printf("Object effect capacity: 3 presets, %u byte mutation rejections, disabled parity, stale and cross-owner "
           "guards PASS\n",
           rejected);
    free(expected);
    free(original);
    munmap(image, size);
    return 0;
}
