/* One owner for the descriptor and the native spatial lifecycle. */
#include "../profiles/audio_spatial.h"
#include "../profiles/audio_persistence.h"
static int prepare_spatial_elevation(void)
{
    static const struct
    {
        u32 site, length;
        u8 bytes[32];
    } guards[] = PSU_SPATIAL_GUARDS;
    static const struct
    {
        u32 site, length;
        u8 bytes[32];
    } lifecycle[] = PSU_PERSIST_GUARDS;
    for (u32 i = 0; i < COUNT(guards); ++i)
        if (!match(guards[i].site, guards[i].bytes, guards[i].length))
            return -1;
    for (u32 i = 0; i < COUNT(lifecycle); ++i)
        if (!match(lifecycle[i].site, lifecycle[i].bytes, lifecycle[i].length))
            return -1;
    if (!check_call(PSU_SPATIAL_SUBMIT, PSU_SPATIAL_NATIVE) || !check_call(PSU_PERSIST_START_SITE, PSU_PERSIST_START) ||
        !check_call(PSU_PERSIST_STOP_SITE, PSU_PERSIST_STOP) || !check_call(PSU_PERSIST_TICK_SITE, PSU_PERSIST_TICK))
        return -1;
    return patch_call(PSU_SPATIAL_SUBMIT, (u32)hook_spatial_elevation) &&
                   patch_call(PSU_PERSIST_START_SITE, (u32)hook_spatial_start) &&
                   patch_call(PSU_PERSIST_STOP_SITE, (u32)hook_spatial_stop) &&
                   patch_call(PSU_PERSIST_TICK_SITE, (u32)hook_spatial_tick)
               ? 1
               : -1;
}
