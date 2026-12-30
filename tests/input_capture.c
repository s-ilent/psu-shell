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
#include <string.h>
#include "../core/input_capture.h"
int main(void)
{
    PsuCaptureLease l = {0};
    unsigned cases = 0;
    for (unsigned i = 0; i < 1000; i++)
    {
        unsigned now = 0xfffffff0u + i;
        HOST_CHECK(!psu_capture_active(&l, now, 1, 1));
        psu_capture_publish(&l, now);
        HOST_CHECK(!psu_capture_active(&l, now, 1, 0));
        HOST_CHECK(psu_capture_active(&l, now, 1, 1));
        HOST_CHECK(psu_capture_active(&l, now + 249, 1, 1));
        HOST_CHECK(!psu_capture_active(&l, now + 250, 1, 1));
        psu_capture_publish(&l, now);
        HOST_CHECK(!psu_capture_active(&l, now, 0, 1));
        HOST_CHECK(!psu_capture_active(&l, now, 1, 1));
        psu_capture_publish(&l, now);
        psu_capture_reset(&l);
        HOST_CHECK(!psu_capture_active(&l, now, 1, 1));
        cases++;
    }
    for (unsigned mask = 0; mask < 256; mask++)
    {
        struct
        {
            unsigned char before, b[20], after;
        } m;
        PsuMouseCapture g = {0};
        m.before = 17;
        m.after = 19;
        memset(m.b, 0x5a, 20);
        for (unsigned i = 0; i < 8; i++)
            m.b[12 + i] = (mask & (1u << i)) ? 0x80 : 0;
        unsigned char raw[20];
        memcpy(raw, m.b, 20);
        psu_mouse_capture(&g, 0, 0, 20, m.b);
        HOST_CHECK(!memcmp(raw, m.b, 20));
        psu_mouse_capture(&g, 1, -1, 20, m.b);
        HOST_CHECK(!g.wait_neutral && !memcmp(raw, m.b, 20));
        psu_mouse_capture(&g, 1, 0, 19, m.b);
        HOST_CHECK(!memcmp(raw, m.b, 20));
        psu_mouse_capture(&g, 1, 0, 20, m.b);
        for (unsigned i = 0; i < 20; i++)
            HOST_CHECK(!m.b[i]);
        memcpy(m.b, raw, 20);
        psu_mouse_capture(&g, 0, 0, 20, m.b);
        HOST_CHECK(!memcmp(raw, m.b, 12));
        for (unsigned i = 12; i < 20; i++)
            HOST_CHECK(!m.b[i]);
        HOST_CHECK(g.wait_neutral == mask);
        memset(m.b + 12, 0, 8);
        psu_mouse_capture(&g, 0, 0, 20, m.b);
        HOST_CHECK(!g.wait_neutral);
        memcpy(m.b, raw, 20);
        psu_mouse_capture(&g, 0, 0, 20, m.b);
        HOST_CHECK(!memcmp(raw, m.b, 20));
        HOST_CHECK(m.before == 17 && m.after == 19);
    }
    /* Hover alone must never latch an unrelated click after leaving. */
    PsuMouseCapture g = {0};
    unsigned char b[20] = {0};
    psu_mouse_capture(&g, 1, 0, 20, b);
    HOST_CHECK(!g.wait_neutral);
    b[12] = 0x80;
    psu_mouse_capture(&g, 0, 0, 20, b);
    HOST_CHECK(b[12] == 0x80);
    psu_mouse_capture(&g, 1, 0, 20, b);
    HOST_CHECK(g.wait_neutral == 1);
    b[12] = b[13] = 0x80;
    psu_mouse_capture(&g, 0, 0, 20, b);
    HOST_CHECK(!b[12] && b[13] == 0x80 && g.wait_neutral == 1);
    b[12] = 0;
    psu_mouse_capture(&g, 0, 0, 20, b);
    HOST_CHECK(!g.wait_neutral && b[13] == 0x80);
    b[12] = 0x80;
    psu_mouse_capture(&g, 0, 0, 20, b);
    HOST_CHECK(b[12] == 0x80 && b[13] == 0x80);
    printf("%u lease cycles including timer wrap; 256 mouse masks, failures, size and canary tests PASS\n", cases);
}
