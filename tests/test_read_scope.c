#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <limits.h>
#include <stdio.h>
#include "../modules/highfps/read_scope.h"
static unsigned calls, protection = 4, state = 0x1000, fail;
static int query(unsigned a, BPoseMem* m)
{
    ++calls;
    if (fail)
        return 0;
    *m = (BPoseMem){a & ~4095u, 0, 0, 4096, state, protection, 0};
    return 1;
}
int main(void)
{
    BReadScope s;
    unsigned cases = 0;
    for (unsigned j = 0; j < 256; j++)
    {
        b_read_begin(&s);
        calls = 0;
        protection = 4;
        state = 0x1000;
        for (unsigned k = 0; k < 256; k++)
        {
            HOST_CHECK(b_read_scoped(&s, query, 0x20000 + j * 4 + k * 4, 4));
            cases++;
        }
        HOST_CHECK(calls == 1);
        HOST_CHECK(!b_read_scoped(&s, query, 0x20fff, 2) && calls == 1);
        protection = 0x104;
        b_read_begin(&s);
        HOST_CHECK(!b_read_scoped(&s, query, 0x20000, 4) && calls == 2);
        HOST_CHECK(!b_read_scoped(&s, query, 0x20004, 4) && calls == 3);
        protection = 4;
        state = 0x2000;
        HOST_CHECK(!b_read_scoped(&s, query, 0x20000, 4));
        state = 0x1000;
        fail = 1;
        HOST_CHECK(!b_read_scoped(&s, query, 0x20000, 4));
        fail = 0;
        b_read_begin(&s);
        calls = 0;
        for (unsigned k = 0; k < 5; k++)
            HOST_CHECK(b_read_scoped(&s, query, 0x30000 + k * 4096, 4));
        HOST_CHECK(calls == 5);
        HOST_CHECK(b_read_scoped(&s, query, 0x30000, 4) && calls == 6);
        unsigned before = calls;
        HOST_CHECK(!b_read_scoped(&s, query, UINT_MAX, 2));
        HOST_CHECK(!b_read_scoped(&s, query, 0, 4));
        HOST_CHECK(!b_read_scoped(&s, query, 1, 0));
        HOST_CHECK(calls == before);
        cases += 12;
    }
    BPoseMem m = {0x20000, 0, 0, 4096, 0x1000, 2, 0};
    HOST_CHECK(b_read_access(&m, 0x20000, 4, 0) && !b_read_access(&m, 0x20000, 4, 1));
    printf("%u scoped read validation cases PASS\n", cases);
    return 0;
}
