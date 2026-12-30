#ifndef PSU_AUDIO_REFRESH_H
#define PSU_AUDIO_REFRESH_H
/* One atomic request from the UI; only the native audio owner selects it.
   No pointers, native state or COM ownership cross the publication boundary. */
typedef struct
{
    unsigned requested;
    unsigned selected;
} psu_audio_refresh_state;
#define PSU_AUDIO_REFRESH_INIT {100u, 100u}
typedef void (*psu_audio_refresh_fn)(void* context);
static inline unsigned psu_audio_selected(const psu_audio_refresh_state* state)
{
    return __atomic_load_n(&state->selected, __ATOMIC_RELAXED);
}
static inline int psu_audio_request(psu_audio_refresh_state* state, unsigned percent)
{
    if (percent > 100u)
        return 0;
    __atomic_store_n(&state->requested, percent, __ATOMIC_RELAXED);
    return 1;
}
/* Exactly one owner, already holding the native lock. selected is the policy
   used for new native SetVolume calls, NOT a successful playback receipt.
   A request arriving during refresh is deferred to the next owner tick. */
static inline int psu_audio_refresh_tick(psu_audio_refresh_state* state, int owner_ready, psu_audio_refresh_fn ordinary,
                                         psu_audio_refresh_fn spatial, void* context)
{
    unsigned next = __atomic_load_n(&state->requested, __ATOMIC_RELAXED);
    if (!owner_ready || next > 100u || next == psu_audio_selected(state))
        return 0;
    __atomic_store_n(&state->selected, next, __ATOMIC_RELAXED);
    ordinary(context);
    spatial(context);
    return 1;
}
#endif
