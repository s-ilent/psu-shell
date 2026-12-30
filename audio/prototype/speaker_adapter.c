/* Dormant candidate for the single native CALL at 0x774F64, not installed. */
#include "../../core/audio_speakers.h"
uint16_t psu_audio_primary_channels(uint32_t raw)
{
    return psu_audio_speaker_channels(raw, 1);
}
