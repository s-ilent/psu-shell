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
#include "../modules/highfps/csd_attachment.h"
static BCSAnchors s;
static BCSHNode n;
static BCSHResult r;
static BCSAnchor a;
static void init(unsigned mode)
{
    memset(&s, 0, sizeof s);
    memset(&a, 0, sizeof a);
    memset(&n, 0, sizeof n);
    memset(&r, 0, sizeof r);
    a.inner = 1;
    a.cast = n.cast = r.cast = 2;
    a.site = mode == 1 ? 0x5b3dc0 : 0x557145;
    a.mode = mode;
    a.cache_offset = bcsa_cache_offset(a.site);
    a.owner = a.cache_offset ? 7 : 0;
    a.owner_vtable = a.cache_offset ? 8 : 0;
    a.owner_project = a.cache_offset ? 9 : 0;
    a.frame = 3;
    a.generation = 4;
    a.root = 5;
    a.tick = 6;
    a.aspect = 2;
    a.numerator = 1;
    a.origin[0] = 11;
    a.origin[1] = 13;
    a.matrix[0] = a.matrix[4] = 1;
    a.matrix[2] = 20;
    a.matrix[5] = 40;
    a.position[0] = 31;
    a.position[1] = 33;
    memcpy(n.geom.native.m, a.matrix, sizeof a.matrix);
    r.geom.derived = n.geom.native;
    n.geom.native.tint = r.geom.derived.tint = 0xffffffff;
}
int main(void)
{
    unsigned ok = 0, bad = 0;
    float out[2];
    for (unsigned mode = 1; mode <= 2; mode++)
        for (unsigned i = 1; i < 240; i++)
        {
            init(mode);
            r.geom.derived.m[2] += i * .25f;
            r.geom.derived.m[5] -= i * .5f;
            HOST_CHECK(bcsa_record(&s, &a) && bcsa_record(&s, &a) && s.count == 1);
            HOST_CHECK(bcsa_delta(s.item, &n, &r, 3, 4, 5, 6, out) && out[0] == i * .25f && out[1] == -(float)i * .25f);
            ok++;
        }
#define REJECT(expr)                                                                                                   \
    do                                                                                                                 \
    {                                                                                                                  \
        init(1);                                                                                                       \
        HOST_CHECK(bcsa_record(&s, &a));                                                                                   \
        expr;                                                                                                          \
        out[0] = 111;                                                                                                  \
        out[1] = 222;                                                                                                  \
        HOST_CHECK(!bcsa_delta(s.item, &n, &r, 3, 4, 5, 6, out) && out[0] == 111 && out[1] == 222);                        \
        bad++;                                                                                                         \
    } while (0)
    REJECT(s.item[0].valid = 0);
    REJECT(s.item[0].frame++);
    REJECT(s.item[0].generation++);
    REJECT(s.item[0].root++);
    REJECT(s.item[0].tick++);
    REJECT(s.item[0].mode = 0);
    REJECT(s.item[0].cast++);
    REJECT(r.cast++);
    REJECT(r.geom.derived.tint = 0);
    REJECT(r.geom.derived.m[0] = 2);
    REJECT(s.item[0].matrix[2]++);
    REJECT(s.item[0].aspect = 0);
    init(1);
    a.position[0]++;
    HOST_CHECK(!bcsa_record(&s, &a) && !s.count);
    bad++;
    init(1);
    HOST_CHECK(bcsa_record(&s, &a));
    a.cast++;
    HOST_CHECK(!bcsa_record(&s, &a) && !s.item[0].valid);
    bad++;
    init(1);
    for (unsigned i = 0; i < BCSA_MAX; i++)
    {
        a.inner = i + 1;
        HOST_CHECK(bcsa_record(&s, &a));
    }
    a.inner = BCSA_MAX + 1;
    HOST_CHECK(!bcsa_record(&s, &a) && s.overflow);
    bad++;
    init(1);
    a.site = 0x123456;
    a.mode = 0;
    a.cache_offset = a.owner = a.owner_vtable = a.owner_project = 0;
    HOST_CHECK(bcsa_record(&s, &a));
    HOST_CHECK(!bcsa_delta(s.item, &n, &r, 3, 4, 5, 6, out));
    bad++;
    init(1);
    HOST_CHECK(bcsa_record(&s, &a));
    unsigned words[] = {bcsd_bits(a.position[0]), bcsd_bits(a.position[1])};
    HOST_CHECK(bcsa_cached_value(s.item, 7, 0xcc, words));
    ok++;
    HOST_CHECK(!bcsa_cached_value(s.item, 8, 0xcc, words));
    HOST_CHECK(!bcsa_cached_value(s.item, 7, 0xc8, words));
    words[1] ^= 1;
    HOST_CHECK(!bcsa_cached_value(s.item, 7, 0xcc, words));
    bad += 3;
    const unsigned sites[] = {0x5968f3, 0x5ae7f3, 0x5aeb22, 0x5b3dc0, 0x5b6b63,
                              0x5bb1c3, 0x5bbccd, 0x5be073, 0x69c77b, 0x5c72d1};
    for (unsigned i = 0; i < 10; i++)
    {
        init(1);
        a.site = sites[i];
        a.cache_offset = bcsa_cache_offset(a.site);
        HOST_CHECK(a.cache_offset && bcsa_record(&s, &a));
        ok++;
    }
    init(2);
    a.site = 0x59cbb7;
    a.mode = BCSA_ICON;
    HOST_CHECK(bcsa_record(&s, &a) && !bcsa_delta(s.item, &n, &r, 3, 4, 5, 6, out));
    bad++;
    init(2);
    a.site = 0x58a319;
    a.mode = BCSA_MIXED;
    HOST_CHECK(bcsa_record(&s, &a) && !bcsa_delta(s.item, &n, &r, 3, 4, 5, 6, out));
    bad++;
    printf("%u attachment translation receipts, %u rejects PASS\n", ok, bad);
    return 0;
}
