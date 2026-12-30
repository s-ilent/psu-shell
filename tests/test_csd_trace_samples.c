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
typedef uint32_t u32;
#include "../core/trace_samples.h"
#include "sampler.inc"
static unsigned old_keys[2048][6], old_count, checks, logged;
static unsigned keys[2049][5], rng = 0x12345678u;
static unsigned next(void)
{
    rng = rng * 1664525u + 1013904223u;
    return rng;
}
static int old_take(const unsigned* key)
{
    unsigned i;
    for (i = 0; i < old_count; i++)
        if (!memcmp(old_keys[i] + 1, key, 5 * sizeof(unsigned)))
            break;
    if (i == old_count)
    {
        if (old_count == 2048)
            return 0;
        memcpy(old_keys[i] + 1, key, 5 * sizeof(unsigned));
        old_count++;
    }
    if (old_keys[i][0] >= 4)
        return 0;
    old_keys[i][0]++;
    return 1;
}
static void take(const unsigned* key)
{
    int expected = old_take(key), actual = csd_sample_take(key[0], key[1], key[2], key[3], key[4]);
    HOST_CHECK(actual == expected);
    checks++;
    HOST_CHECK(csd_sample_count == old_count);
    checks++;
    logged += actual;
}
static void reset(void)
{
    memset(csd_samples, 0, sizeof csd_samples);
    memset(old_keys, 0, sizeof old_keys);
    csd_sample_count = old_count = logged = 0;
}
int main(void)
{
    /* Repeated native draw/update families with changing project identities. */
    for (unsigned i = 0; i < 2049; i++)
    {
        keys[i][0] = i ? 0x493707 + 5 * (i % 7) : 0;
        keys[i][1] = i ? 0x5736b6 + 4 * (i % 13) : 0;
        keys[i][2] = i ? (i % 4) * 0x10000004u : 0;
        keys[i][3] = i ? i % 3 : 0;
        keys[i][4] = i ? 0x10000000 + 64 * i : 0;
        take(keys[i]);
    }
    HOST_CHECK(csd_sample_count == 2048 && logged == 2048);
    checks++;
    for (unsigned i = 0; i < 200000; i++)
    {
        unsigned k[5];
        memcpy(k, keys[next() % 2049], sizeof k);
        if (i % 7 == 0)
            k[(i / 7) % 5] ^= 0x80000000u;
        take(k);
    }
    for (unsigned i = 0; i < 2049; i++)
        for (unsigned j = 0; j < 6; j++)
            take(keys[i]);
    HOST_CHECK(logged == 8192);
    checks++;
    unsigned hit_probes = 0, max_probe = 0;
    for (unsigned i = 0; i < 2048; i++)
    {
        unsigned slot = trace_key_hash(keys[i], 5) & 4095, probes = 1;
        while (memcmp(csd_samples + slot * 6 + 1, keys[i], 5 * sizeof(unsigned)))
        {
            slot = (slot + 1) & 4095;
            probes++;
            HOST_CHECK(probes <= 4096);
        }
        HOST_CHECK(csd_samples[slot * 6] == 4);
        checks++;
        hit_probes += probes;
        if (probes > max_probe)
            max_probe = probes;
    }
    printf("Synthetic full table: mean probes %.3f (legacy 1024.5), max %u\n", hit_probes / 2048.0, max_probe);
    /* Force a collision chain and independently vary each key component. */
    reset();
    unsigned collision[64][5], found = 0, key[5] = {0};
    unsigned bucket = trace_key_hash(key, 5) & 4095;
    for (unsigned i = 0; found < 64; i++)
    {
        key[4] = i;
        if ((trace_key_hash(key, 5) & 4095) != bucket)
            continue;
        memcpy(collision[found++], key, sizeof key);
        take(key);
    }
    for (unsigned i = 0; i < 64; i++)
        for (unsigned j = 0; j < 5; j++)
            take(collision[i]);
    HOST_CHECK(logged == 256);
    checks++;
    for (unsigned i = 0; i < 5; i++)
    {
        memset(key, 0, sizeof key);
        key[i] = 0xffffffffu;
        take(key);
    }
    HOST_CHECK(csd_sample_count == 69);
    checks++;
    printf("PASS: %u CSD diagnostic admission and count checks\n", checks);
    return 0;
}
