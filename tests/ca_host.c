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
#include <stddef.h>
#include <math.h>
typedef uint32_t u32;
typedef uint8_t u8;
#include "../core/controller_actions.h"
int main(void)
{
    CaConfig c;
    CaState s = {0};
    int armed = -1;
    short a[6] = {0};
    u8 b[26] = {0};
    u32 i;
    ca_defaults_init(&c);
    HOST_CHECK(ca_valid(&c));
    HOST_CHECK(offsetof(CaState, flags) == 32);
    for (i = 0; i < CA_ACTIONS; i++)
    {
        HOST_CHECK(ca_actions(&c, 1u << (c.binding[i] - 1)) == ca_masks[i]);
    } /* SDL3 button enums START=6, LEFT_STICK=7, RIGHT_STICK=8. */
    HOST_CHECK(ca_actions(&c, 1u << 6) == 128u);
    HOST_CHECK(ca_actions(&c, 1u << 7) == 1024u);
    HOST_CHECK(ca_actions(&c, 1u << 8) == 2048u);
    ca_tick(&s, &armed, &c, 1, 1, 2, a);
    HOST_CHECK(!s.held && !armed && s.flags);
    ca_tick(&s, &armed, &c, 1, 1, 0, a);
    HOST_CHECK(armed == 1);
    ca_tick(&s, &armed, &c, 1, 1, 2, a);
    HOST_CHECK(s.held == 2 && s.pressed == 2 && s.not_held == ~2u);
    ca_tick(&s, &armed, &c, 1, 1, 2, a);
    HOST_CHECK(!s.pressed && !s.released);
    ca_tick(&s, &armed, &c, 1, 0, 2, a);
    HOST_CHECK(!s.held && s.released == 2 && !armed);
    ca_tick(&s, &armed, &c, 1, 1, 2, a);
    HOST_CHECK(!s.held && !armed);
    ca_tick(&s, &armed, &c, 1, 1, 0, a);
    ca_tick(&s, &armed, &c, 1, 1, 2, a);
    ca_tick(&s, &armed, &c, 0, 1, 0, a);
    HOST_CHECK(!s.held && s.released == 2 && s.flags);
    ca_tick(&s, &armed, &c, 0, 1, 0, a);
    HOST_CHECK(!s.flags && !s.released);
    ca_tick(&s, &armed, &c, 1, 1, 2, a);
    HOST_CHECK(!s.held && !armed);
    ca_tick(&s, &armed, &c, 1, 1, 0, a);
    a[0] = -32768;
    a[1] = 32767;
    a[2] = 32767;
    a[3] = -32768;
    c.invert_y = 1;
    ca_tick(&s, &armed, &c, 1, 1, 0, a);
    HOST_CHECK(fabsf(s.move_x + 0.70710678f) < 0.0001f && fabsf(s.move_y - 0.70710678f) < 0.0001f && s.camera_x == 1 &&
           s.camera_y == 1);
    a[4] = 8191;
    a[5] = 8192;
    HOST_CHECK(ca_sources(b, a, 25) == (1u << 27));
    b[25] = 1;
    HOST_CHECK(ca_sources(b, a, 25) == ((1u << 25) | (1u << 27)));
    c.binding[1] = 26;
    HOST_CHECK(ca_actions(&c, 1u << 25) == 2);
    c.binding[1] = 29;
    HOST_CHECK(!ca_valid(&c));
    for (int n = -32768; n <= 32767; n++)
    {
        float v = ca_axis(n, 25, 100);
        HOST_CHECK(v >= -1 && v <= 1);
        if (n > -32768)
            HOST_CHECK(v >= ca_axis(n - 1, 25, 100));
    }
    puts("16 native action bits, bindings, 65536 axes, neutral rearm, focus/disconnect, edges PASS");
}
