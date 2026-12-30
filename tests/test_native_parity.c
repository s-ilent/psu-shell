#include <stdint.h>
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
typedef uint32_t u32;
#include "../modules/highfps/native_motion.h"
static u32 a[B_NATIVE_BONES * 16], b[B_NATIVE_BONES * 16];
static unsigned cases;
static void check(u32 n)
{
    u32 changed;
    int old = bn_diff(a, b, n, &changed) && !changed;
    HOST_CHECK(old == bn_same_local(a, b, n));
    old = bn_matrix_diff(a, b, n, &changed) && !changed;
    HOST_CHECK(old == bn_same_matrix(a, b, n));
    cases += 2;
}
int main(void)
{
    static const u32 vals[] = {0,           0x80000000u, 1,           0x80000001u, 0x3f800000u, 0xbf800000u,
                               0x7f7fffffu, 0xff7fffffu, 0x7f800000u, 0xff800000u, 0x7fc00000u, 0xffc00001u};
    check(0);
    check(B_NATIVE_BONES + 1);
    for (u32 i = 0; i < sizeof(vals) / sizeof(vals[0]); i++)
        for (u32 j = 0; j < sizeof(vals) / sizeof(vals[0]); j++)
            for (u32 k = 0; k < 32; k++)
            {
                a[k] = vals[i];
                b[k] = vals[j];
                check(2);
                a[k] = b[k] = 0;
            }
    for (u32 i = 0; i < B_NATIVE_BONES * 16; i++)
    {
        a[i] = 0x7fc00000u;
        b[i] = a[i];
        check(B_NATIVE_BONES);
        a[i] = 0x80000000u;
        b[i] = 0;
        check(B_NATIVE_BONES);
        a[i] = 0;
    }
    puts("native parity: finite equality, padding, signed zero, nonfinite and size guards PASS");
    printf("%u differential decisions\n", cases);
    return 0;
}
