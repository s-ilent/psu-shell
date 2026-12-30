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
#include "skin_palette_write.inc"
int main(void)
{
    SKSnapshot a, b, p;
    unsigned char pa[256], pb[256], orig[1024], post[1024], idx[1] = {128}, pixel[4], mask[4];
    unsigned i, w, n = 0;
    for (i = 0; i < sizeof pa; i++)
    {
        pa[i] = (unsigned char)(3 * i + 7);
        pb[i] = (unsigned char)(11 * i + 29);
    }
    for (i = 0; i < sizeof orig; i++)
        orig[i] = (unsigned char)(i * 7 + 2);
    HOST_CHECK(sk_snapshot(&a, 64, sk_bank_class(0, 64), pa, 256));
    HOST_CHECK(sk_snapshot(&b, 32, sk_bank_class(55, 32), pb, 128));
    for (w = 0; w <= 256; w++)
    {
        HOST_CHECK(sk_snapshot(&p, 256, 0, orig, 1024));
        memcpy(post, orig, 1024);
        for (i = 0; i < 128; i++)
            post[160 * 4 + i] = (unsigned char)(((256 - w) * pb[i] + w * pb[i]) >> 8);
        HOST_CHECK(sk_verify_write(&p, 160, &b, 0, &b, 0, 32, w, 2, post, 1024));
        HOST_CHECK(p.tags.groups[160] == SK_CAST);
        n++;
        for (i = 0; i < 128; i++)
            post[128 * 4 + i] = (unsigned char)(((256 - w) * pa[i] + w * pb[i]) >> 8);
        HOST_CHECK(sk_verify_write(&p, 128, &a, 0, &b, 0, 32, w, 2, post, 1024));
        HOST_CHECK(p.tags.groups[128] == (SK_ORGANIC | SK_CAST));
        n++;
    }
    HOST_CHECK(sk_snapshot(&p, 256, 0, orig, 1024));
    memcpy(post, orig, 1024);
    memcpy(post + 512, pa, 128);
    HOST_CHECK(sk_verify_write(&p, 128, &a, 0, 0, 0, 32, 0, 0, post, 1024));
    HOST_CHECK(p.tags.groups[128] == SK_ORGANIC);
    for (i = 0; i < 32; i++)
        post[(128 + i) * 4 + 3] = pb[i * 4 + 3];
    HOST_CHECK(sk_verify_write(&p, 128, &b, 0, 0, 0, 32, 0, 1, post, 1024));
    HOST_CHECK(p.tags.groups[128] == SK_ORGANIC);
    memcpy(pixel, post + 512, 4);
    HOST_CHECK(sk_mask(&p.tags, 1, idx, 1, post, 1024, pixel, 4, 1, 1, mask, 4, 4));
    HOST_CHECK(mask[2] == 255 && !mask[0] && !mask[1] && !mask[3]);
    for (i = 0; i < 1024; i++)
    {
        HOST_CHECK(sk_snapshot(&p, 256, 0, orig, 1024));
        memcpy(post, orig, 1024);
        memcpy(post + 512, pa, 128);
        post[i] ^= 1;
        HOST_CHECK(!sk_verify_write(&p, 128, &a, 0, 0, 0, 32, 0, 0, post, 1024));
        for (unsigned k = 0; k < 256; k++)
            HOST_CHECK(!p.tags.groups[k]);
        n++;
    }
    HOST_CHECK(sk_snapshot(&p, 256, 0, orig, 1024));
    memcpy(post, orig, 1024);
    memcpy(post + 512, pa, 128);
    HOST_CHECK(sk_verify_write(&p, 128, &a, 0, 0, 0, 32, 0, 0, post, 1024));
    memmove(post + 516, post + 512, 128);
    HOST_CHECK(sk_verify_write(&p, 129, &p, 128, 0, 0, 32, 0, 0, post, 1024));
    HOST_CHECK(p.tags.groups[160] == SK_ORGANIC);
    sk_unknown(&p.tags, 128, 64);
    HOST_CHECK(!p.tags.groups[160]);
    printf("%u verified native palette arithmetic/corruption cases; alias, high-byte and mask chain PASS\n", n);
    return 0;
}
