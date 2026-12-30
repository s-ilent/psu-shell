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
#include <string.h>
#include <time.h>
typedef uint8_t u8;
typedef uint32_t u32;
#include "../modules/upload_mark.inc"
static u32 reference(u8* bits, u32 start, u32 length)
{
    u32 n = 0;
    for (u32 j = 0; j < length; j++)
    {
        u32 k = start + j;
        u8 b = (u8)(1u << (k & 7));
        if (!(bits[k >> 3] & b))
        {
            bits[k >> 3] |= b;
            n++;
        }
    }
    return n;
}
static u32 rng = 1234567;
static u32 next(void)
{
    rng = rng * 1664525u + 1013904223u;
    return rng;
}
int main(void)
{
    u8 a[128], b[128];
    u32 checks = 0;
    for (u32 v = 0; v < 256; v++)
        for (u32 start = 0; start <= 32; start++)
            for (u32 len = 0; len <= 32 - start; len++)
            {
                memset(a, v, sizeof a);
                memcpy(b, a, sizeof a);
                HOST_CHECK(gu_mark_span(a, start, len) == reference(b, start, len) && !memcmp(a, b, sizeof a));
                checks++;
            }
    for (u32 i = 0; i < 100000; i++)
    {
        if (!(i % 32))
        {
            memset(a, 0, sizeof a);
            memset(b, 0, sizeof b);
        }
        u32 start = next() % 1024, len = next() % (1025 - start);
        HOST_CHECK(gu_mark_span(a, start, len) == reference(b, start, len) && !memcmp(a, b, sizeof a));
        checks++;
    }
    printf("%u exact bitmap/count comparisons PASS\n", checks);
    static u8 x[131072];
    volatile u32 sum = 0;
    clock_t t = clock();
    for (u32 i = 0; i < 128; i++)
    {
        memset(x, 0, sizeof x);
        sum += reference(x, 0, 1048576);
    }
    double old = (double)(clock() - t) / CLOCKS_PER_SEC;
    t = clock();
    for (u32 i = 0; i < 128; i++)
    {
        memset(x, 0, sizeof x);
        sum += gu_mark_span(x, 0, 1048576);
    }
    double fast = (double)(clock() - t) / CLOCKS_PER_SEC;
    HOST_CHECK(sum == 268435456u);
    printf("128 MiB coverage marking: reference %.3f s, grouped %.3f s (%.2fx)\n", old, fast, old / fast);
    return 0;
}
