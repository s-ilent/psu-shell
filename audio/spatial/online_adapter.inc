/* AOTI online reference only. No admission until the shared profile owner
 * enables this adapter. Keep source context on the synchronous call stack. */
#include "receipt.h"
#include "../../profiles/audio_online.h"
#include <stdint.h>
static int online_spatial_context(const uint32_t* frame, void* descriptor, uintptr_t owner, uintptr_t return_site,
                                  SpatialReceipt* receipt)
{
    if (!frame || !descriptor || !receipt || frame[1] != return_site || !frame[0] || !owner)
        return 0;
    const uint32_t* scope = (const uint32_t*)(uintptr_t)frame[0];
    if (scope[2] != owner || !scope[3] || !frame[2] || !frame[3] || scope[6] != frame[2] || scope[7] != frame[3])
        return 0;
    switch (scope[5])
    {
#define R(site)                                                                                                        \
    case (site) + 5:                                                                                                   \
        break;
        PSU_ONLINE_SPATIAL_ROUTES(R)
#undef R
    default:
        return 0;
    }
    if (*(const uint32_t*)owner != PSU_ONLINE_SPATIAL_VTABLE || *(const uint32_t*)descriptor != 64)
        return 0;
    union
    {
        uint32_t bits;
        float value;
    } factor;
    factor.bits = scope[4];
    psu_spatial_vec* p = (psu_spatial_vec*)((char*)descriptor + 4);
    const psu_spatial_vec* source = (const psu_spatial_vec*)(uintptr_t)scope[3];
    const psu_spatial_vec* origin = (const psu_spatial_vec*)(owner + 0x594);
    const psu_spatial_vec* look = (const psu_spatial_vec*)(owner + 0x5a0);
    uintptr_t record = scope[1], first = owner + 0x14;
    if (record < first || record - first >= 32 * 0x2c || (record - first) % 0x2c)
        return 0;
    const uint32_t* r = (const uint32_t*)record;
    receipt->owner = owner;
    receipt->record = record;
    receipt->source = source;
    receipt->factor = factor.value;
    switch (scope[5])
    {
    case 0x753874:
        receipt->kind = 2;
        receipt->request = scope[18];
        break;
    case 0x753dea:
        receipt->kind = 4;
        receipt->request = scope[20];
        break;
    case 0x75442d:
        receipt->kind = 4;
        receipt->request = scope[18];
        break;
    default:
        receipt->kind = r[0];
        receipt->request = r[1];
        break;
    }
    if (!spatial_receipt_valid(receipt))
        return 0;
    if (!(p->y == 0.f && psu_spatial_finite(p->x) && psu_spatial_finite(p->z) &&
          psu_spatial_project(p, source, origin, look, factor.value)))
        (void)psu_spatial_elevate(p, source, origin);
    return 1;
}
#if !defined(PSU_ONLINE_SPATIAL_HOST_TEST) || defined(PSU_SPATIAL_PERSISTENCE_TEST)
/* Thread check precedes every game-side frame/record read. */
static int32_t spatial_online_submit_owned(const uint32_t* frame, const uint32_t* voice, void* descriptor,
                                           uint32_t flags, uintptr_t return_site)
{
    if (!spatial_owned_thread())
        return SPATIAL_SUBMIT_NATIVE(voice, descriptor, flags);
    SpatialReceipt receipt;
    int known = flags == 0 && online_spatial_context(frame, descriptor, (uintptr_t)SPATIAL_OWNER(), return_site, &receipt);
    return spatial_submit_receipt(known ? &receipt : 0, voice, descriptor, flags);
}
#endif
#ifndef PSU_ONLINE_SPATIAL_HOST_TEST
extern const char psu_online_decode_return[];
__attribute__((noinline, used)) static int32_t psu_online_submit(const uint32_t* frame, const uint32_t* voice,
                                                                 void* descriptor, uint32_t flags)
{
    if (spatial_native != &spatial_online)
        return spatial_forward(&spatial_online, voice, descriptor, flags);
    return spatial_online_submit_owned(frame, voice, descriptor, flags, (uintptr_t)psu_online_decode_return);
}
/* Each route replaces mov ecx,owner; call [vtable+0xc]. The original
 * arguments remain in place. The new EBP frame encloses the native call;
 * its unique return site and both argument pointers identify the scope. */
__attribute__((naked, noinline, used)) static void psu_online_world_dispatch(void)
{
    __asm__ volatile("pushl %ebp\n\tmovl %esp,%ebp\n\tmovl 8(%ebp),%ecx\n\t"
                     "pushl 28(%ebp)\n\tpushl 24(%ebp)\n\tmovl (%ecx),%eax\n\tcalll *12(%eax)\n\t"
                     ".globl _psu_online_decode_return\n_psu_online_decode_return:\n\t"
                     "movl %ebp,%esp\n\tpopl %ebp\n\taddl $16,%esp\n\tretl $8");
}
#define ONLINE_ROUTE(name, arguments)                                                                                  \
    __attribute__((naked, noinline, used)) static void name(void)                                                      \
    {                                                                                                                  \
        __asm__ volatile(arguments "jmp _psu_online_world_dispatch");                                                  \
    }
ONLINE_ROUTE(hook_online_spatial_0, "pushl 0x44(%esp)\n\tpushl %ebx\n\tpushl %esi\n\tpushl %edi\n\t")
ONLINE_ROUTE(hook_online_spatial_1, "pushl 0x4c(%esp)\n\tpushl %ebp\n\tpushl %edi\n\tpushl %esi\n\t")
ONLINE_ROUTE(hook_online_spatial_2, "pushl 0x4c(%esp)\n\tpushl %ebp\n\tpushl %edi\n\tpushl %esi\n\t")
ONLINE_ROUTE(hook_online_spatial_3, "pushl 0x40(%esp)\n\tpushl 0x38(%esp)\n\tpushl %edi\n\tpushl %esi\n\t")
ONLINE_ROUTE(hook_online_spatial_4, "pushl 0x44(%esp)\n\tpushl %ebp\n\tpushl %edi\n\tpushl %esi\n\t")
#undef ONLINE_ROUTE
__attribute__((naked, noinline, used)) static void hook_online_spatial_submit(void)
{
    __asm__ volatile("pushl 12(%esp)\n\tpushl 12(%esp)\n\tpushl 12(%esp)\n\tpushl %ebp\n\t"
                     "calll _psu_online_submit\n\taddl $16,%esp\n\tretl");
}
#endif
