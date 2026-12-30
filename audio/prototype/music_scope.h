#ifndef PSU_MUSIC_SCOPE_H
#define PSU_MUSIC_SCOPE_H
#include <stdint.h>
#include "gain.h"
/* One writer under the native recursive registry lock. Only the tagged thread
   may consume the scope. No retained COM reference and no dereference of keys. */
typedef struct
{
    uintptr_t output;
    unsigned thread, percent;
} psu_music_scope;
static inline psu_music_scope psu_music_scope_enter(psu_music_scope* s, unsigned thread, uintptr_t output,
                                                    unsigned percent)
{
    psu_music_scope old = {s->output, __atomic_load_n(&s->thread, __ATOMIC_ACQUIRE), s->percent};
    __atomic_store_n(&s->thread, 0, __ATOMIC_RELEASE);
    s->output = output;
    s->percent = percent;
    __atomic_store_n(&s->thread, thread, __ATOMIC_RELEASE);
    return old;
}
static inline void psu_music_scope_leave(psu_music_scope* s, psu_music_scope old)
{
    (void)psu_music_scope_enter(s, old.thread, old.output, old.percent);
}
static inline int32_t psu_music_scope_gain(const psu_music_scope* s, unsigned thread, uintptr_t output, int32_t native)
{
    if (thread && thread == __atomic_load_n(&s->thread, __ATOMIC_ACQUIRE) && output && output == s->output)
        return psu_audio_gain(native, s->percent);
    return native;
}
#endif
