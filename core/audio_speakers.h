#ifndef PSU_AUDIO_SPEAKERS_H
#define PSU_AUDIO_SPEAKERS_H
#include <stdint.h>
/* DSSPEAKER_CONFIG extracts the low byte. Preserve the native unknown fallback. */
static inline uint16_t psu_audio_speaker_channels(uint32_t raw, int modern)
{
    static const uint16_t channels[10] = {2, 2, 1, 4, 2, 5, 6, 8, 8, 6};
    uint32_t layout = modern ? raw & 0xffu : raw;
    return layout < (modern ? 10u : 8u) ? channels[layout] : 2;
}
#endif
