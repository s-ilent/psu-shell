/* Isolated x86 candidate, deliberately not included by trace.c. */
#include "gain.h"
#include "refresh.h"
#if !defined(__i386__) && !defined(_M_IX86)
#error x86 only
#endif
#define STDCALL __attribute__((stdcall))
#define NAKED __attribute__((naked, noinline, used))
/* Shared by the dormant audio owner adapter; no UI writer registered. */
psu_audio_refresh_state psu_audio_effects = PSU_AUDIO_REFRESH_INIT;
typedef int32_t(STDCALL* volume_fn)(void*, int32_t);
__attribute__((noinline, used)) int32_t STDCALL psu_audio_set_volume(void* self, int32_t native)
{
    volume_fn call = (volume_fn)(*(void***)self)[15];
    return call(self, psu_audio_gain(native, psu_audio_selected(&psu_audio_effects)));
}
#ifdef _WIN32
#define VOLUME_CALL "calll \"_psu_audio_set_volume@8\"\n\t"
#else
#define VOLUME_CALL "calll psu_audio_set_volume\n\t"
#endif
#define ADAPTER(name, pushes)                                                                                          \
    NAKED void name(void)                                                                                              \
    {                                                                                                                  \
        __asm__ volatile(pushes VOLUME_CALL "retl");                                                                   \
    }
ADAPTER(psu_audio_edi_eax, "pushl %edi\n\tpushl %eax\n\t")
ADAPTER(psu_audio_ebx_eax, "pushl %ebx\n\tpushl %eax\n\t")
ADAPTER(psu_audio_eax_edx, "pushl %eax\n\tpushl %edx\n\t")
/* CALL from original pre-push ESP; saved return + pushed volume = 8 bytes. */
ADAPTER(psu_audio_eax_stack60, "pushl %eax\n\tpushl 0x68(%esp)\n\t")
ADAPTER(psu_audio_eax_ecx, "pushl %eax\n\tpushl %ecx\n\t")
ADAPTER(psu_audio_eax_esi, "pushl %eax\n\tpushl %esi\n\t")
ADAPTER(psu_audio_eax_edi, "pushl %eax\n\tpushl %edi\n\t")
