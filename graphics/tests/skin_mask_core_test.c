#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <stdio.h>
#include <string.h>
#include "skin_mask_core.inc"
int main(void)
{
    SKPalette a, b, p;
    unsigned i, j, k, t, n = 0;
    unsigned char idx[256], pal[1024], rgba[1024], mask[16 * 67];
    const unsigned ends[] = {6, 13, 20, 27, 34, 41, 48, 55, 58, 64, 71, 78};
    const unsigned sizes[] = {64, 160, 16, 16, 16, 16, 16, 16, 32, 32, 16, 16};
    SKProjection alternate = {{SK_BROWS, SK_MOUSTACHE, SK_CAST_SUB, SK_CAST_CAM}};
    SKProjection bad = {{SK_HAIR, SK_HAIR, 0, 0}};
    HOST_CHECK(sk_projection_valid(&alternate) && !sk_projection_valid(&bad));
    for (i = 0; i < 80; i++)
        for (j = 0; j <= 256; j++)
        {
            for (k = 0; k < 12 && i >= ends[k]; k++)
            {
            }
            HOST_CHECK(sk_bank_class(i, j) == (k < 12 && j == sizes[k] ? SK_GROUP(k) : 0));
            n++;
        }
    for (i = 0; i <= 12; i++)
        for (j = 0; j <= 12; j++)
            for (t = 0; t <= 256; t++)
            {
                unsigned x = i < 12 ? SK_GROUP(i) : 0, y = j < 12 ? SK_GROUP(j) : 0;
                sk_init(&a, 16, x);
                sk_init(&b, 16, y);
                sk_init(&p, 256, 0);
                HOST_CHECK(sk_blend2(&p, 12, &a, 0, &b, 0, 16, t));
                HOST_CHECK(p.groups[12] == (x && y ? (x | y) : 0) && p.groups[28] == 0);
                n++;
            }
    for (i = 0; i <= SK_ALL; i++)
    {
        unsigned want = 4;
        if (i == SK_ORGANIC)
            want = 0;
        else if (i == SK_CAST)
            want = 1;
        else if (i == SK_HAIR)
            want = 2;
        else if (i && !(i & ~SK_EYES))
            want = 3;
        HOST_CHECK(sk_channel(i, &sk_default_projection) == want);
        n++;
    }
    sk_init(&p, 256, 0);
    sk_init(&a, 64, SK_ORGANIC);
    sk_init(&b, 32, SK_CAST);
    HOST_CHECK(sk_copy(&p, 128, &a, 0, 64));
    HOST_CHECK(sk_copy(&p, 160, &b, 0, 32));
    HOST_CHECK(sk_high_copy(&p, 128, &b, 0, 32) && p.groups[128] == SK_ORGANIC);
    HOST_CHECK(sk_copy(&p, 129, &p, 128, 64) && p.groups[161] == SK_CAST);
    HOST_CHECK(!sk_copy(&p, 240, &a, 0, 32) && p.groups[128] == 0);
    for (i = 0; i < 256; i++)
    {
        idx[i] = (unsigned char)i;
        p.groups[i] = (unsigned short)(i < 12 ? SK_GROUP(i) : 0);
        for (j = 0; j < 4; j++)
            pal[4 * i + j] = (unsigned char)(i * 17 + j * 31);
    }
    memcpy(rgba, pal, 1024);
    memset(mask, 0x39, sizeof mask);
    HOST_CHECK(sk_mask(&p, 1, idx, 256, pal, 1024, rgba, 1024, 16, 16, mask, sizeof mask, 67));
    for (i = 0; i < 256; i++)
    {
        unsigned ch = sk_channel(p.groups[i], &sk_default_projection), phys[] = {2, 1, 0, 3};
        for (j = 0; j < 4; j++)
            HOST_CHECK(mask[(i / 16) * 67 + (i % 16) * 4 + j] == (ch < 4 && j == phys[ch] ? 255 : 0));
    }
    for (i = 0; i < 16; i++)
        for (j = 64; j < 67; j++)
            HOST_CHECK(mask[i * 67 + j] == 0x39);
    HOST_CHECK(sk_mask_project(&p, &alternate, 1, idx, 256, pal, 1024, rgba, 1024, 16, 16, mask, sizeof mask, 67));
    HOST_CHECK(mask[4 * 2 + 2] == 255 && mask[4 * 11 + 1] == 255 && mask[4 * 9] == 255 && mask[4 * 10 + 3] == 255);
    for (i = 0; i < 1024; i++)
    {
        rgba[i] ^= 1;
        memset(mask, 0x39, sizeof mask);
        HOST_CHECK(!sk_mask(&p, 1, idx, 256, pal, 1024, rgba, 1024, 16, 16, mask, sizeof mask, 67));
        for (j = 0; j < sizeof mask; j++)
            HOST_CHECK(mask[j] == 0x39);
        rgba[i] ^= 1;
        n++;
    }
    HOST_CHECK(!sk_mask_project(&p, &bad, 1, idx, 256, pal, 1024, rgba, 1024, 16, 16, mask, sizeof mask, 67));
    HOST_CHECK(!sk_mask(&p, 0, idx, 256, pal, 1024, rgba, 1024, 16, 16, mask, sizeof mask, 67));
    HOST_CHECK(!sk_mask(&p, 1, idx, 256, pal, 1024, rgba, 1024, 16, 16, mask, sizeof mask, 63));
    printf("%u bank/blend/projection/corruption cases PASS\n", n);
    return 0;
}
