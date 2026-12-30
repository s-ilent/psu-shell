#include "../audio/prototype/music.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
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
int main(void)
{
    psu_music_state s = PSU_MUSIC_INIT;
    HOST_CHECK(psu_music_request(&s, 50));
    HOST_CHECK(!psu_music_request(&s, 101));
    psu_music_created(&s, 1);
    HOST_CHECK(!psu_music_select(&s, 2, 5, 6));
    HOST_CHECK(!psu_music_select(&s, 1, 3, 0));
    HOST_CHECK(!psu_music_select(&s, 1, 3, 3));
    HOST_CHECK(psu_music_select(&s, 1, 3, 4));
    unsigned checks = 0;
    for (unsigned p = 0; p <= 100; ++p)
    {
        HOST_CHECK(psu_music_request(&s, p));
        psu_music_select(&s, 1, 3, 4);
        psu_music_complete(&s, s.generation);
        HOST_CHECK(!psu_music_select(&s, 1, 3, 4));
        for (int v = -10000; v <= 0; ++v)
        {
            HOST_CHECK(psu_music_gain(&s, 3, v) == psu_audio_gain(v, p));
            HOST_CHECK(psu_music_gain(&s, 4, v) == psu_audio_gain(v, p));
            HOST_CHECK(psu_music_gain(&s, 5, v) == v);
            ++checks;
        }
    }
    HOST_CHECK(psu_music_request(&s, 25));
    HOST_CHECK(psu_music_select(&s, 1, 3, 4));
    psu_music_destroying(&s, 2);
    HOST_CHECK(psu_music_gain(&s, 3, 0) == -1204);
    psu_music_destroying(&s, 1);
    HOST_CHECK(psu_music_gain(&s, 3, 0) == 0);
    psu_music_created(&s, 1);
    HOST_CHECK(psu_music_gain(&s, 3, 0) == 0);
    HOST_CHECK(psu_music_select(&s, 1, 5, 6));
    HOST_CHECK(psu_music_gain(&s, 3, 0) == 0);
    HOST_CHECK(psu_music_gain(&s, 5, 0) == -1204);
    HOST_CHECK(!psu_music_select(&s, 1, 0, 6));
    HOST_CHECK(psu_music_gain(&s, 5, 0) == 0);
    HOST_CHECK(psu_music_select(&s, 1, 5, 6));
    psu_music_complete(&s, s.generation);
    HOST_CHECK(psu_music_request(&s, 100));
    HOST_CHECK(psu_music_select(&s, 1, 5, 6));
    HOST_CHECK(!psu_music_select(&s, 1, 5, 0));
    HOST_CHECK(psu_music_select(&s, 1, 5, 6));
    unsigned old = s.generation;
    psu_music_destroying(&s, 1);
    psu_music_created(&s, 1);
    HOST_CHECK(psu_music_request(&s, 50));
    HOST_CHECK(psu_music_select(&s, 1, 5, 6));
    psu_music_complete(&s, old);
    HOST_CHECK(s.pending);
    psu_music_complete(&s, s.generation);
    HOST_CHECK(!s.pending);
    printf("%u category/gain combinations, deferred graph, destruction/reuse and unchanged policy PASS\n", checks);
}
