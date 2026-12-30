#ifndef PSU_CONFIG_PARSE_H
#define PSU_CONFIG_PARSE_H
#include "feature_ids.h"
/* Include after the project's u32 and controller type declarations.
   The caller owns the published values and the profile list. Invalid input
   leaves both unchanged; the supplied allocator owns all profile storage. */
typedef struct
{
    u32 flags, audio_speakers, audio_effects, effect_capacity, distance, dof;
    u32 low_detail, high_detail, model_capacity, fov, w, h, scale, samples, phases, rate;
} PsuStartupConfig;
#ifdef HOST_TEST
#define PSU_CONFIG_LINKAGE static
#else
#define PSU_CONFIG_LINKAGE
#endif
PSU_CONFIG_LINKAGE int psu_config_parse(const char* buf, u32 len, PsuStartupConfig* out,
                                      CaConfig* controller, CaProfiles* profiles,
                                      CaAlloc allocate, CaFree release);
#ifndef HOST_TEST
/* One startup read, 0 = missing, 1 = accepted, -1 = invalid/unreadable. */
int psu_config_load(HANDLE dll, PsuStartupConfig* out, CaConfig* controller, CaProfiles* profiles,
                    CaAlloc allocate, CaFree release);
#endif
#endif
