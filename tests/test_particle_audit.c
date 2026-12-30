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
#include "../modules/highfps/particle_audit.h"
static BPAEntry h[BPA_CAP];
int main(void)
{
    BPAStats s = {0};
    BPAKey k = {1, 2, 0, 3, 4, 0, 5}, other = k;
    u32 a[BPA_WORDS] = {1, 2, 3, 4, 5}, b[BPA_WORDS] = {1, 2, 6, 4, 5};
    bpa_observe(h, &s, &k, 1, 0, a);
    bpa_observe(h, &s, &k, 1, 1, a);
    bpa_observe(h, &s, &k, 1, 1, b);
    HOST_CHECK(s.ordinary == 1 && s.extra == 2 && s.matched == 2 && s.changed == 1 && !s.unknown);
    other.attachment = 6;
    bpa_observe(h, &s, &other, 1, 1, a);
    HOST_CHECK(s.unknown == 1);
    bpa_observe(h, &s, &k, 2, 1, a);
    HOST_CHECK(s.unknown == 2);
    bpa_observe(h, &s, &k, 2, 0, a);
    bpa_observe(h, &s, &k, 2, 0, b);
    bpa_observe(h, &s, &k, 2, 1, a);
    HOST_CHECK(s.unknown == 4);
    bpa_clear(h);
    bpa_observe(h, &s, &k, 2, 1, a);
    HOST_CHECK(s.unknown == 5);
    k.effect = 0;
    bpa_observe(h, &s, &k, 3, 0, a);
    HOST_CHECK(s.unknown == 6);
    puts("particle same-tick identity/state audit PASS");
    return 0;
}
