/* Dormant offline x86 candidate. Called only at the native timer gate restore,
   under SNDF's existing critical section. Do not call from a UI thread. */
#include <stdint.h>
#include "refresh.h"
#if !defined(__i386__) && !defined(_M_IX86)
#error x86 only
#endif
extern psu_audio_refresh_state psu_audio_effects;
typedef void (*ordinary_fn)(unsigned, unsigned, unsigned, unsigned, unsigned);
typedef void (*spatial_fn)(unsigned, unsigned);
#ifndef PSU_AUDIO_REFRESH_FIXTURE
#define STATE_PTR (*(uint8_t* const volatile*)(uintptr_t)0xE94E18u)
#define ORDINARY ((ordinary_fn)(uintptr_t)0x7D1FA0u)
#define SPATIAL ((spatial_fn)(uintptr_t)0x7CF800u)
#else
extern uint8_t* psu_fixture_native_state;
extern void psu_fixture_ordinary(unsigned, unsigned, unsigned, unsigned, unsigned);
extern void psu_fixture_spatial(unsigned, unsigned);
#define STATE_PTR psu_fixture_native_state
#define ORDINARY psu_fixture_ordinary
#define SPATIAL psu_fixture_spatial
#endif
static void ordinary(void* unused)
{
    (void)unused;
    /* A001 matches all via zero mask; native excludes state FF and 3.
       This dispatch goes directly to the native gain recalculator. */
    ORDINARY(0xA001, 0, 0, 0, 0);
}
static void spatial(void* unused)
{
    (void)unused;
    /* A012 with bit 0x20 refreshes the native spatial bank. */
    SPATIAL(0xA012, 0x20);
}
__attribute__((noinline, used)) void psu_audio_refresh_locked(uint8_t* state)
{
    /* Fast unchanged policy path; do not walk banks on every 5 ms tick. */
    if (__atomic_load_n(&psu_audio_effects.requested, __ATOMIC_RELAXED) == psu_audio_selected(&psu_audio_effects))
        return;
    if (!state || state != STATE_PTR || state[0xD99] != 0)
        return;
    (void)psu_audio_refresh_tick(&psu_audio_effects, 1, ordinary, spatial, 0);
}
#ifdef _WIN32
#define LOCKED_CALL "calll _psu_audio_refresh_locked\n\t"
#else
#define LOCKED_CALL "calll psu_audio_refresh_locked\n\t"
#endif
/* 0x7CEBF6: replaces seven-byte mov byte ptr [eax+0xd99],1.
   Native gate stays zero until refresh returns; preserve all GPRs/flags. */
__attribute__((naked, noinline, used)) void psu_audio_refresh_gate(void)
{
    __asm__ volatile("pushfl\n\tpushal\n\tpushl %eax\n\t" LOCKED_CALL "addl $4,%esp\n\tpopal\n\tpopfl\n\t"
                     "movb $1,0xd99(%eax)\n\tretl");
}
