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
typedef uint32_t u32;
#include "world_ao_policy.inc"
#include "geometry_batch_policy.inc"
int main(void)
{
    u32 e[130] = {0};
    unsigned checks = 0;
    for (u32 n = 2; n <= 65; n++)
    {
        for (u32 i = 0; i < n - 1; i++)
        {
            e[2 * i] = (i * 4) << 16;
            e[2 * i + 1] = (i % 17) | ((i % 16) << 16);
        }
        e[2 * n - 2] = 0xff;
        e[2 * n - 1] = 0x11;
        HOST_CHECK(rp_batch_decl(e, n, 1));
        checks++;
        for (u32 i = 0; i < n - 1; i++)
        {
            u32 a = e[2 * i], b = e[2 * i + 1];
            e[2 * i] |= 1;
            HOST_CHECK(!rp_batch_decl(e, n, 1));
            e[2 * i] = a;
            e[2 * i + 1] |= 0x100;
            HOST_CHECK(!rp_batch_decl(e, n, 1));
            e[2 * i + 1] = b;
            e[2 * i + 1] = (b & ~255u) | 17;
            HOST_CHECK(!rp_batch_decl(e, n, 1));
            e[2 * i + 1] = b;
            checks += 3;
        }
        HOST_CHECK(!rp_batch_decl(e, n, 0) && !rp_batch_decl(e, n, 2) && !rp_batch_decl(e, n, 0x40000001u) &&
               !rp_batch_decl(e, n, 0x80000001u));
        checks += 4;
        e[2 * n - 2] = 0;
        HOST_CHECK(!rp_batch_decl(e, n, 1));
        e[2 * n - 2] = 0xff;
        e[2 * n - 1] = 0;
        HOST_CHECK(!rp_batch_decl(e, n, 1));
        checks += 2;
    }
    HOST_CHECK(!rp_batch_decl(e, 0, 1) && !rp_batch_decl(e, 1, 1) && !rp_batch_decl(e, 66, 1) && !rp_batch_decl(0, 2, 1));
    checks += 4;
    for (u32 k = 0; k <= RP_KIND_COUNT; k++)
        for (u32 a = 0; a < 3; a++)
        {
            int expected = k < RP_KIND_COUNT && (!a || k == 2 || k == 5 || k == 8 || k == 10 || k == 11);
            HOST_CHECK(rp_batch_alpha_safe(k, a) == expected);
            checks++;
        }
    printf("%u stream, declaration and frequency contract checks PASS\n", checks);
    return 0;
}
