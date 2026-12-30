#include "../profiles/audio_diagnostics.h"
#include "../profiles/audio_diagnostics_online.h"
typedef struct
{
    u32 site, length;
    u8 bytes[32];
} AudioDiagGuard;
static int prepare_audio_diag_profile(const AudioDiagGuard* guards, u32 count, u32 root, u32 native, u32 create_site,
                                      u32 qi_site, const u8 qi[8], const u32 targets[3])
{
    static const u8 create[] = PSU_AUDIO_DIAG_CREATE_SIG;
    u8 replacement[9];
    u32 i;
    for (i = 0; i < count; ++i)
        if (!match(guards[i].site, guards[i].bytes, guards[i].length))
            return -1;
    if (!targets[0] || !targets[1] || !targets[2] || !check_call(root, native) ||
        !match(create_site, create, COUNT(create)) || !match(qi_site, qi, 8))
        return -1;
    if (!patch_call(root, targets[0]))
        return -1;
    replacement[0] = 0xe8;
    for (i = 5; i < COUNT(replacement); ++i)
        replacement[i] = 0x90;
    encode_u32(replacement + 1, targets[1] - create_site - 5);
    if (!stage_patch(create_site, replacement, COUNT(create)))
        return -1;
    encode_u32(replacement + 1, targets[2] - qi_site - 5);
    return stage_patch(qi_site, replacement, 8) ? 1 : -1;
}
static int prepare_audio_diagnostics(void)
{
    static const AudioDiagGuard guards[] = PSU_AUDIO_DIAG_GUARDS;
    static const u8 qi[] = PSU_AUDIO_DIAG_QI_SIG;
    const u32 targets[] = {(u32)hook_audio_diag_root, (u32)hook_audio_diag_create, (u32)hook_audio_diag_qi};
    return prepare_audio_diag_profile(guards, COUNT(guards), PSU_AUDIO_DIAG_ROOT_SITE, PSU_AUDIO_DIAG_ROOT_NATIVE,
                                      PSU_AUDIO_DIAG_CREATE_SITE, PSU_AUDIO_DIAG_QI_SITE, qi, targets);
}
#ifdef PSU_ENABLE_ONLINE_SPATIAL
static int prepare_online_audio_diagnostics(void)
{
    static const AudioDiagGuard guards[] = PSU_ONLINE_DIAG_GUARDS;
    static const u8 qi[] = PSU_ONLINE_DIAG_QI_SIG;
    const u32 targets[] = {(u32)hook_online_audio_diag_root, (u32)hook_audio_diag_create,
                           (u32)hook_online_audio_diag_qi};
    return prepare_audio_diag_profile(guards, COUNT(guards), PSU_ONLINE_DIAG_ROOT_SITE, PSU_ONLINE_DIAG_ROOT_NATIVE,
                                      PSU_ONLINE_DIAG_CREATE_SITE, PSU_ONLINE_DIAG_QI_SITE, qi, targets);
}
#endif
