#include "../audio/prototype/music_scope.h"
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
    psu_music_scope s = {0};
    unsigned checks = 0;
    for (unsigned p = 0; p <= 100; ++p)
    {
        psu_music_scope base = psu_music_scope_enter(&s, 7, 123, p);
        for (int v = -10000; v <= 0; ++v)
        {
            HOST_CHECK(psu_music_scope_gain(&s, 7, 123, v) == psu_audio_gain(v, p));
            HOST_CHECK(psu_music_scope_gain(&s, 8, 123, v) == v);
            HOST_CHECK(psu_music_scope_gain(&s, 7, 124, v) == v);
            ++checks;
        }
        psu_music_scope inner = psu_music_scope_enter(&s, 7, 0, p);
        HOST_CHECK(psu_music_scope_gain(&s, 7, 123, -300) == -300);
        psu_music_scope_leave(&s, inner);
        HOST_CHECK(psu_music_scope_gain(&s, 7, 123, -300) == psu_audio_gain(-300, p));
        psu_music_scope_leave(&s, base);
        HOST_CHECK(psu_music_scope_gain(&s, 7, 123, -300) == -300);
    }
    printf("%u scoped gain/category cases, nested restoration, unrelated thread and idle pass-through PASS\n", checks);
}
