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
#include <limits.h>
typedef uint32_t u32;
#include "../core/controller_rumble.h"
int main(void)
{
    unsigned n = 0;
    for (int force = -10000; force <= 10000; force++)
    {
        unsigned short prev = 0;
        for (unsigned scale = 0; scale <= 100; scale++)
        {
            unsigned short a = ca_rumble_amplitude(force, scale);
            double expected = (force < 0 ? -force : force) * 65535.0 * scale / 1000000.;
            double error = a - expected;
            HOST_CHECK(error >= -1 && error <= 1 && a >= prev);
            prev = a;
            n++;
        }
    }
    HOST_CHECK(ca_rumble_amplitude(INT_MIN, 100) == 65535 && ca_rumble_amplitude(INT_MAX, 101) == 65535);
    HOST_CHECK(ca_rumble_amplitude(0, 100) == 0 && ca_rumble_amplitude(10000, 0) == 0);
    printf("%u force/strength combinations, signed saturation, monotonic gain PASS\n", n);
}
