/* Native descriptor interception; world-source classification shared with persistence. */
#include "projection.h"
#include "../../profiles/audio_persistence.h"
#include "../../profiles/audio_spatial.h"
#include <stdint.h>
#if !defined(__i386__) && !defined(_M_IX86) && !defined(PSU_SPATIAL_HOST_TEST)
#error x86 only
#endif
static uint32_t spatial_word(const void* p, int offset)
{
    return *(const uint32_t*)((const char*)p + offset);
}
/* decoder EBP: saved caller EBP, return address, voice pair, polar pair. */
static const psu_spatial_vec* spatial_source(const void* frame, uintptr_t* owner_key)
{
    if (!frame)
        return 0;
    uint32_t ret = spatial_word(frame, 4);
    int source_offset, polar_offset, owner_offset;
    switch (ret)
    {
#define ROUTE(address, source, polar, owner)                                                                           \
    case address:                                                                                                      \
        source_offset = source;                                                                                        \
        polar_offset = polar;                                                                                          \
        owner_offset = owner;                                                                                          \
        break;
        PSU_SPATIAL_ROUTES(ROUTE)
#undef ROUTE
    default:
        return 0;
    }
    const char* caller = (const char*)(uintptr_t)spatial_word(frame, 0);
    if (!caller || spatial_word(frame, 12) != (uintptr_t)(caller + polar_offset))
        return 0;
    uintptr_t owner = spatial_word(caller, owner_offset);
    if (!owner || owner != *(const uint32_t*)(uintptr_t)PSU_SPATIAL_OWNER ||
        spatial_word((const void*)owner, 0) != PSU_SPATIAL_VTABLE)
        return 0;
    *owner_key = owner;
    return (const psu_spatial_vec*)(uintptr_t)spatial_word(caller, source_offset);
}
__attribute__((noinline, used)) void psu_elevation_descriptor(const void* frame, void* descriptor)
{
    if (!descriptor || spatial_word(descriptor, 0) != 64)
        return;
    uintptr_t owner = 0;
    const psu_spatial_vec* source = spatial_source(frame, &owner);
    if (!source)
        return;
    const psu_spatial_vec* origin = (const psu_spatial_vec*)(owner + PSU_SPATIAL_ORIGIN);
    psu_spatial_vec* position = (psu_spatial_vec*)((char*)descriptor + 4);
    const char* caller = (const char*)(uintptr_t)spatial_word(frame, 0);
    unsigned ret = spatial_word(frame, 4);
    union
    {
        uint32_t bits;
        float value;
    } factor;
    factor.bits = spatial_word(caller, (ret == 0x76fc3b || ret == 0x76fd5a) ? 0x1c : 0x18);
    const psu_spatial_vec* look = (const psu_spatial_vec*)(owner + PSU_PERSIST_LOOK);
    /* Do not touch malformed or non-native descriptors. The original polar
     * encoder/decoder has already decided admission and culling. */
    if (position->y == 0.f && psu_spatial_finite(position->x) && psu_spatial_finite(position->z) &&
        psu_spatial_project(position, source, origin, look, factor.value))
        return;
    (void)psu_spatial_elevate(position, source, origin);
}
#if !defined(PSU_SPATIAL_HOST_TEST) || defined(PSU_SPATIAL_PERSISTENCE_TEST)
#include "persistent_adapter.inc"
#endif
#ifndef PSU_SPATIAL_HOST_TEST
/* Copy the original three cdecl arguments, append decoder EBP, and return
 * the original HRESULT. Native caller still removes its own arguments. */
__attribute__((naked, noinline, used)) static void hook_spatial_elevation(void)
{
    __asm__ volatile("pushl 12(%esp)\n\tpushl 12(%esp)\n\tpushl 12(%esp)\n\tpushl %ebp\n\t"
                     "calll _psu_spatial_submit\n\taddl $16,%esp\n\tretl");
}
#endif
#ifndef PSU_SPATIAL_HOST_TEST
#include "online_adapter.inc"
#endif
