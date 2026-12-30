/* The original live tier writer must not overwrite an extended scene cache. */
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
typedef unsigned int u32;
enum
{
    GL_NATIVE_SCENE,
    GL_NATIVE_OBJECT
};
static u32 graphics_distance_scale = 100;
static u32 state = 5, transition, root = 1, scene = 2, object = 2, threshold = 0x44bb8000u;
static volatile u32* native_ptr(u32 va, int write)
{
    (void)write;
    switch (va)
    {
    case 0xd532f8u:
        return &state;
    case 0xd53320u:
        return &transition;
    case 0xd61c60u:
        return &root;
    case 0x9a3b04u:
        return &scene;
    case 0x9a3b08u:
        return &object;
    case 0x96d018u:
        return &threshold;
    default:
        HOST_CHECK(0);
        return 0;
    }
}
#define GP_NATIVE_PTR(va, write) native_ptr(va, write)
#include "../graphics/modules/native_distance.inc"
int main(void)
{
    unsigned old = 99;
    for (u32 from = 0; from < 3; ++from)
        for (u32 to = 0; to < 3; ++to)
        {
            scene = object = from;
            threshold = gp_scene_distance_bits(from);
            HOST_CHECK(gp_native_distance(GL_NATIVE_SCENE, &old, 1, to) && old == from && scene == to &&
                   threshold == gp_scene_distance_bits(to));
            HOST_CHECK(gp_native_distance(GL_NATIVE_OBJECT, &old, 1, to) && old == from && object == to);
        }
    const u32 scales[] = {125, 150, 200};
    for (unsigned i = 0; i < sizeof(scales) / sizeof(scales[0]); ++i)
    {
        graphics_distance_scale = scales[i];
        scene = object = 2;
        threshold = gp_scene_distance_bits(2);
        old = 99;
        HOST_CHECK(!gp_native_distance(GL_NATIVE_SCENE, &old, 0, 0) && old == 99);
        HOST_CHECK(!gp_native_distance(GL_NATIVE_SCENE, &old, 1, 0) && scene == 2 &&
               threshold == gp_scene_distance_bits(2));
        HOST_CHECK(gp_native_distance(GL_NATIVE_OBJECT, &old, 1, 0) && object == 0);
    }
    puts("Stock live tier writes and extended scene cache isolation PASS");
    return 0;
}
