/* Profile dispatch is separate from native patch definitions. Online remains
 * an explicit integration-build capability until combined/runtime acceptance. */
#ifdef PSU_ENABLE_ONLINE_SPATIAL
#include "../profiles/audio_online_install.inc"
#endif
static int prepare_selected_spatial(PsuExecutable profile)
{
    switch (profile)
    {
    case PSU_EXEC_AOTI_OFFLINE:
        return prepare_spatial_elevation();
#ifdef PSU_ENABLE_ONLINE_SPATIAL
    case PSU_EXEC_AOTI_ONLINE:
    {
        const u32 targets[] = {
            (u32)hook_online_spatial_0,     (u32)hook_online_spatial_1,    (u32)hook_online_spatial_2,
            (u32)hook_online_spatial_3,     (u32)hook_online_spatial_4,    (u32)hook_online_spatial_submit,
            (u32)hook_online_spatial_start, (u32)hook_online_spatial_stop, (u32)hook_online_spatial_tick};
        return prepare_online_spatial(targets);
    }
#endif
    default:
        return -1;
    }
}
