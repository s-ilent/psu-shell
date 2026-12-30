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
#include "../core/trace_samples.h"
#include "../modules/highfps/glyph_tags.h"
static unsigned table[4096 * 6], seen[2048][6], used, n;
static unsigned rng = 91823;
static unsigned next(void)
{
    rng = rng * 1664525u + 1013904223u;
    return rng;
}
static int old_take(const unsigned* k, unsigned words, unsigned cap, unsigned limit)
{
    unsigned i, j;
    for (i = 0; i < n; i++)
    {
        for (j = 0; j < words; j++)
            if (seen[i][1 + j] != k[j])
                break;
        if (j == words)
            break;
    }
    if (i == n)
    {
        if (n == cap)
            return 0;
        for (j = 0; j < words; j++)
            seen[i][1 + j] = k[j];
        n++;
    }
    if (seen[i][0] >= limit)
        return 0;
    seen[i][0]++;
    return 1;
}
static unsigned test_table(unsigned slots, unsigned words, unsigned cap, unsigned limit)
{
    unsigned cases = 0, key[5], keys[2049][5];
    memset(table, 0, sizeof table);
    memset(seen, 0, sizeof seen);
    n = used = 0;
    for (unsigned i = 0; i <= cap; i++)
        for (unsigned j = 0; j < words; j++)
            keys[i][j] = i ? next() : 0;
    for (unsigned i = 0; i <= cap; i++)
    {
        HOST_CHECK(trace_sample_take(table, slots, words, keys[i], cap, &used, limit) ==
               old_take(keys[i], words, cap, limit));
        cases++;
    }
    HOST_CHECK(n == cap && used == n);
    for (unsigned i = 0; i < 100000; i++)
    {
        unsigned q = next() % (cap + 1);
        memcpy(key, keys[q], words * 4);
        if (i % 11 == 0)
            key[words - 1] ^= 0x80000000u;
        HOST_CHECK(trace_sample_take(table, slots, words, key, cap, &used, limit) == old_take(key, words, cap, limit));
        HOST_CHECK(used == n);
        cases++;
    }
    for (unsigned i = 0; i < cap; i++)
        for (unsigned j = 0; j <= limit; j++)
        {
            HOST_CHECK(trace_sample_take(table, slots, words, keys[i], cap, &used, limit) ==
                   old_take(keys[i], words, cap, limit));
            cases++;
        }
    /* Force a collision chain at low occupancy, including zero key. */
    memset(table, 0, sizeof table);
    memset(seen, 0, sizeof seen);
    n = used = 0;
    unsigned want = trace_key_hash((unsigned[5]){0}, words) & (slots - 1), found = 0;
    memset(key, 0, sizeof key);
    for (unsigned i = 0; found < 64; i++)
    {
        key[0] = i;
        if ((trace_key_hash(key, words) & (slots - 1)) != want)
            continue;
        HOST_CHECK(trace_sample_take(table, slots, words, key, cap, &used, limit) == old_take(key, words, cap, limit));
        found++;
        cases++;
    }
    HOST_CHECK(used == 64);
    return cases;
}
int main(void)
{
    unsigned samples = test_table(1024, 1, 512, 1) + test_table(4096, 5, 2048, 6), cases = 0, buf[65];
    unsigned char a[260];
    for (unsigned bytes = 0; bytes <= 256; bytes++)
        for (unsigned offset = 0; offset < 4; offset++)
        {
            unsigned char* src = a + offset;
            for (unsigned i = 0; i < bytes; i++)
                src[i] = (unsigned char)next();
            memset(buf, 0xa5, sizeof buf);
            b_tag_save(buf, src, bytes);
            HOST_CHECK(b_tag_equal(buf, src, bytes));
            HOST_CHECK(buf[(bytes + 3) / 4] == 0xa5a5a5a5u);
            for (unsigned i = 0; i < bytes; i++)
                for (unsigned bit = 0; bit < 8; bit++)
                {
                    src[i] ^= 1u << bit;
                    HOST_CHECK(!b_tag_equal(buf, src, bytes));
                    src[i] ^= 1u << bit;
                    cases++;
                }
            HOST_CHECK(b_tag_equal(buf, src, bytes));
            cases++;
        }
    printf("%u exact diagnostic sample decisions, %u glyph tag mutation cases PASS\n", samples, cases);
    return 0;
}
