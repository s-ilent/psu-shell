#ifndef PSU_AUDIO_MUSIC_H
#define PSU_AUDIO_MUSIC_H
#include <stdint.h>
#include "gain.h"
/* Only the existing ADX update/destruction owner changes identities. UI
   publishes a scalar; output callbacks never dereference retained identities. */
typedef struct
{
    uintptr_t primary, output[2];
    unsigned requested, selected, generation, pending;
} psu_music_state;
#define PSU_MUSIC_INIT {0, {0, 0}, 100, 100, 0, 0}
static inline uintptr_t psu_music_primary(const psu_music_state* s)
{
    return __atomic_load_n(&s->primary, __ATOMIC_RELAXED);
}
static inline void psu_music_clear_outputs(psu_music_state* s)
{
    __atomic_store_n(&s->output[0], 0, __ATOMIC_RELAXED);
    __atomic_store_n(&s->output[1], 0, __ATOMIC_RELAXED);
}
static inline void psu_music_created(psu_music_state* s, uintptr_t primary)
{
    psu_music_clear_outputs(s);
    __atomic_add_fetch(&s->generation, 1u, __ATOMIC_RELAXED);
    __atomic_store_n(&s->pending, 0, __ATOMIC_RELAXED);
    __atomic_store_n(&s->selected, 100, __ATOMIC_RELAXED);
    __atomic_store_n(&s->primary, primary, __ATOMIC_RELAXED);
}
static inline void psu_music_destroying(psu_music_state* s, uintptr_t stream)
{
    if (stream && stream == psu_music_primary(s))
        psu_music_created(s, 0);
}
static inline int psu_music_request(psu_music_state* s, unsigned p)
{
    if (p > 100)
        return 0;
    __atomic_store_n(&s->requested, p, __ATOMIC_RELAXED);
    return 1;
}
/* Caller owns native ADX update lock. Return 1 when a refresh is required.
   Invalid/incomplete topology clears classification and defers selection. */
static inline int psu_music_select(psu_music_state* s, uintptr_t stream, uintptr_t a, uintptr_t b)
{
    if (!stream || stream != psu_music_primary(s))
        return 0;
    if (!a || !b || a == b)
    {
        if (__atomic_load_n(&s->selected, __ATOMIC_RELAXED) != 100)
            __atomic_store_n(&s->pending, 1, __ATOMIC_RELAXED);
        psu_music_clear_outputs(s);
        return 0;
    }
    unsigned p = __atomic_load_n(&s->requested, __ATOMIC_RELAXED);
    unsigned old = __atomic_load_n(&s->selected, __ATOMIC_RELAXED);
    int changed =
        a != __atomic_load_n(&s->output[0], __ATOMIC_RELAXED) || b != __atomic_load_n(&s->output[1], __ATOMIC_RELAXED);
    __atomic_store_n(&s->output[0], a, __ATOMIC_RELAXED);
    __atomic_store_n(&s->output[1], b, __ATOMIC_RELAXED);
    __atomic_store_n(&s->selected, p, __ATOMIC_RELAXED);
    if (p != old || (changed && p != 100))
        __atomic_store_n(&s->pending, 1, __ATOMIC_RELAXED);
    return __atomic_load_n(&s->pending, __ATOMIC_RELAXED) != 0;
}
static inline void psu_music_complete(psu_music_state* s, unsigned generation)
{
    if (__atomic_load_n(&s->generation, __ATOMIC_RELAXED) == generation)
        __atomic_store_n(&s->pending, 0, __ATOMIC_RELAXED);
}
static inline int32_t psu_music_gain(const psu_music_state* s, uintptr_t output, int32_t native)
{
    if (output && (output == __atomic_load_n(&s->output[0], __ATOMIC_RELAXED) ||
                   output == __atomic_load_n(&s->output[1], __ATOMIC_RELAXED)))
        return psu_audio_gain(native, __atomic_load_n(&s->selected, __ATOMIC_RELAXED));
    return native;
}
#endif
