#include "../audio/spatial/elevation.h"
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
#include <string.h>
int main(void)
{
    const psu_spatial_vec origin = {10, 20, -30};
    unsigned n = 0;
    for (int x = -10; x <= 10; ++x)
        for (int y = -10; y <= 10; ++y)
            for (int z = -10; z <= 10; ++z)
                for (int angle = 0; angle < 360; angle += 15)
                {
                    psu_spatial_vec source = {origin.x + x, origin.y + y, origin.z + z};
                    psu_spatial_vec v = {(float)(12.75 * sin(angle * 0.017453292519943295)), 0,
                                         (float)(12.75 * cos(angle * 0.017453292519943295))},
                                    old = v;
                    int changed = psu_spatial_elevate(&v, &source, &origin);
                    if (!y)
                    {
                        HOST_CHECK(!changed && !memcmp(&v, &old, sizeof v));
                    }
                    else
                    {
                        HOST_CHECK(changed);
                        double r = sqrt((double)v.x * v.x + (double)v.y * v.y + (double)v.z * v.z),
                               r0 = hypot(old.x, old.z);
                        HOST_CHECK(fabs(r - r0) < 0.00001);
                        HOST_CHECK((v.y > 0) == (y > 0));
                        HOST_CHECK(fabs(v.y / r0 - y / sqrt((double)x * x + y * y + z * z)) < 0.000001);
                        HOST_CHECK(fabs((double)v.x * old.z - (double)v.z * old.x) < 0.00002);
                        if (!x && !z)
                            HOST_CHECK(v.x == 0 && v.z == 0);
                    }
                    ++n;
                }
    psu_spatial_vec v = {0, 0, 0}, bad = {NAN, 1, 2};
    HOST_CHECK(!psu_spatial_elevate(&v, &bad, &origin));
    HOST_CHECK(!psu_spatial_elevate(&v, &origin, &origin));
    v = (psu_spatial_vec){1, 0, 2};
    psu_spatial_vec old = v;
    HOST_CHECK(!psu_spatial_elevate(&v, &bad, &origin) && !memcmp(&v, &old, sizeof v));
    bad = (psu_spatial_vec){0, INFINITY, 0};
    HOST_CHECK(!psu_spatial_elevate(&v, &bad, &origin));
    printf("%u elevation/azimuth/radius cases PASS\n", n);
}
