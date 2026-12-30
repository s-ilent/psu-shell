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
#include "../modules/highfps/csd_clock.h"
int main(void)
{
    unsigned n = 0, rates[] = {90, 120, 144, 165, 180, 240};
    float out;
    BCSClockReceipt r = {1, 2, 3, 4, 5, 10, 10, 11, 0, 100, 1, 60, 1.0f / 60.0f, 0}, bad;
    for (unsigned j = 0; j < sizeof(rates) / sizeof(*rates); j++)
        for (unsigned i = 1; i < rates[j]; i++)
        {
            double p = (double)i / rates[j];
            HOST_CHECK(bcsd_sample(&r, p, &out) && out == (float)(10 + p));
            n++;
            bad = r;
            bad.speed = -1;
            bad.next = 9;
            HOST_CHECK(bcsd_sample(&bad, p, &out) && out == (float)(10 - p));
            n++;
        }
#define REJECT(field, value)                                                                                           \
    do                                                                                                                 \
    {                                                                                                                  \
        bad = r;                                                                                                       \
        bad.field = value;                                                                                             \
        out = 123;                                                                                                     \
        HOST_CHECK(!bcsd_sample(&bad, .5, &out) && out == 123);                                                            \
        n++;                                                                                                           \
    } while (0)
    REJECT(scene, 0);
    REJECT(resource, 0);
    REJECT(workspace, 0);
    REJECT(frame, 0);
    REJECT(generation, 0);
    REJECT(blocked, 1);
    REJECT(evaluated, NAN);
    REJECT(previous, 9);
    REJECT(next, 10);
    REJECT(next, 12);
    REJECT(lower, 10);
    REJECT(upper, 11);
    REJECT(speed, 0);
    REJECT(speed, INFINITY);
    REJECT(delta, 0);
    REJECT(delta, -1);
    REJECT(resource_rate, 0);
    REJECT(resource_rate, NAN);
    HOST_CHECK(!bcsd_sample(&r, 0, &out) && !bcsd_sample(&r, 1, &out) && !bcsd_sample(&r, NAN, &out) &&
           !bcsd_sample(0, .5, &out) && !bcsd_sample(&r, .5, 0));
    n += 5;
    printf("%u CSD clock receipt cases passed\n", n);
    return 0;
}
