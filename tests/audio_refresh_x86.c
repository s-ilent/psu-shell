#include <stdint.h>
#include "../audio/prototype/refresh.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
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
extern psu_audio_refresh_state psu_audio_effects;
extern void psu_audio_refresh_gate(void);
static uint8_t state[0xda0];
uint8_t* psu_fixture_native_state = state;
static unsigned ordinary_calls, spatial_calls;
void psu_fixture_ordinary(unsigned a, unsigned b, unsigned c, unsigned d, unsigned e)
{
    HOST_CHECK(a == 0xa001 && !b && !c && !d && !e && state[0xd99] == 0);
    HOST_CHECK(ordinary_calls == spatial_calls);
    ++ordinary_calls;
}
void psu_fixture_spatial(unsigned a, unsigned b)
{
    HOST_CHECK(a == 0xa012 && b == 0x20 && state[0xd99] == 0);
    HOST_CHECK(ordinary_calls == spatial_calls + 1);
    ++spatial_calls;
}
#ifdef _WIN32
#define GATE "calll _psu_audio_refresh_gate\n"
#else
#define GATE "calll psu_audio_refresh_gate\n"
#endif
/* Real thunk; verifies all GPRs, stack, selected flag bits and original write. */
__attribute__((naked)) static void invoke(uint8_t* p)
{
    __asm__ volatile("pushl %ebp\n pushl %ebx\n pushl %esi\n pushl %edi\n"
                     "movl 20(%esp),%eax\n movl %esp,%ebp\n"
                     "movl $0x12345678,%ebx\n movl $0x23456789,%ecx\n movl $0x3456789a,%edx\n"
                     "movl $0x456789ab,%esi\n movl $0x56789abc,%edi\n stc\n" GATE
                     "jnc 9f\n cmpl %esp,%ebp\n jne 9f\n cmpl 20(%esp),%eax\n jne 9f\n"
                     "cmpl $0x12345678,%ebx\n jne 9f\n cmpl $0x23456789,%ecx\n jne 9f\n"
                     "cmpl $0x3456789a,%edx\n jne 9f\n cmpl $0x456789ab,%esi\n jne 9f\n"
                     "cmpl $0x56789abc,%edi\n jne 9f\n cmpb $1,0xd99(%eax)\n jne 9f\n"
                     "popl %edi\n popl %esi\n popl %ebx\n popl %ebp\n retl\n 9: ud2");
}
int main(void)
{
    HOST_CHECK(psu_audio_request(&psu_audio_effects, 50));
    invoke(state);
    HOST_CHECK(ordinary_calls == 1 && spatial_calls == 1 && psu_audio_selected(&psu_audio_effects) == 50);
    state[0xd99] = 0;
    invoke(state);
    HOST_CHECK(ordinary_calls == 1);
    HOST_CHECK(psu_audio_request(&psu_audio_effects, 0));
    invoke(state);
    HOST_CHECK(ordinary_calls == 1);
    state[0xd99] = 0;
    invoke(state);
    HOST_CHECK(ordinary_calls == 2 && psu_audio_selected(&psu_audio_effects) == 0);
    state[0xd99] = 0;
    HOST_CHECK(psu_audio_request(&psu_audio_effects, 100));
    invoke(state);
    HOST_CHECK(ordinary_calls == 3 && spatial_calls == 3 && psu_audio_selected(&psu_audio_effects) == 100);
    puts("5 native-shaped x86 gate calls PASS");
}
