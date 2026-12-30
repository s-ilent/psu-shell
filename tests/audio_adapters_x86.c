#include <stdint.h>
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
#define S __attribute__((stdcall))
#ifdef _WIN32
#define SYM "_"
#else
#define SYM ""
#endif
#include "../audio/prototype/refresh.h"
extern psu_audio_refresh_state psu_audio_effects;
extern void psu_audio_edi_eax(void), psu_audio_ebx_eax(void), psu_audio_eax_edx(void), psu_audio_eax_stack60(void),
    psu_audio_eax_ecx(void), psu_audio_eax_esi(void), psu_audio_eax_edi(void);
static int32_t recorded;
static void* seen;
static unsigned count;
static int32_t S mock(void* self, int32_t gain)
{
    seen = self;
    recorded = gain;
    ++count;
    return (int32_t)0x88780078u;
}
static void* vtable[16];
static void** object = vtable;
/* Use a dedicated naked fixture so compiler register allocation cannot mask stack/register bugs. */
__attribute__((naked)) static int32_t invoke(unsigned id, void* self, int32_t native)
{
    __asm__ volatile(
        "pushl %ebp\n pushl %ebx\n pushl %esi\n pushl %edi\n movl %esp,%ebp\n subl $0x70,%esp\n"
        "movl 24(%ebp),%eax\n movl 28(%ebp),%edx\n movl 20(%ebp),%ecx\n"
        "cmpl $0,%ecx\n jne 1f\n movl %edx,%edi\n calll " SYM "psu_audio_edi_eax\n jmp 9f\n"
        "1: cmpl $1,%ecx\n jne 2f\n movl %edx,%ebx\n calll " SYM "psu_audio_ebx_eax\n jmp 9f\n"
        "2: cmpl $2,%ecx\n jne 3f\n xchgl %eax,%edx\n calll " SYM "psu_audio_eax_edx\n jmp 9f\n"
        "3: cmpl $3,%ecx\n jne 4f\n movl %eax,0x60(%esp)\n movl %edx,%eax\n calll " SYM
        "psu_audio_eax_stack60\n jmp 9f\n"
        "4: cmpl $4,%ecx\n jne 5f\n movl %eax,%ecx\n movl %edx,%eax\n calll " SYM "psu_audio_eax_ecx\n jmp 9f\n"
        "5: cmpl $5,%ecx\n jne 6f\n movl %eax,%esi\n movl %edx,%eax\n calll " SYM "psu_audio_eax_esi\n jmp 9f\n"
        "6: movl %eax,%edi\n movl %edx,%eax\n calll " SYM "psu_audio_eax_edi\n"
        "9: leal -0x70(%ebp),%edx\n cmpl %esp,%edx\n je 8f\n ud2\n 8: movl %ebp,%esp\n popl %edi\n popl %esi\n popl "
        "%ebx\n popl %ebp\n retl");
}
int main(void)
{
    vtable[15] = (void*)mock;
    for (unsigned p = 0; p <= 100; p += 50)
    {
        __atomic_store_n(&psu_audio_effects.selected, p, __ATOMIC_RELAXED);
        for (unsigned i = 0; i < 7; i++)
        {
            seen = 0;
            recorded = 1;
            unsigned old = count;
            HOST_CHECK(invoke(i, &object, -300) == (int32_t)0x88780078u);
            HOST_CHECK(seen == &object && recorded == (p == 0 ? -10000 : p == 50 ? -902 : -300) && count == old + 1);
        }
    }
    printf("%u x86 adapter calls PASS\n", count);
}
