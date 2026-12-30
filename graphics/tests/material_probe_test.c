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
#include "material_probe_core.inc"
#define BASE 0x10000u
static unsigned char mem[8192];
static unsigned reads, read_bytes;
static int readmem(unsigned int a, void* out, unsigned int n)
{
    if (a < BASE || a - BASE > sizeof mem || n > sizeof mem - (a - BASE))
        return 0;
    reads++;
    read_bytes += n;
    memcpy(out, mem + (a - BASE), n);
    return 1;
}
static void put(unsigned off, unsigned v)
{
    memcpy(mem + off, &v, 4);
}
int main(void)
{
    MTScan s, prior, desc;
    unsigned i, j, desc_reads, desc_bytes;
    put(0, BASE + 64);
    put(4, 1);
    put(8, BASE + 128);
    put(64, 0x02000000);
    put(68, 16);
    put(72, 16);
    put(80, BASE + 256);
    put(84, BASE + 2048);
    put(128 + 8, BASE + 320);
    put(128 + 12, 1);
    put(128 + 28, BASE + 400);
    put(128 + 32, BASE + 404);
    put(256, 0x20000);
    put(260, 4);
    put(264, 256);
    put(268, BASE + 512);
    put(320, 1);
    put(324, BASE + 432);
    put(464, 0x12345678);
    put(400, 1088);
    put(404, BASE + 3072);
    for (i = 0; i < 256; i++)
    {
        mem[2048 + i] = (unsigned char)i;
        for (j = 0; j < 4; j++)
            mem[512 + 4 * i + j] = (unsigned char)(i * 13 + j * 31);
        memcpy(mem + 3072 + 4 * i, mem + 512 + 4 * i, 4);
    }
    reads = read_bytes = 0;
    HOST_CHECK(mt_describe(readmem, BASE, 0, &desc));
    desc_reads = reads;
    desc_bytes = read_bytes;
    HOST_CHECK(desc.bytes == 1024 && !desc.unique && !desc.index_hash && !desc.palette_hash && !desc.expanded_hash);
    reads = read_bytes = 0;
    HOST_CHECK(mt_scan(readmem, BASE, 0, &s) && s.unique == 256 && s.bytes == 1024 && s.texture == 0x12345678 &&
           s.w == 16 && s.h == 16);
    prior = s;
    HOST_CHECK(desc_reads == 8 && reads == 12 && desc_bytes < read_bytes);
    HOST_CHECK(!memcmp(&desc, &s, 11 * sizeof(unsigned)));
    for (i = 0; i < 1024; i++)
    {
        mem[3072 + i] ^= 1;
        HOST_CHECK(!mt_scan(readmem, BASE, 0, &s) && !memcmp(&s, &prior, sizeof s));
        mem[3072 + i] ^= 1;
    }
    put(64, 0x02000001);
    HOST_CHECK(!mt_scan(readmem, BASE, 0, &s));
    put(64, 0x02000000);
    put(400, 1087);
    HOST_CHECK(!mt_scan(readmem, BASE, 0, &s));
    put(400, 1088);
    put(268, 0xffffff00);
    HOST_CHECK(!mt_scan(readmem, BASE, 0, &s));
    put(268, BASE + 512);
    put(68, 4096);
    put(72, 4096);
    HOST_CHECK(!mt_scan(readmem, BASE, 0, &s));
    put(68, 16);
    put(72, 16);
    HOST_CHECK(!mt_scan(readmem, BASE, 1, &s));
    HOST_CHECK(!mt_scan(readmem, 0xfffffffcu, 0, &s));
    HOST_CHECK(mt_scan(readmem, BASE, 0, &s) && !memcmp(&s, &prior, sizeof s));
    puts("1024 corrupt expansions rejected; native layout, dimensions, address overflow, format and parity PASS");
}
