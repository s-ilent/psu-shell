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
#include "../modules/highfps/read_scope.h"
/* Model, material, particle and skeletal preflight span patterns. The mock
   represents protection/region boundaries, not Windows timing. */
static unsigned calls, guard;
static int query(unsigned a, BPoseMem* m)
{
    ++calls;
    if (a < 0x10000 || a >= 0x20000)
        return 0;
    unsigned base = a & ~4095u;
    *m = (BPoseMem){base, 0x10000, 4, 4096, 0x1000, base == guard ? 0x104u : 4u, 0};
    return 1;
}
static int direct(unsigned a, unsigned n)
{
    BPoseMem m;
    return b_read_span(a, n) && query(a, &m) && b_read_access(&m, a, n, 0);
}
int main(void)
{
    const unsigned lengths[][6] = {{56, 64, 0},
                                   {8, 24, 32, 32, 0},
                                   {40, 280, 0},
                                   {88, 280, 40, 0},
                                   {52, 20, 48, 144, 40, 0},
                                   {52, 48, 64, 64, 144, 0},
                                   {56, 144, 64, 64, 64, 0}};
    unsigned cases = 0, before = 0, after = 0;
    for (unsigned g = 0; g < 17; g++)
        for (unsigned p = 0; p < 7; p++)
            for (unsigned i = 0; i < 256; i++)
            {
                BReadScope s;
                b_read_begin(&s);
                guard = g ? 0x10000 + (g - 1) * 4096 : 0;
                for (unsigned j = 0; j < 6 && lengths[p][j]; j++)
                {
                    unsigned a = 0x10000 + ((i * 257 + (i % 4 ? j * 32 : j * 4096)) % 65536);
                    calls = 0;
                    int x = direct(a, lengths[p][j]);
                    before += calls;
                    calls = 0;
                    int y = b_read_scoped(&s, query, a, lengths[p][j]);
                    after += calls;
                    HOST_CHECK(x == y);
                    cases++;
                }
            }
    BReadScope s;
    guard = 0;
    b_read_begin(&s);
    calls = 0;
    HOST_CHECK(b_read_scoped(&s, query, 0x10100, 56));
    HOST_CHECK(b_read_scoped(&s, query, 0x10200, 64));
    HOST_CHECK(calls == 1);
    guard = 0x10000;
    b_read_begin(&s);
    HOST_CHECK(!b_read_scoped(&s, query, 0x10100, 56));
    HOST_CHECK(calls == 2);
    printf("%u callback-span equivalence checks; %u direct vs %u scoped mock queries; fresh guard rejection PASS\n",
           cases, before, after);
    return 0;
}
