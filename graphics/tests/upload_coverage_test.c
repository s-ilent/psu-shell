#include <stdint.h>
#include <stdio.h>
#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <string.h>
typedef uint8_t u8;
typedef uint32_t u32;
#include "../modules/upload_coverage.inc"
static void mark(u8* b, u32 first, u32 n)
{
    for (u32 i = first; i < first + n; i++)
        b[i >> 3] |= (u8)(1u << (i & 7));
}
int main(void)
{
    u8 bits[32];
    u32 checks = 0;
    /* Exhaustive span comparisons, including misaligned ends and holes. */
    for (u32 hole = 0; hole <= 64; hole++)
    {
        memset(bits, 255, sizeof(bits));
        if (hole < 64)
            bits[hole >> 3] &= (u8) ~(1u << (hole & 7));
        for (u32 s = 0; s <= 65; s++)
            for (u32 n = 0; n <= 65; n++)
            {
                int want = s <= 64 && n <= 64 - s && (hole >= 64 || hole < s || hole - s >= n);
                HOST_CHECK(gu_covered_span(bits, 64, s, n) == want);
                checks++;
            }
    }
    /* Padded native vertex records: position/color/uv consume 24 of 32 bytes. */
    const u32 declaration[] = {0, 2, 0x000c0000, 0x000a0004, 0x00100000, 0x00050001, 0xff, 0x11};
    u32 decl[8];
    memset(bits, 0, sizeof(bits));
    for (u32 v = 0; v < 8; v++)
        mark(bits, v * 32, 24);
    HOST_CHECK(!gu_covered_span(bits, 256, 0, 256));
    HOST_CHECK(gu_covered_vertices(bits, 256, 0, 32, 8, declaration, 4));
    HOST_CHECK(gu_covered_vertices(bits, 256, 64, 32, 4, declaration, 4));
    for (u32 v = 0; v < 8; v++)
        for (u32 k = 0; k < 24; k++)
        {
            u32 j = v * 32 + k;
            bits[j >> 3] &= (u8) ~(1u << (j & 7));
            HOST_CHECK(!gu_covered_vertices(bits, 256, 0, 32, 8, declaration, 4));
            mark(bits, j, 1);
            checks++;
        }
    memcpy(decl, declaration, sizeof(decl));
    decl[2] |= 1;
    HOST_CHECK(!gu_covered_vertices(bits, 256, 0, 32, 8, decl, 4));
    memcpy(decl, declaration, sizeof(decl));
    decl[3] |= 0x100;
    HOST_CHECK(!gu_covered_vertices(bits, 256, 0, 32, 8, decl, 4));
    memcpy(decl, declaration, sizeof(decl));
    decl[5] = 17;
    HOST_CHECK(!gu_covered_vertices(bits, 256, 0, 32, 8, decl, 4));
    memcpy(decl, declaration, sizeof(decl));
    decl[4] = 0x001f0000;
    HOST_CHECK(!gu_covered_vertices(bits, 256, 0, 32, 8, decl, 4));
    HOST_CHECK(!gu_covered_vertices(bits, 256, 0, 32, 9, declaration, 4));
    HOST_CHECK(!gu_covered_vertices(bits, 256, 0, 32, 8, declaration, 3));
    HOST_CHECK(!gu_covered_span(bits, 256, 0xffffffffu, 1));
    printf("%u span and declared vertex byte mutation checks; padded records and malformed declarations PASS\n",
           checks);
    return 0;
}
