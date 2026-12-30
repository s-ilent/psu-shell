#include "../core/audio_speakers.h"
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
extern uint16_t psu_audio_primary_channels(uint32_t raw);
int main(void)
{
    const uint16_t expected[] = {2, 2, 1, 4, 2, 5, 6, 8, 8, 6};
    unsigned checks = 0;
    for (unsigned raw = 0; raw < 256; ++raw)
    {
        HOST_CHECK(psu_audio_speaker_channels(raw, 0) == (raw < 8 ? expected[raw] : 2));
        for (unsigned geometry = 0; geometry < 256; ++geometry)
        {
            uint32_t cfg = raw | (geometry << 16);
            HOST_CHECK(psu_audio_primary_channels(cfg) == (raw < 10 ? expected[raw] : 2));
            ++checks;
        }
    }
    HOST_CHECK(psu_audio_primary_channels(UINT32_MAX) == 2);
    HOST_CHECK(psu_audio_primary_channels(0x12340009) == 6);
    printf("%u speaker layouts/geometry combinations PASS\n", checks);
}
