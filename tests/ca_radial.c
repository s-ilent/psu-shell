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
#include <math.h>
typedef uint32_t u32;
typedef uint8_t u8;
#include "../core/controller_actions.h"
int main(void)
{
    CaConfig c;
    float x, y;
    unsigned n = 0;
    ca_defaults_init(&c);
    HOST_CHECK(!c.radial_move && !c.radial_camera && ca_valid(&c));
    c.radial_move = 2;
    HOST_CHECK(!ca_valid(&c));
    c.radial_move = 1;
    HOST_CHECK(ca_valid(&c));
    for (int a = -32768; a <= 32767; a += 257)
        for (int b = -32768; b <= 32767; b += 257)
            for (unsigned dead = 0; dead <= 40; dead += 10)
            {
                float vx = ca_unit(a), vy = ca_unit(b);
                double len = hypot(vx, vy), d = dead * .01, m = len <= d ? 0 : fmin(1., (len - d) / (1 - d));
                ca_stick(a, b, dead, 100, 1, &x, &y);
                HOST_CHECK(fabs(x - (len ? m * vx / len : 0)) < .000003 && fabs(y - (len ? m * vy / len : 0)) < .000003);
                HOST_CHECK(hypot(x, y) <= 1.000001);
                ca_stick(a, b, dead, 100, 0, &x, &y);
                HOST_CHECK(x == ca_axis(a, dead, 100) && y == ca_axis(b, dead, 100));
                n++;
            }
    ca_stick(32767, 32767, 25, 100, 1, &x, &y);
    HOST_CHECK(fabs(x - .70710678) < .000002 && fabs(y - x) < .000002);
    ca_stick(6000, 6000, 25, 100, 1, &x, &y);
    HOST_CHECK(x > 0 && y > 0);
    ca_stick(5000, 5000, 25, 100, 1, &x, &y);
    HOST_CHECK(x == 0 && y == 0);
    ca_stick(1, 0, 0, 100, 1, &x, &y);
    HOST_CHECK(x > 0 && y == 0);
    ca_stick(32767, 0, 0, 200, 1, &x, &y);
    HOST_CHECK(x == 1 && y == 0);
    CaState s = {0};
    short a[6] = {0};
    int armed = 0;
    c.radial_move = 1;
    c.radial_camera = 1;
    c.invert_y = 1;
    ca_tick(&s, &armed, &c, 1, 1, 0, a);
    HOST_CHECK(armed);
    a[0] = a[1] = a[2] = a[3] = 32767;
    ca_tick(&s, &armed, &c, 1, 1, 0, a);
    HOST_CHECK(s.move_x == s.move_y && s.camera_x == -s.camera_y && s.move_x > 0);
    float mx = s.move_x, my = s.move_y;
    c.radial_move = 0;
    ca_tick(&s, &armed, &c, 1, 1, 0, a);
    HOST_CHECK(s.move_x == mx && s.move_y == my);
    printf("%u radial/reference and legacy response cases; direction, saturation, dead zone, tiny input, native tick "
           "PASS\n",
           n);
}
