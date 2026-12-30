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
typedef int GHR;
#define COUNT(a) (sizeof(a) / sizeof((a)[0]))
#define GM(o, n, T) ((T)(*(void***)(o))[n])
typedef GHR (*Gout)(void*, void*);
typedef GHR (*Gobj)(void*, u32, void**);
typedef GHR (*Gbind)(void*, u32, void*);
typedef GHR (*Gget)(void*, u32, u32*);
typedef GHR (*Gset)(void*, u32, u32);
typedef GHR (*Gget2)(void*, u32, u32, u32*);
typedef GHR (*Gset2)(void*, u32, u32, u32);
typedef GHR (*GBConst)(void*, u32, const float*, u32);
typedef struct
{
    int refs;
} O;
static O tex[2] = {{1}, {1}}, sh[4] = {{1}, {1}, {1}, {1}}, geom = {1};
static struct S
{
    void *texture[16], *vs, *ps;
    float vc[256], pc[256];
    u32 ss[16][16], alpha;
} s, original;
static void *vt[111], **device = vt;
static unsigned reads, writes, fail_read, fail_write;
static void ms_release(void** p)
{
    if (*p)
    {
        HOST_CHECK(((O*)*p)->refs > 1);
        ((O*)*p)->refs--;
        *p = 0;
    }
}
static int readfail(void)
{
    return ++reads == fail_read;
}
static int writefail(void)
{
    return ++writes == fail_write;
}
static GHR borrow(void* p, void** out)
{
    if (readfail())
        return -1;
    *out = p;
    if (p)
        ((O*)p)->refs++;
    return 0;
}
static GHR gettex(void* d, u32 slot, void** out)
{
    return borrow(s.texture[slot], out);
}
static GHR getvs(void* d, void* out)
{
    return borrow(s.vs, out);
}
static GHR getps(void* d, void* out)
{
    return borrow(s.ps, out);
}
static GHR settex(void* d, u32 slot, void* p)
{
    if (writefail())
        return -1;
    s.texture[slot] = p;
    return 0;
}
static GHR setvs(void* d, void* p)
{
    if (writefail())
        return -1;
    s.vs = p;
    return 0;
}
static GHR setps(void* d, void* p)
{
    if (writefail())
        return -1;
    s.ps = p;
    return 0;
}
static GHR getvc(void* d, u32 i, const float* p, u32 n)
{
    if (readfail())
        return -1;
    memcpy((void*)p, s.vc + 4 * i, 16 * n);
    return 0;
}
static GHR getpc(void* d, u32 i, const float* p, u32 n)
{
    if (readfail())
        return -1;
    memcpy((void*)p, s.pc + 4 * i, 16 * n);
    return 0;
}
static GHR setvc(void* d, u32 i, const float* p, u32 n)
{
    if (writefail())
        return -1;
    memcpy(s.vc + 4 * i, p, 16 * n);
    return 0;
}
static GHR setpc(void* d, u32 i, const float* p, u32 n)
{
    if (writefail())
        return -1;
    memcpy(s.pc + 4 * i, p, 16 * n);
    return 0;
}
static GHR getrs(void* d, u32 i, u32* p)
{
    HOST_CHECK(i == 15);
    if (readfail())
        return -1;
    *p = s.alpha;
    return 0;
}
static GHR setrs(void* d, u32 i, u32 v)
{
    HOST_CHECK(i == 15);
    if (writefail())
        return -1;
    s.alpha = v;
    return 0;
}
static GHR getss(void* d, u32 i, u32 k, u32* p)
{
    if (readfail())
        return -1;
    *p = s.ss[i][k];
    return 0;
}
static GHR setss(void* d, u32 i, u32 k, u32 v)
{
    if (writefail())
        return -1;
    s.ss[i][k] = v;
    return 0;
}
#include "soft_particle_state.inc"
static void reset(unsigned lit, unsigned nulls, unsigned matching)
{
    memset(&s, 0, sizeof s);
    s.vs = nulls ? 0 : &sh[0];
    s.ps = nulls ? 0 : &sh[1];
    s.texture[4] = nulls ? 0 : &tex[0];
    s.texture[5] = nulls ? 0 : &tex[1];
    s.alpha = 1;
    for (u32 i = 0; i < 256; i++)
        s.vc[i] = i + 1, s.pc[i] = i + 2;
    for (u32 i = 0; i < 16; i++)
        for (u32 j = 0; j < 16; j++)
            s.ss[i][j] = 8 + i + j;
    if (matching)
        for (u32 i = 0; i < COUNT(sp_sampler); i++)
            s.ss[lit ? 5 : 4][sp_sampler[i][0]] = sp_sampler[i][1];
    original = s;
    reads = writes = fail_read = fail_write = 0;
}
static void refs(void)
{
    for (int i = 0; i < 2; i++)
        HOST_CHECK(tex[i].refs == 1);
    for (int i = 0; i < 4; i++)
        HOST_CHECK(sh[i].refs == 1);
    HOST_CHECK(geom.refs == 1);
}
static void restored(void)
{
    HOST_CHECK(!memcmp(&s, &original, sizeof s));
    refs();
}
int main(void)
{
    vt[64] = gettex;
    vt[65] = settex;
    vt[93] = getvs;
    vt[92] = setvs;
    vt[108] = getps;
    vt[107] = setps;
    vt[95] = getvc;
    vt[94] = setvc;
    vt[110] = getpc;
    vt[109] = setpc;
    vt[58] = getrs;
    vt[57] = setrs;
    vt[68] = getss;
    vt[69] = setss;
    float vc[28] = {0}, pc[8] = {0};
    unsigned rc = 0, wc = 0, restore_cases = 0;
    for (unsigned lit = 0; lit < 2; lit++)
        for (unsigned nulls = 0; nulls < 2; nulls++)
            for (unsigned match = 0; match < 2; match++)
            {
                reset(lit, nulls, match);
                SPChange c = {0};
                HOST_CHECK(sp_change_begin(&device, &c, lit, &sh[2], &sh[3], vc, pc, &geom));
                unsigned nr = reads, nw = writes;
                HOST_CHECK(nw == (lit ? 4 : 5) + (match ? 0 : 8));
                HOST_CHECK(s.texture[lit ? 5 : 4] == &geom && s.ps == &sh[3]);
                if (lit)
                    HOST_CHECK(!s.alpha && s.vs == original.vs && !memcmp(s.pc + 240, pc, 32));
                else
                    HOST_CHECK(s.alpha == 1 && s.vs == &sh[2] && !memcmp(s.vc, vc, 112) && !memcmp(s.pc, pc, 16));
                for (unsigned i = 0; i < COUNT(sp_sampler); i++)
                    HOST_CHECK(s.ss[lit ? 5 : 4][sp_sampler[i][0]] == sp_sampler[i][1]);
                HOST_CHECK(sp_change_end(&device, &c));
                restored();
                for (unsigned i = 1; i <= nr; i++)
                {
                    reset(lit, nulls, match);
                    memset(&c, 0, sizeof c);
                    fail_read = i;
                    HOST_CHECK(!sp_change_begin(&device, &c, lit, &sh[2], &sh[3], vc, pc, &geom) && !c.active && !writes);
                    restored();
                    rc++;
                }
                for (unsigned i = 1; i <= nw; i++)
                {
                    reset(lit, nulls, match);
                    memset(&c, 0, sizeof c);
                    fail_write = i;
                    HOST_CHECK(!sp_change_begin(&device, &c, lit, &sh[2], &sh[3], vc, pc, &geom) && c.active);
                    HOST_CHECK(sp_change_end(&device, &c));
                    restored();
                    wc++;
                }
                for (unsigned i = 1; i <= nw; i++)
                {
                    reset(lit, nulls, match);
                    memset(&c, 0, sizeof c);
                    HOST_CHECK(sp_change_begin(&device, &c, lit, &sh[2], &sh[3], vc, pc, &geom));
                    fail_write = writes + i;
                    HOST_CHECK(!sp_change_end(&device, &c) && !c.active);
                    refs();
                    restore_cases++;
                }
            }
    printf("8 modes, %u read failures, %u bind failures, %u restore failures PASS\n", rc, wc, restore_cases);
    return 0;
}
