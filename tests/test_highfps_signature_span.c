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
typedef uint8_t u8;
#define PATCH_MAX_BYTES 32u
static u8 image[256];
static u32 failed_address, records;
static int image_range(u32 a, u32 n)
{
    return n && a >= 0x1000u && n <= sizeof image && a - 0x1000u <= sizeof image - n;
}
static int match(u32 a, const u8* s, u32 n)
{
    u32 i;
    HOST_CHECK(n <= PATCH_MAX_BYTES && image_range(a, n));
    for (i = 0; i < n; i++)
        if (image[a - 0x1000u + i] != s[i])
        {
            failed_address = a + i;
            return 0;
        }
    ++records;
    return 1;
}
static void plan_note_failure(u32 addr)
{
    failed_address = addr;
}
static u32 plan_span_limit(void)
{
    return PATCH_MAX_BYTES;
}
#include "../modules/highfps/signature_span.h"
int main(void)
{
    u8 sig[168];
    u32 i;
    for (i = 0; i < sizeof sig; i++)
        image[i] = sig[i] = (u8)i;
    HOST_CHECK(b_match_dependency(0x1000, sig, sizeof sig) && records == 6);
    for (i = 0; i < sizeof sig; i++)
    {
        records = 0;
        image[i] ^= 1;
        HOST_CHECK(!b_match_dependency(0x1000, sig, sizeof sig) && failed_address == 0x1000 + i && records == i / 32);
        image[i] ^= 1;
    }
    HOST_CHECK(!b_match_dependency(0x1000, sig, 0) && !b_match_dependency(0xfffffff0u, sig, 32) &&
           !b_match_dependency(0x10ffu, sig, 2));
    puts("bounded dependency signatures: 168 mutation positions, chunk bounds and range guards PASS");
    return 0;
}
