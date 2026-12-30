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
#include <math.h>
#include "skin_mask_core.inc"
#include "material_ranges.inc"
int main(void)
{
    SKPalette p;
    MRLayout l, bad;
    unsigned i, j, k, c, s, n = 0, seen, want;
    unsigned char idx[16], pal[1024], rgba[64], mask[80], old[80];
    sk_init(&p, 256, 0);
    for (i = 1; i <= MR_N; i++)
        p.groups[i] = (unsigned short)mr_groups[i - 1];
    for (i = 0; i < 1024; i++)
        pal[i] = (unsigned char)(i * 13 + 2);
    for (s = 0; s < (1u << MR_N); s++)
    {
        memset(idx, 0, sizeof idx);
        want = 0;
        k = 0;
        for (i = 0; i < MR_N; i++)
            if (s & (1u << i))
            {
                idx[k++] = (unsigned char)(i + 1);
                want |= 1u << (i + 1);
            }
        for (i = 0; i < 16; i++)
            memcpy(rgba + 4 * i, pal + 4 * idx[i], 4);
        HOST_CHECK(mr_plan(&p, 1, idx, 16, 4, 4, &l));
        HOST_CHECK(mr_layout_valid(&l, &seen) && seen == want);
        if (k <= 4)
            for (c = 0; c < 4; c++)
                HOST_CHECK(l.count[c] <= 1);
        memset(mask, 0x39, sizeof mask);
        HOST_CHECK(mr_pack(&p, &l, 1, idx, 16, pal, 1024, rgba, 64, 4, 4, mask, 80, 20));
        for (i = 0; i < 16; i++)
            for (c = 0; c < 4; c++)
            {
                static const unsigned phys[] = {2, 1, 0, 3};
                float v = mask[(i / 4) * 20 + (i % 4) * 4 + phys[c]];
                for (j = 0; j < l.count[c]; j++)
                    HOST_CHECK(fabsf(mr_weight(v, l.count[c], j + 1) - (idx[i] == l.family[c][j] ? 1.f : 0.f)) < 1e-6f);
            }
        for (i = 0; i < 4; i++)
            for (j = 16; j < 20; j++)
                HOST_CHECK(mask[i * 20 + j] == 0x39);
        n++;
    }
    for (i = 1; i <= 3; i++)
        for (j = 0; j < i; j++)
            for (k = 0; k <= 256; k++)
            {
                float t = k / 256.f, v = mr_code(i, j) * (1 - t) + mr_code(i, j + 1) * t;
                for (c = 1; c <= i; c++)
                    HOST_CHECK(fabsf(mr_weight(v, i, c) - (c == j ? 1 - t : c == j + 1 ? t : 0)) < 2e-6f);
                n++;
            }
    HOST_CHECK(mr_weight(170, 3, 2) == 1); /* 85-to-255 midpoint false class: known limitation */
    HOST_CHECK(mr_family(SK_EYES) == 4 && mr_family(SK_ORGANIC | SK_HAIR) == 0);
    memcpy(old, mask, 80);
    rgba[0] ^= 1;
    HOST_CHECK(!mr_pack(&p, &l, 1, idx, 16, pal, 1024, rgba, 64, 4, 4, mask, 80, 20));
    HOST_CHECK(!memcmp(mask, old, 80));
    rgba[0] ^= 1;
    bad = l;
    bad.count[0] = 4;
    HOST_CHECK(!mr_pack(&p, &bad, 1, idx, 16, pal, 1024, rgba, 64, 4, 4, mask, 80, 20));
    HOST_CHECK(!mr_plan(&p, 0, idx, 16, 4, 4, &l));
    /* Keep existing one-hot projection available. */
    HOST_CHECK(sk_mask(&p, 1, idx, 16, pal, 1024, rgba, 64, 4, 4, mask, 80, 20));
    sk_clear(&p);
    sk_init(&p, 256, 0);
    HOST_CHECK(sk_unknown(&p, 0, 1));
    HOST_CHECK(sk_copy(&p, 0, &p, 0, 1));
    HOST_CHECK(sk_high_copy(&p, 0, &p, 0, 1));
    HOST_CHECK(sk_blend2(&p, 0, &p, 0, &p, 0, 1, 128));
    HOST_CHECK(sk_bank_class(0, 64) == SK_ORGANIC);
    printf("%u subset and adjacent-range interpolation cases PASS\n", n);
    return 0;
}
