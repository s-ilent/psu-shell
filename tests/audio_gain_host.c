#include "../audio/prototype/gain.h"
#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <math.h>
#include <stdio.h>
int main(void)
{
    unsigned checked = 0;
    for (unsigned p = 0; p <= 100; p++)
    {
        HOST_CHECK(psu_gain_table[p] == (p ? (int)round(2000 * log10(p / 100.0)) : -10000));
        for (int v = -10000; v <= 0; v++)
        {
            int32_t a = psu_audio_gain(v, p);
            HOST_CHECK(a >= -10000 && a <= v);
            if (p == 0 || v == -10000)
                HOST_CHECK(a == -10000);
            if (p == 100)
                HOST_CHECK(a == v);
            if (p)
                HOST_CHECK(a >= psu_audio_gain(v, p - 1));
            if (v > -10000)
                HOST_CHECK(a >= psu_audio_gain(v - 1, p));
            ++checked;
        }
    }
    HOST_CHECK(psu_audio_gain(-300, 50) == -902);
    HOST_CHECK(psu_audio_gain(-300, 101) == -300);
    HOST_CHECK(psu_audio_gain(1, 0) == 1);
    HOST_CHECK(psu_audio_gain(INT32_MIN, 50) == INT32_MIN);
    HOST_CHECK(psu_audio_gain(INT32_MAX, 50) == INT32_MAX);
    printf("%u gain combinations PASS\n", checked);
}
