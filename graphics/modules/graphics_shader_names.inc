/* Reference TShaderManager: verified 19-entry loader; manager global is set in constructor and cleared before destruction. */
static const char* const gd_names[] = {"ShadowPlayerRigid",
                                       "ShadowPlayerBone",
                                       "SceneC1T0",
                                       "SceneC2T0",
                                       "SceneC1T1",
                                       "SceneC2T1",
                                       "SceneC1T2",
                                       "SceneC1T2_Desert",
                                       "SceneC2T2",
                                       "SceneN",
                                       "SceneT1N",
                                       "SceneT1",
                                       "SceneUserMatCallback",
                                       "SceneC2T1Add",
                                       "VelocityPlayerRigid",
                                       "VelocityPlayerBone",
                                       "VelocityMap",
                                       "GlareFirstStage",
                                       "GlareSecondStage"};
static int gd_name_index(unsigned long manager, unsigned long output, int pixel)
{
    unsigned long base = manager + (pixel ? 12 : 8), delta;
    if (!manager || base < manager || output < base)
        return -1;
    delta = output - base;
    if (delta % 20 || delta / 20 >= 19)
        return -1;
    return (int)(delta / 20);
}
