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
#include "material_scratch.inc"
#define BASE 0x10000u
static unsigned char mem[16384];
static unsigned int scratch[2] = {BASE + 128, BASE + 144}, family_slot, n, group;
static int readmem(unsigned int a, void* out, unsigned int len)
{
    if (a == 0xd53560u && len == 8)
    {
        memcpy(out, scratch, 8);
        return 1;
    }
    if (a < BASE || a - BASE > sizeof mem || len > sizeof mem - (a - BASE))
        return 0;
    memcpy(out, mem + (a - BASE), len);
    return 1;
}
static void put(unsigned off, unsigned v)
{
    memcpy(mem + off, &v, 4);
}
static unsigned bank(unsigned p)
{
    return p == BASE + 160 ? family_slot : p == BASE + 176 ? family_slot + 1 : ~0u;
}
static void palette(unsigned off, unsigned entries, unsigned data)
{
    put(off, 0x1020000);
    put(off + 4, 4);
    put(off + 8, entries);
    put(off + 12, BASE + data);
}
static void desc(unsigned a, unsigned b, unsigned weight)
{
    put(192, a);
    put(196, 256 - weight);
    put(200, 0);
    put(204, b);
    put(208, weight);
    put(212, 0);
}
static void blend(unsigned dst, unsigned a, unsigned b, unsigned count, unsigned weight)
{
    for (unsigned i = 0; i < count * 4; i++)
        mem[dst + i] = (unsigned char)(((256 - weight) * mem[a + i] + weight * mem[b + i]) >> 8);
}
static const unsigned sites[3][3] = {
    {0x54023b, 0x5402d0, 0x540345}, {0x540473, 0x5404e4, 0x54052c}, {0x540685, 0x540715, 0x540789}};
static const unsigned starts[] = {96, 176, 192};
static void setup(unsigned family, unsigned slot)
{
    unsigned i;
    memset(mem, 0, sizeof mem);
    mg_reset();
    mst_clear();
    scratch[0] = BASE + 128;
    scratch[1] = BASE + 144;
    n = family == 0 ? 160 : 16;
    family_slot = slot;
    group = sk_bank_class(slot, n);
    put(0, BASE + 64);
    put(4, 1);
    put(80, BASE + 112);
    palette(112, 256, 1024);
    palette(128, 256, 2048);
    palette(144, 256, 3072);
    palette(160, n, 4096);
    palette(176, n, 5120);
    for (i = 0; i < 1024; i++)
    {
        mem[2048 + i] = (unsigned char)(i * 7 + 3);
        mem[3072 + i] = (unsigned char)(i * 17 + 1);
        mem[4096 + i] = (unsigned char)(i * 11 + 4);
        mem[5120 + i] = (unsigned char)(i * 13 + 9);
    }
    HOST_CHECK(mg_register(readmem, BASE) == 1);
}
static int stage(unsigned family, unsigned step, unsigned frame, unsigned weight, int corrupt, int reverse)
{
    MGWrite* w;
    unsigned g, dst, start, a, b, ad, bd;
    if (step < 2)
    {
        dst = step ? 144 : 128;
        start = 0;
        a = 160;
        b = 176;
        ad = 4096;
        bd = 5120;
    }
    else
    {
        dst = 112;
        start = starts[family];
        a = reverse ? 144 : 128;
        b = reverse ? 128 : 144;
        ad = reverse ? 3072 : 2048;
        bd = reverse ? 2048 : 3072;
    }
    desc(BASE + a, BASE + b, weight);
    w = mst_begin(readmem, sites[family][step], frame, 3, BASE + dst, BASE + 192, start, 0, n, 2, bank);
    HOST_CHECK(w);
    unsigned data = step == 0 ? 2048 : step == 1 ? 3072 : 1024 + start * 4;
    blend(data, ad, bd, n, weight);
    if (corrupt)
        mem[data] ^= 1;
    return mst_finish(readmem, w, &g);
}
static unsigned classified(unsigned family)
{
    unsigned i, found = 0;
    MGEntry* e = mg_find(BASE + 112);
    HOST_CHECK(e);
    for (i = 0; i < 256; i++)
    {
        unsigned t = e->value.tags.groups[i];
        if (i >= starts[family] && i < starts[family] + n)
        {
            if (t)
            {
                HOST_CHECK(t == group);
                found++;
            }
        }
        else
            HOST_CHECK(!t);
    }
    return found;
}
int main(void)
{
    unsigned f, w, rev, cases = 0;
    const unsigned slots[] = {6, 13, 20, 27, 34, 41};
    for (f = 0; f < 6; f++)
        for (w = 0; w <= 256; w++)
            for (rev = 0; rev < 2; rev++)
            {
                unsigned family = f < 2 ? f : 2;
                setup(family, slots[f]);
                HOST_CHECK(stage(family, 0, 0x30000, w, 0, 0));
                HOST_CHECK(stage(family, 1, 0x30000, 256 - w, 0, 0));
                HOST_CHECK(stage(family, 2, 0x30000, w, 0, rev));
                HOST_CHECK(classified(family) == n && !mst.phase);
                cases++;
            }
    for (f = 0; f < 3; f++)
    {
        setup(f, slots[f]);
        HOST_CHECK(stage(f, 1, 0x30000, 128, 0, 0));
        HOST_CHECK(stage(f, 2, 0x30000, 128, 0, 0));
        HOST_CHECK(!classified(f));
        setup(f, slots[f]);
        HOST_CHECK(!stage(f, 0, 0x30000, 128, 1, 0));
        HOST_CHECK(stage(f, 1, 0x30000, 128, 0, 0));
        HOST_CHECK(stage(f, 2, 0x30000, 128, 0, 0));
        HOST_CHECK(!classified(f));
        setup(f, slots[f]);
        HOST_CHECK(stage(f, 0, 0x30000, 128, 0, 0));
        HOST_CHECK(stage(f, 1, 0x30000, 128, 0, 0));
        mem[2048] ^= 1;
        HOST_CHECK(stage(f, 2, 0x30000, 128, 0, 0));
        HOST_CHECK(!classified(f));
        setup(f, slots[f]);
        HOST_CHECK(stage(f, 0, 0x30000, 128, 0, 0));
        HOST_CHECK(stage(f, 1, 0x30000, 128, 0, 0));
        HOST_CHECK(stage(f, 2, 0x30004, 128, 0, 0));
        HOST_CHECK(!classified(f));
        setup(f, slots[f]);
        HOST_CHECK(stage(f, 0, 0x30000, 128, 0, 0));
        HOST_CHECK(stage(f, 1, 0x30000, 128, 0, 0));
        mst_clear();
        HOST_CHECK(stage(f, 2, 0x30000, 128, 0, 0));
        HOST_CHECK(!classified(f));
        setup(f, slots[f]);
        HOST_CHECK(stage(f, 0, 0x30000, 128, 0, 0));
        HOST_CHECK(stage(f, 1, 0x30000, 128, 0, 0));
        HOST_CHECK(!stage(f, 2, 0x30000, 128, 1, 0));
        HOST_CHECK(!classified(f));
    }
    printf("%u exact two-stage scratch blend chains; missing, corrupt, mismatched frame, reset and final failure cases "
           "PASS\n",
           cases);
    return 0;
}
