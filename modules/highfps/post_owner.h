#ifndef PSU_HIGHFPS_POST_OWNER_H
#define PSU_HIGHFPS_POST_OWNER_H
/* The consolidated graphics port owns the original post call when scene
   MSAA is installed. Its resolve must also run for every replay frame. */
static int b_graphics_owns_post(void)
{
#if defined(FEATURE_SCENE_MSAA) && defined(FEATURE_GRAPHICS)
    int ms = feature_enabled(FEATURE_SCENE_MSAA);
#ifdef FEATURE_LIVE_GRAPHICS_TEST
    ms |= feature_enabled(FEATURE_LIVE_GRAPHICS_TEST);
#endif
    return ms && feature_enabled(FEATURE_GRAPHICS);
#else
    return 0;
#endif
}
#ifndef HOST_TEST
#if defined(FEATURE_SCENE_MSAA) && defined(FEATURE_GRAPHICS)
static void gd_scene_end(void);
#endif
static void b_replay_scene_post(void)
{
#if defined(FEATURE_SCENE_MSAA) && defined(FEATURE_GRAPHICS)
    if (b_graphics_owns_post())
    {
        gd_scene_end();
        return;
    }
#endif
    B_NATIVE(PSU_B_POST);
}
#endif
#endif
