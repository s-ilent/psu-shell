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
#include "../modules/highfps/csd_receipt.h"
static BCSReceipts s;
static void begin(void)
{
    bcsr_begin(&s, 1, 2, 3, 4);
    HOST_CHECK(bcsr_open(&s, 5, 6, 7, 10));
}
static int seal(void)
{
    bcsr_close(&s, 5);
    return bcsr_seal(&s, 5, 6, 7, 10, 11, 0, 20, 1, 60, 1.f / 60, 0);
}
static BCSScene* draw(int replay)
{
    return bcsr_draw(&s, 5, 6, 7, 1, 2, 3, 4 + replay, replay, 10, 11, 0);
}
int main(void)
{
    unsigned n = 0, v;
    BCSKey k[3] = {{0, 0, 1, 0, 0, 0}, {16, 0, 1, 0, 0, 0}, {32, 0, 1, 0, 0, 0}};
    k[0].value = bcsd_bits(0);
    k[1].value = bcsd_bits(16);
    k[2].value = bcsd_bits(32);
    for (unsigned i = 1; i < 240; i++)
    {
        begin();
        HOST_CHECK(bcsr_track(&s, 8, 1, k, 3, 10, bcsd_bits(10)));
        HOST_CHECK(seal());
        HOST_CHECK(!draw(1));
        BCSScene* p = draw(0);
        HOST_CHECK(p);
        HOST_CHECK(bcsr_value(s.track, p, i / 240., &v) && v == bcsd_bits((float)(10 + i / 240.)));
        HOST_CHECK(draw(1) == p);
        HOST_CHECK(!draw(0));
        HOST_CHECK(!draw(1));
        n++;
    }
    begin();
    HOST_CHECK(!bcsr_track(&s, 8, 1, k, 3, 10, bcsd_bits(9)));
    HOST_CHECK(!bcsr_track(&s, 8, 6, k, 3, 10, 0));
    HOST_CHECK(bcsr_track(&s, 8, 1, k, 3, 10, bcsd_bits(10)));
    HOST_CHECK(!bcsr_track(&s, 8, 1, k, 3, 10, bcsd_bits(10)));
    HOST_CHECK(!bcsr_track(&s, 8, 1, k, 3, 10, bcsd_bits(10)));
    HOST_CHECK(seal());
    HOST_CHECK(draw(0));
    HOST_CHECK(!bcsr_value(s.track, s.scene, .5, &v));
    n++;
    begin();
    HOST_CHECK(!bcsr_open(&s, 9, 10, 11, 10));
    HOST_CHECK(!seal());
    HOST_CHECK(!draw(0));
    n++;
    begin();
    HOST_CHECK(seal());
    HOST_CHECK(!bcsr_open(&s, 5, 6, 7, 10));
    HOST_CHECK(!draw(0));
    n++;
    begin();
    HOST_CHECK(seal());
    HOST_CHECK(!bcsr_draw(&s, 5, 6, 7, 2, 2, 3, 4, 0, 10, 11, 0));
    HOST_CHECK(!bcsr_draw(&s, 5, 6, 7, 1, 3, 3, 4, 0, 10, 11, 0));
    HOST_CHECK(!bcsr_draw(&s, 5, 6, 7, 1, 2, 4, 4, 0, 10, 11, 0));
    HOST_CHECK(!bcsr_draw(&s, 5, 6, 7, 1, 2, 3, 5, 0, 10, 11, 0));
    HOST_CHECK(!bcsr_draw(&s, 5, 6, 7, 1, 2, 3, 4, 0, 9, 11, 0));
    HOST_CHECK(!bcsr_draw(&s, 5, 6, 7, 1, 2, 3, 4, 0, 10, 12, 0));
    HOST_CHECK(!bcsr_draw(&s, 5, 6, 7, 1, 2, 3, 4, 0, 10, 11, 1));
    HOST_CHECK(draw(0));
    n += 7;
    begin();
    bcsr_close(&s, 5);
    HOST_CHECK(!bcsr_seal(&s, 5, 6, 7, 10, 12, 0, 20, 1, 60, 1.f / 60, 0));
    HOST_CHECK(!draw(0));
    n++;
    begin();
    for (unsigned i = 0; i < BCSD_TRACKS; i++)
        HOST_CHECK(bcsr_track(&s, 100 + i, 1, k, 3, 10, bcsd_bits(10)));
    HOST_CHECK(!bcsr_track(&s, 999, 1, k, 3, 10, bcsd_bits(10)));
    HOST_CHECK(seal());
    HOST_CHECK(draw(0));
    n += BCSD_TRACKS;
    bcsr_begin(&s, 1, 2, 3, 4);
    for (unsigned i = 1; i <= BCSD_SCENES; i++)
    {
        HOST_CHECK(bcsr_open(&s, i, 6, 7, 10));
        bcsr_close(&s, i);
    }
    HOST_CHECK(!bcsr_open(&s, 100, 6, 7, 10));
    n += BCSD_SCENES;
    printf("%u CSD receipt and draw lifecycle cases PASS\n", n);
    return 0;
}
