/* Actual shared patch-plan code; only the final memory writer is mocked. */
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
#include <unistd.h>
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
#include "../graphics/features/native_quality_install.inc"
static int prepare_native_quality(u32 distance, u32 dof, u32 low)
{
    if (low != 0 && low != 36 && low != 48 && low != 64)
        return 0;
    return prepare_native_detail(distance, dof) && prepare_native_lod(0, low, 100);
}
static void reset(void)
{
    plan_reset();
    image_base = 0x400000;
    image_size = 0xab0000;
    plan_feature = 15;
    writes = 0;
}
static u32 word(u32 a)
{
    u32 n;
    memcpy(&n, (void*)(uintptr_t)a, 4);
    return n;
}
static float f32(u32 bits)
{
    float x;
    memcpy(&x, &bits, 4);
    return x;
}
int main(int argc, char** argv)
{
    HOST_CHECK(argc == 2 || argc == 3);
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
    const u32 distances[] = {100, 125, 150, 200}, dofs[] = {100, 125, 150}, lows[] = {0, 36, 48, 64};
    unsigned cases = 0;
    for (unsigned d = 0; d < COUNT(distances); ++d)
        for (unsigned k = 0; k < COUNT(dofs); ++k)
            for (unsigned l = 0; l < COUNT(lows); ++l)
            {
                memcpy(image, original, size);
                memcpy(expected, original, size);
                reset();
                HOST_CHECK(prepare_native_quality(distances[d], dofs[k], lows[l]));
                HOST_CHECK(plan_count == (d ? 12 : 0) + (k ? 1 : 0) + (l ? 1 : 0));
                HOST_CHECK(!writes && !memcmp(image, original, size));
                if (!d && !k && !l)
                    HOST_CHECK(!verified_count);
                for (unsigned i = 0; i < plan_count; ++i)
                {
                    HOST_CHECK(plan[i].feature == 15);
                    memcpy(expected + plan[i].site - image_base, plan[i].replacement, plan[i].length);
                }
                unsigned expected_writes = 0;
                for (u32 i = 0; i < plan_count; ++i)
                    expected_writes += 1 + ((plan[i].site & 4095u) + plan[i].length > 4096u);
                HOST_CHECK(commit_plan() == 1 && writes == expected_writes);
                HOST_CHECK(!memcmp(image, expected, size));
                for (unsigned i = 0; i < COUNT(nq_distance_sites); ++i)
                {
                    const u32 a = nq_distance_sites[i].site + nq_distance_sites[i].operand;
                    if (!d)
                        continue;
                    const u32 bits = nq_distance_sites[i].immediate ? word(a) : word(word(a));
                    HOST_CHECK(bits == nq_values[d][nq_distance_sites[i].index]);
                    HOST_CHECK(!memcmp((void*)(uintptr_t)nq_distance_sites[i].site, nq_distance_sites[i].sig,
                                   nq_distance_sites[i].operand));
                }
                if (k)
                    HOST_CHECK(word(word(0x49af5d)) == nq_values[k][0]);
                if (l)
                {
                    HOST_CHECK(image[0x4770b2 - image_base] == 0xbf && word(0x4770b3) == lows[l]);
                    HOST_CHECK(image[0x4770b7 - image_base] == 0x90);
                }
                HOST_CHECK(word(0x909994) == nq_values[0][0] && word(0x909aa4) == nq_values[0][1] &&
                       word(0x9099b0) == nq_values[0][2] && word(0x909a8c) == nq_values[0][3]);
                // Scene special override, native caps and pool inputs are untouched.
                HOST_CHECK(!memcmp(image + 0x54d72f - image_base, original + 0x54d72f - image_base, 8));
                HOST_CHECK(!memcmp(image + 0x4f32c0 - image_base, original + 0x4f32c0 - image_base, 0x43));
                HOST_CHECK(!memcmp(image + 0x4770a7 - image_base, original + 0x4770a7 - image_base, 6));
                HOST_CHECK(!memcmp(image + 0x4770bd - image_base, original + 0x4770bd - image_base, 8));
                ++cases;
            }
    // Each independent tweak must ignore signatures exclusively owned by the other.
    memcpy(image, original, size);
    reset();
    image[0x4770b2 - image_base] ^= 1;
    HOST_CHECK(prepare_native_detail(200, 150) && plan_count == 13);
    HOST_CHECK(commit_plan() == 1);
    memcpy(image, original, size);
    reset();
    image[0x534e94 - image_base] ^= 1;
    image[0x49af50 - image_base] ^= 1;
    HOST_CHECK(prepare_native_lod(0, 64, 100) && plan_count == 1);
    HOST_CHECK(commit_plan() == 1);
    puts("Independent detail and LOD signature isolation PASS");
    for (unsigned d = 0; d < 4; ++d)
    {
        HOST_CHECK(f32(nq_values[d][0]) == distances[d] / 100.f);
        HOST_CHECK(f32(nq_values[d][3]) == 15.f * distances[d]);
    }
    memcpy(image, original, size);
    reset();
    HOST_CHECK(!prepare_native_quality(201, 100, 0) && !plan_count);
    HOST_CHECK(!prepare_native_quality(100, 200, 0) && !plan_count);
    HOST_CHECK(!prepare_native_quality(100, 100, 65) && !plan_count);
    HOST_CHECK(prepare_native_quality(200, 150, 64));
    u32 guards[128], count = verified_count;
    HOST_CHECK(count < COUNT(guards));
    for (u32 i = 0; i < count; ++i)
        guards[i] = verified[i].site;
    unsigned rejected = 0;
    for (u32 i = 0; i < count; ++i)
    {
        memcpy(image, original, size);
        image[guards[i] - image_base] ^= 1;
        reset();
        HOST_CHECK(!prepare_native_quality(200, 150, 64) && !writes);
        ++rejected;
    }
    memcpy(image, original, size);
    reset();
    HOST_CHECK(prepare_native_quality(200, 150, 64));
    image[0x49d9a7 - image_base] ^= 1;
    HOST_CHECK(commit_plan() == -1 && !writes);
    memcpy(image, original, size);
    reset();
    HOST_CHECK(prepare_native_quality(200, 150, 64));
    plan_feature = 3;
    HOST_CHECK(match(0x534e96, (const u8*)0x534e96, 4));
    HOST_CHECK(commit_plan() == -1 && !writes && conflict_feature == 3);
    // Bounded high-LOD presets: verify native instruction replacements, stock caps,
    // and independent low-detail overrides across all legal combinations.
    const u32 highs[] = {0, 72, 80, 88};
    unsigned high_cases = 0, high_rejected = 0;
    for (u32 h = 0; h < COUNT(highs); ++h)
        for (u32 l = 0; l < COUNT(lows); ++l)
        {
            memcpy(image, original, size);
            reset();
            HOST_CHECK(prepare_native_lod(highs[h], lows[l], 100) && plan_count == (h ? 3 : 0) + (l ? 1 : 0));
            HOST_CHECK(!writes && !memcmp(image, original, size));
            HOST_CHECK(commit_plan() == 1);
            if (h)
            {
                HOST_CHECK(image[0x4770a7 - image_base] == 0xbe && word(0x4770a8) == highs[h]);
                HOST_CHECK(image[0x4770bd - image_base] == 0xba && word(0x4770be) == 96 - highs[h]);
                HOST_CHECK(image[0x4f32ce - image_base] == highs[h] && word(0x4f32d2) == highs[h]);
            }
            else
                HOST_CHECK(!memcmp(image + 0x4770a7 - image_base, original + 0x4770a7 - image_base, 6) &&
                       !memcmp(image + 0x4770bd - image_base, original + 0x4770bd - image_base, 8));
            if (l)
                HOST_CHECK(word(0x4770b3) == lows[l]);
            HOST_CHECK(!memcmp(image + 0x4f32de - image_base, original + 0x4f32de - image_base, 15));
            HOST_CHECK(!memcmp(image + 0x4f306b - image_base, original + 0x4f306b - image_base, 28));
            HOST_CHECK(!memcmp(image + 0x5424ea - image_base, original + 0x5424ea - image_base, 10));
            HOST_CHECK(!memcmp(image + 0x46d888 - image_base, original + 0x46d888 - image_base, 10));
            HOST_CHECK(!memcmp(image + 0x5421c3 - image_base, original + 0x5421c3 - image_base, 14));
            ++high_cases;
        }
    memcpy(image, original, size);
    reset();
    HOST_CHECK(!prepare_native_lod(96, 0, 100) && !plan_count);
    HOST_CHECK(prepare_native_lod(88, 0, 100));
    count = verified_count;
    for (u32 i = 0; i < count; ++i)
        guards[i] = verified[i].site;
    for (u32 i = 0; i < count; ++i)
    {
        memcpy(image, original, size);
        image[guards[i] - image_base] ^= 1;
        reset();
        HOST_CHECK(!prepare_native_lod(88, 0, 100) && !writes);
        ++high_rejected;
    }
    printf("Bounded high LOD: %u combinations, %u signature rejections, stock resource/list caps PASS\n", high_cases,
           high_rejected);
    printf("Native quality: %u option combinations, %u signature rejections, stale and cross-owner dependency guards "
           "PASS\n",
           cases, rejected);
    unsigned expanded = 0, expanded_rejected = 0;
    for (u32 h = 0; h < COUNT(highs); ++h)
        for (u32 l = 0; l < COUNT(lows); ++l)
        {
            memcpy(image, original, size);
            reset();
            HOST_CHECK(prepare_native_lod(highs[h], lows[l], 120) && plan_count == 43 + (h ? 3 : 0) + (l ? 1 : 0));
            HOST_CHECK(!writes && !memcmp(image, original, size));
            memcpy(expected, original, size);
            for (u32 i = 0; i < plan_count; ++i)
                memcpy(expected + plan[i].site - image_base, plan[i].replacement, plan[i].length);
            HOST_CHECK(commit_plan() == 1 && !memcmp(image, expected, size));
            HOST_CHECK(word(0x4f2b07) == 0x1398);
            if (h)
                HOST_CHECK(word(0x4770be) == 96 - highs[h]);
            else
                HOST_CHECK(!memcmp(image + 0x4770bd - image_base, original + 0x4770bd - image_base, 8));
            HOST_CHECK(image[0x4f306d - image_base] == 120 && image[0x4f32e3 - image_base] == 120);
            HOST_CHECK(word(0x4f32e7) == 120 && word(0x5424f0) == 96 && word(0x46d88e) == 96);
            HOST_CHECK(!memcmp(image + 0x5421c3 - image_base, original + 0x5421c3 - image_base, 14));
            ++expanded;
        }
    memcpy(image, original, size);
    reset();
    HOST_CHECK(!prepare_native_lod(0, 0, 128) && !plan_count);
    HOST_CHECK(prepare_native_lod(0, 0, 120));
    count = verified_count;
    HOST_CHECK(count < COUNT(guards));
    for (u32 i = 0; i < count; ++i)
        guards[i] = verified[i].site;
    for (u32 i = 0; i < count; ++i)
    {
        memcpy(image, original, size);
        image[guards[i] - image_base] ^= 1;
        reset();
        HOST_CHECK(!prepare_native_lod(0, 0, 120) && !writes);
        ++expanded_rejected;
    }
    memcpy(image, original, size);
    reset();
    HOST_CHECK(prepare_native_lod(0, 0, 120));
    image[0x541e79 - image_base] ^= 1;
    HOST_CHECK(commit_plan() == -1 && !writes);
    memcpy(image, original, size);
    reset();
    HOST_CHECK(prepare_native_lod(88, 64, 120) && commit_plan() == 1);
    if (argc == 3)
    {
        FILE* out = fopen(argv[2], "wb");
        HOST_CHECK(out && fwrite(image, 1, size, out) == size && !fclose(out));
    }
    printf("Expanded LOD: %u combinations, %u mutation rejections, full layout/stock transaction PASS\n", expanded,
           expanded_rejected);
    free(expected);
    free(original);
    munmap(image, size);
    return 0;
}
