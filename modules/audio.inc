/* Startup-only gain; the existing native scheduler and COM ownership remain intact. */
#include "../core/audio_gain.h"
#include "../core/audio_speakers.h"
static unsigned short hook_audio_speakers(u32 raw)
{
    return psu_audio_speaker_channels(raw, 1);
}
typedef int32_t(WIN* AudioSetVolume)(void*, int32_t);
__attribute__((noinline, used)) int32_t WIN psu_audio_native_volume(void* self, int32_t native)
{
    AudioSetVolume call = (AudioSetVolume)(*(void***)self)[15];
    return call(self, psu_audio_gain(native, audio_effects_volume));
}
#define AUDIO_THUNK(name, pushes)                                                                                      \
    __attribute__((naked, noinline, used)) static void name(void)                                                      \
    {                                                                                                                  \
        __asm__ volatile(pushes "calll \"_psu_audio_native_volume@8\"\n\tretl");                                       \
    }
AUDIO_THUNK(hook_audio_edi_eax, "pushl %edi\n\tpushl %eax\n\t")
AUDIO_THUNK(hook_audio_ebx_eax, "pushl %ebx\n\tpushl %eax\n\t")
AUDIO_THUNK(hook_audio_eax_edx, "pushl %eax\n\tpushl %edx\n\t")
AUDIO_THUNK(hook_audio_eax_stack60, "pushl %eax\n\tpushl 0x68(%esp)\n\t")
AUDIO_THUNK(hook_audio_eax_ecx, "pushl %eax\n\tpushl %ecx\n\t")
AUDIO_THUNK(hook_audio_eax_esi, "pushl %eax\n\tpushl %esi\n\t")
AUDIO_THUNK(hook_audio_eax_edi, "pushl %eax\n\tpushl %edi\n\t")
#undef AUDIO_THUNK
