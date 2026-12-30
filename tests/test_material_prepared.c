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
#include "../modules/highfps/material_curve.h"
#include "../modules/highfps/material_prepared.h"
static u32 keys[2][BMC_MAX_KEYS * 6], clip[5], tr[30], base[32], a[32], b[32];
static unsigned reads, cases, old_reads, new_reads;
static const u32* read_keys(u32 addr, u32 bytes)
{
    ++reads;
    return addr >= 1 && addr <= 2 && bytes <= sizeof keys[0] ? keys[addr - 1] : 0;
}
static void compare(u32 index, u32 stages)
{
    BMCPrepared p;
    reads = 0;
    int ready = bmc_prepare(&p, read_keys, clip, tr, index, stages);
    new_reads += reads;
    for (int j = -2; j <= 34; j++)
    {
        float time = j * .25f;
        reads = 0;
        int x = bmc_sample(read_keys, clip, tr, index, stages, base, time, a);
        old_reads += reads;
        reads = 0;
        int y = ready && bmc_prepared_sample(&p, base, time, b);
        HOST_CHECK(!reads && x == y);
        if (x)
            HOST_CHECK(bmc_eq(a, b, stages * 8));
        ++cases;
    }
}
int main(void)
{
    const u32 kinds[] = {2, 4, 16, 32};
    const u32 counts[] = {1, 2, 3, 16, 256};
    clip[0] = 0x10010;
    clip[1] = bmc_bits(-1);
    clip[2] = bmc_bits(9);
    clip[3] = 2;
    tr[10] = 0x1000;
    tr[12] = 0;
    base[0] = base[8] = 0x40000000;
    base[1] = 17;
    for (u32 kindidx = 0; kindidx < 4; kindidx++)
        for (u32 ci = 0; ci < 5; ci++)
            for (u32 ch = 1; ch <= 2; ch++)
            {
                u32 kind = kinds[kindidx], n = counts[ci], stride = kind == 16 ? 6 : kind == 32 ? 4 : ch + 1;
                tr[0] = ch == 1 ? 0x800000 : 0x1800000;
                tr[1] = 0x10000 | kind;
                tr[2] = 0;
                tr[3] = tr[5] = bmc_bits(-1);
                tr[4] = tr[6] = bmc_bits(9);
                tr[7] = n;
                tr[9] = 1;
                for (u32 i = 0; i < n; i++)
                {
                    keys[0][i * stride] = bmc_bits(i * 8.f / n);
                    for (u32 j = 1; j < stride; j++)
                        keys[0][i * stride + j] = bmc_bits((float)((i + j) % 13) - 6);
                    if (kind == 16)
                    {
                        keys[0][i * stride + 2] = bmc_bits(-2.f / n);
                        keys[0][i * stride + 4] = bmc_bits(2.f / n);
                    }
                }
                compare(0, 1);
                compare(1, 1);
                for (u32 i = 0; i < n * stride; i += 1 + n / 8)
                {
                    u32 saved = keys[0][i];
                    keys[0][i] = 0x7fc00000;
                    compare(0, 1);
                    keys[0][i] = saved;
                }
                if (n > 1)
                {
                    u32 saved = keys[0][stride];
                    keys[0][stride] = keys[0][0];
                    compare(0, 1);
                    keys[0][stride] = saved;
                }
                tr[10] = tr[0];
                tr[11] = tr[1];
                tr[12] = tr[2];
                tr[13] = tr[3];
                tr[14] = tr[4];
                tr[15] = tr[5];
                tr[16] = tr[6];
                tr[17] = tr[7];
                tr[19] = 1;
                compare(0, 1);
                tr[12] = 0x10000;
                compare(0, 2);
                tr[10] = 0x1000;
                tr[12] = 0;
                tr[9] = 3;
                compare(0, 1);
                tr[9] = 1;
            }
    printf("%u prepared/reference decisions and exact successful output comparisons PASS; %u old vs %u prepared key "
           "reads\n",
           cases, old_reads, new_reads);
    return 0;
}
