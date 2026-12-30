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
#include "skin_mask_core.inc"
#include "skin_palette_write.inc"
#include "material_ranges.inc"
#include "material_generation.inc"
#define BASE 0x10000u
static unsigned char mem[8192];
static int readmem(unsigned int a, void* out, unsigned int n)
{
    if (a < BASE || a - BASE > sizeof mem || n > sizeof mem - (a - BASE))
        return 0;
    memcpy(out, mem + (a - BASE), n);
    return 1;
}
static void put(unsigned off, unsigned v)
{
    memcpy(mem + off, &v, 4);
}
static unsigned bank(unsigned int p)
{
    return p == BASE + 128 ? 0 : p == BASE + 144 ? 55 : p == BASE + 160 ? 6 : ~0u;
}
static void palette(unsigned off, unsigned entries, unsigned data)
{
    put(off, 0x20000);
    put(off + 4, 4);
    put(off + 8, entries);
    put(off + 12, BASE + data);
}
int main(void)
{
    unsigned i, j, g, serial, prior, counts[10], cases = 0;
    MGWrite* w;
    MTScan s = {0};
    put(0, BASE + 64);
    put(4, 1);
    put(8, 0);
    put(80, BASE + 112);
    palette(112, 256, 1024);
    palette(128, 64, 2048);
    palette(144, 32, 2304);
    palette(160, 160, 2432);
    for (i = 0; i < 640; i++)
        mem[2432 + i] = (unsigned char)(13 * i + 1);
    for (i = 0; i < 256; i++)
        mem[2048 + i] = (unsigned char)(7 * i + 3);
    for (i = 0; i < 128; i++)
        mem[2304 + i] = (unsigned char)(9 * i + 5);
    mg_reset();
    HOST_CHECK(mg_register(readmem, BASE) == 1);
    prior = mg_find(BASE + 112)->serial;
    for (i = 0; i < 257; i++)
    {
        put(192, BASE + 128);
        put(196, 256 - i);
        put(200, 0);
        put(204, BASE + 128);
        put(208, i);
        put(212, 0);
        w = mg_begin(readmem, 3, BASE + 112, BASE + 192, 128, 0, 64, 2, bank);
        HOST_CHECK(w);
        memcpy(mem + 1024 + 512, mem + 2048, 256);
        HOST_CHECK(mg_finish(readmem, w, &g) && g == SK_ORGANIC);
        cases++;
    }
    w = mg_begin(readmem, 0, BASE + 112, BASE + 144, 160, 0, 32, 0, bank);
    HOST_CHECK(w);
    memcpy(mem + 1024 + 640, mem + 2304, 128);
    HOST_CHECK(mg_finish(readmem, w, &g) && g == SK_CAST);
    w = mg_begin(readmem, 0, BASE + 112, BASE + 160, 32, 0, 64, 0, bank);
    HOST_CHECK(w);
    memcpy(mem + 1024 + 128, mem + 2432, 256);
    HOST_CHECK(mg_finish(readmem, w, &g) && g == SK_HAIR);
    w = mg_begin(readmem, 2, BASE + 112, BASE + 144, 128, 0, 32, 0, bank);
    HOST_CHECK(w);
    for (i = 0; i < 32; i++)
        mem[1024 + 512 + 4 * i + 3] = mem[2304 + 4 * i + 3];
    HOST_CHECK(mg_finish(readmem, w, &g) && g == SK_ORGANIC);
    for (i = 0; i < 256; i++)
        mem[4096 + i] = (unsigned char)i;
    s.collection = BASE;
    s.palette = BASE + 112;
    s.indices = BASE + 4096;
    s.w = s.h = 16;
    HOST_CHECK(mg_histogram(readmem, &s, counts, &serial) && serial == prior && counts[0] == 128 && counts[1] == 32 &&
           counts[2] == 32 && counts[3] == 64);
    for (i = 0; i < 1024; i++)
    {
        w = mg_begin(readmem, 0, BASE + 112, BASE + 128, 128, 0, 64, 0, bank);
        HOST_CHECK(w);
        memcpy(mem + 1024 + 512, mem + 2048, 256);
        mem[1024 + i] ^= 1;
        HOST_CHECK(!mg_finish(readmem, w, &g));
        for (j = 0; j < 256; j++)
            HOST_CHECK(!mg_find(BASE + 112)->value.tags.groups[j]);
        mem[1024 + i] ^= 1;
        cases++;
    }
    w = mg_begin(readmem, 0, BASE + 112, BASE + 128, 128, 0, 64, 0, bank);
    HOST_CHECK(w);
    memcpy(mem + 1024 + 512, mem + 2048, 256);
    HOST_CHECK(mg_finish(readmem, w, &g));
    mem[1024] ^= 1;
    HOST_CHECK(mg_histogram(readmem, &s, counts, &serial) && counts[0] == 256);
    mem[1024] ^= 1;
    w = mg_begin(readmem, 0, BASE + 112, BASE + 128, 128, 0, 64, 0, bank);
    HOST_CHECK(w);
    mg_drop(BASE);
    HOST_CHECK(!mg_histogram(readmem, &s, counts, &serial));
    HOST_CHECK(mg_register(readmem, BASE) == 1 && mg_find(BASE + 112)->serial != prior);
    memcpy(mem + 1024 + 512, mem + 2048, 256);
    HOST_CHECK(!mg_finish(readmem, w, &g));
    HOST_CHECK(mg_histogram(readmem, &s, counts, &serial) && counts[0] == 256);
    put(124, BASE + 5120);
    HOST_CHECK(!mg_histogram(readmem, &s, counts, &serial));
    HOST_CHECK(!mg_find(BASE + 112));
    mg_reset();
    HOST_CHECK(!mg_find(BASE + 112));
    printf("%u exact write/corruption cases; collection reuse, raw changes, family histogram and high-byte "
           "preservation PASS\n",
           cases);
    return 0;
}
