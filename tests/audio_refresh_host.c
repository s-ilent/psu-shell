#include "../audio/prototype/refresh.h"
#include "../audio/prototype/gain.h"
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
typedef struct
{
    psu_audio_refresh_state state;
    unsigned ordinary, spatial, expected, publish_next;
    int32_t level;
} fixture;
static void ordinary(void* context)
{
    fixture* f = context;
    HOST_CHECK(psu_audio_selected(&f->state) == f->expected);
    HOST_CHECK(f->ordinary == f->spatial);
    ++f->ordinary;
    f->level = psu_audio_gain(-300, psu_audio_selected(&f->state));
    if (f->publish_next)
        HOST_CHECK(psu_audio_request(&f->state, f->publish_next));
}
static void spatial(void* context)
{
    fixture* f = context;
    HOST_CHECK(psu_audio_selected(&f->state) == f->expected);
    HOST_CHECK(f->ordinary == f->spatial + 1);
    ++f->spatial;
    HOST_CHECK(f->level == psu_audio_gain(-300, psu_audio_selected(&f->state)));
}
static int tick(fixture* f, int ready)
{
    return psu_audio_refresh_tick(&f->state, ready, ordinary, spatial, f);
}
int main(void)
{
    fixture f = {.state = PSU_AUDIO_REFRESH_INIT};
    for (unsigned i = 0; i < 200000; ++i)
        HOST_CHECK(!tick(&f, 1));
    HOST_CHECK(!f.ordinary && !f.spatial);
    HOST_CHECK(!psu_audio_request(&f.state, 101));
    HOST_CHECK(psu_audio_request(&f.state, 25));
    HOST_CHECK(psu_audio_request(&f.state, 50));
    HOST_CHECK(!tick(&f, 0));
    HOST_CHECK(psu_audio_selected(&f.state) == 100);
    f.expected = 50;
    f.publish_next = 75;
    HOST_CHECK(tick(&f, 1));
    HOST_CHECK(f.level == -902);
    f.expected = 75;
    f.publish_next = 0;
    HOST_CHECK(tick(&f, 1));
    HOST_CHECK(!tick(&f, 1));
    for (unsigned pass = 0; pass < 10; ++pass)
        for (unsigned p = 0; p <= 100; ++p)
        {
            unsigned previous = psu_audio_selected(&f.state);
            f.expected = p;
            HOST_CHECK(psu_audio_request(&f.state, p));
            HOST_CHECK(tick(&f, 1) == (previous != p));
            HOST_CHECK(!tick(&f, 1));
            HOST_CHECK(f.level == psu_audio_gain(-300, p));
        }
    HOST_CHECK(f.ordinary == f.spatial && f.level == -300);
    printf("%u coalesced refresh pairs; 200000 idle ticks, deferred owner, mute/unity and publication-during-refresh "
           "PASS\n",
           f.ordinary);
}
