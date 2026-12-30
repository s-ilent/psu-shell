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
static unsigned features, native_calls, graphics_calls;
static int feature_enabled(unsigned id)
{
    return (features & (1u << id)) != 0;
}
#define PSU_B_POST 0x49b4d0u
#define B_NATIVE(a)                                                                                                    \
    do                                                                                                                 \
    {                                                                                                                  \
        HOST_CHECK((a) == PSU_B_POST);                                                                                     \
        ++native_calls;                                                                                                \
    } while (0)
#ifdef MOCK_GRAPHICS
#define FEATURE_SCENE_MSAA 16
#define FEATURE_GRAPHICS 15
static void gd_scene_end(void)
{
    ++graphics_calls;
    B_NATIVE(PSU_B_POST);
}
#endif
#include "../modules/highfps/post_owner.h"
int main(void)
{
    for (unsigned i = 0; i < 4; i++)
    {
        features = i << 15;
        native_calls = graphics_calls = 0;
#ifdef MOCK_GRAPHICS
        HOST_CHECK(b_graphics_owns_post() == (i == 3));
#else
        HOST_CHECK(!b_graphics_owns_post());
#endif
        b_replay_scene_post();
        HOST_CHECK(native_calls == 1 && graphics_calls == (unsigned)b_graphics_owns_post());
    }
    puts("Scene post owner selection and exactly one native post PASS");
    return 0;
}
