#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef int32_t GHR;
typedef uint32_t u32;
#define GM(o, n, T) ((T)(*(void***)(o))[n])
typedef GHR (*G0)(void*);
typedef GHR (*Gstretch)(void*, void*, const void*, void*, const void*, u32);
static u32 ms_scene_lost, ms_copy_retries, ms_restart_retries, ms_resolves, ms_fault;
static GHR ms_last_error;
static unsigned errors, fail_end, fail_copy, fail_begin, ends, copies, begins;
static int inside;
static int src, dst;
static void ms_error(const char* why, GHR h)
{
    HOST_CHECK(why && h < 0);
    errors++;
    ms_fault = 1;
}
static GHR end(void* d)
{
    HOST_CHECK(inside);
    ends++;
    if (fail_end)
    {
        fail_end--;
        return -11;
    }
    inside = 0;
    return 0;
}
static GHR copy(void* d, void* a, const void* r, void* b, const void* s, u32 f)
{
    HOST_CHECK(!inside && a == &src && b == &dst && !r && !s && !f);
    copies++;
    if (fail_copy)
    {
        fail_copy--;
        return -22;
    }
    dst = src;
    return 0;
}
static GHR begin(void* d)
{
    HOST_CHECK(!inside);
    begins++;
    if (fail_begin)
    {
        fail_begin--;
        return -33;
    }
    inside = 1;
    return 0;
}
#include "msaa_resolve_transaction.inc"
static void reset(int active)
{
    inside = active;
    src = 123;
    dst = 0;
    ms_scene_lost = ms_copy_retries = ms_restart_retries = ms_resolves = ms_fault = errors = fail_end = fail_copy =
        fail_begin = ends = copies = begins = 0;
    ms_last_error = 0;
}
int main(void)
{
    void* vt[43] = {0};
    void** d = vt;
    vt[34] = copy;
    vt[41] = begin;
    vt[42] = end;
    unsigned cases = 0;
    for (unsigned e = 0; e < 2; e++)
        for (unsigned c = 0; c < 3; c++)
            for (unsigned b = 0; b < 3; b++)
            {
                reset(1);
                fail_end = e;
                fail_copy = c;
                fail_begin = b;
                GHR h = ms_resolve_transaction(&d, &src, &dst, 1);
                cases++;
                HOST_CHECK(ends == 1);
                if (e)
                {
                    HOST_CHECK(h == -11 && inside && !copies && !begins && ms_fault && errors == 1 && !ms_resolves);
                    continue;
                }
                HOST_CHECK(copies == 1 + (c > 0) && begins == 1 + (b > 0));
                HOST_CHECK(ms_copy_retries == (c > 0) && ms_restart_retries == (b > 0));
                HOST_CHECK(dst == (c < 2 ? 123 : 0));
                if (b == 2)
                {
                    HOST_CHECK(h == -33 && !inside && ms_scene_lost && ms_fault && !ms_resolves && errors == 1);
                    unsigned before = ends + copies + begins;
                    HOST_CHECK(ms_resolve_transaction(&d, &src, &dst, 1) == -33 && ends + copies + begins == before);
                }
                else if (c == 2)
                {
                    HOST_CHECK(h == -22 && inside && ms_fault && !ms_resolves && errors == 1 && !ms_scene_lost);
                }
                else
                {
                    HOST_CHECK(!h && inside && !ms_fault && !errors && ms_resolves == 1 && !ms_scene_lost);
                }
            }
    for (unsigned c = 0; c < 3; c++)
    {
        reset(0);
        fail_copy = c;
        GHR h = ms_resolve_transaction(&d, &src, &dst, 0);
        HOST_CHECK(!inside && !ends && !begins && copies == 1 + (c > 0) && dst == (c < 2 ? 123 : 0) &&
               h == (c == 2 ? -22 : 0));
        cases++;
    }
    printf("%u resolve failure combinations, bounded retries and scene-loss guard PASS\n", cases);
    return 0;
}
