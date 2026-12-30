/* World positions are retained only for successfully submitted, ordinary
 * spatial voices. Generation and request-record validation prevent slot reuse
 * from applying a previous emitter's position to a different sound. */
#include "../../profiles/audio_persistence.h"
#include "../../profiles/audio_online.h"
#include "receipt.h"
#ifndef PSU_SPATIAL_PERSISTENCE_TEST
#define SPATIAL_STDCALL __attribute__((stdcall))
#define SPATIAL_THISCALL __attribute__((thiscall))
typedef struct
{
    uintptr_t state, owner, vtable, thread, enter, leave, submit, encode, trig, move, start, stop, tick;
} SpatialNative;
static const SpatialNative spatial_offline = {
    PSU_PERSIST_STATE,     PSU_SPATIAL_OWNER,  PSU_SPATIAL_VTABLE, PSU_PERSIST_THREAD_IAT, PSU_PERSIST_ENTER_IAT,
    PSU_PERSIST_LEAVE_IAT, PSU_SPATIAL_NATIVE, PSU_PERSIST_ENCODE, PSU_PERSIST_TRIG,       PSU_PERSIST_POSITION,
    PSU_PERSIST_START,     PSU_PERSIST_STOP,   PSU_PERSIST_TICK};
static const SpatialNative spatial_online = {PSU_ONLINE_STATE,
                                             PSU_ONLINE_SPATIAL_OWNER,
                                             PSU_ONLINE_SPATIAL_VTABLE,
                                             PSU_ONLINE_THREAD_IAT,
                                             PSU_ONLINE_ENTER_IAT,
                                             PSU_ONLINE_LEAVE_IAT,
                                             PSU_ONLINE_SPATIAL_NATIVE,
                                             0,
                                             0,
                                             PSU_ONLINE_POSITION,
                                             PSU_ONLINE_START,
                                             PSU_ONLINE_STOP,
                                             PSU_ONLINE_TICK};
/* Selected only at the checked native startup boundary, never mid-play. */
static const SpatialNative* spatial_native;
/* Profile entry points must forward to their own original even if startup
 * has not run. A null or different binding is never used for native calls. */
static int32_t spatial_forward(const SpatialNative* native, const uint32_t* voice, void* descriptor, uint32_t flags)
{
    return ((int32_t (*)(const uint32_t*, void*, uint32_t))native->submit)(voice, descriptor, flags);
}
#define SPATIAL_STATE() ((char*)(uintptr_t)*(const uint32_t*)spatial_native->state)
#define SPATIAL_OWNER() ((char*)(uintptr_t)*(const uint32_t*)spatial_native->owner)
#define SPATIAL_VTABLE() (spatial_native->vtable)
#define SPATIAL_THREAD() ((*(uint32_t(SPATIAL_STDCALL**)(void))spatial_native->thread)())
#define SPATIAL_ENTER(s) ((*(void(SPATIAL_STDCALL**)(void*))spatial_native->enter)((s) + PSU_PERSIST_LOCK))
#define SPATIAL_LEAVE(s) ((*(void(SPATIAL_STDCALL**)(void*))spatial_native->leave)((s) + PSU_PERSIST_LOCK))
#define SPATIAL_SUBMIT_NATIVE(id, d, flags)                                                                            \
    (((int32_t (*)(const uint32_t*, void*, uint32_t))spatial_native->submit)(id, d, flags))
#define SPATIAL_ENCODE(o, s, a, d, k)                                                                                  \
    (((unsigned char(SPATIAL_THISCALL*)(void*, const psu_spatial_vec*, uint16_t*, uint16_t*, float,                    \
                                        unsigned))spatial_native->encode)(o, s, a, d, k, 0))
#define SPATIAL_TRIG(a, s, c) (((void (*)(uint32_t, float*, float*))spatial_native->trig)(a, s, c))
#define SPATIAL_HAS_FALLBACK() (spatial_native->encode && spatial_native->trig)
#define SPATIAL_MOVE(id, p)                                                                                            \
    (((int32_t (*)(const uint32_t*, float, float, float, unsigned))spatial_native->move)(id, (p).x, (p).y, (p).z, 0))
#define SPATIAL_START() (((int32_t (*)(void))spatial_native->start)())
#define SPATIAL_STOP() (((int32_t (*)(void))spatial_native->stop)())
#define SPATIAL_TICK() (((uint32_t (*)(void))spatial_native->tick)())
#else
#ifndef SPATIAL_VTABLE
#define SPATIAL_VTABLE() PSU_SPATIAL_VTABLE
#endif
#ifndef SPATIAL_HAS_FALLBACK
#define SPATIAL_HAS_FALLBACK() 1
#endif
#endif

typedef struct
{
    uint32_t generation, record, kind, request;
    psu_spatial_vec source, origin, look, position;
    float factor;
} psu_persistent_voice;
static psu_persistent_voice persistent_voices[PSU_PERSIST_VOICES];
static unsigned persistent_count;
static uint32_t persistent_thread;
static uintptr_t persistent_owner, persistent_state;

static int spatial_vec_equal(psu_spatial_vec a, psu_spatial_vec b)
{
    return a.x == b.x && a.y == b.y && a.z == b.z;
}
static int spatial_vec_valid(psu_spatial_vec a)
{
    return psu_spatial_finite(a.x) && psu_spatial_finite(a.y) && psu_spatial_finite(a.z);
}
static void spatial_forget(unsigned i)
{
    if (persistent_voices[i].generation)
    {
        persistent_voices[i].generation = 0;
        --persistent_count;
    }
}
static void spatial_reset(void)
{
    for (unsigned i = 0; i < PSU_PERSIST_VOICES; ++i)
        persistent_voices[i].generation = 0;
    persistent_count = 0;
    persistent_owner = persistent_state = 0;
}
static int spatial_owned_thread(void)
{
    uint32_t tid = __atomic_load_n(&persistent_thread, __ATOMIC_ACQUIRE);
    return tid && tid == SPATIAL_THREAD();
}
static char* spatial_bank(char* s, unsigned i)
{
    return s + PSU_PERSIST_BANK + i * PSU_PERSIST_STRIDE;
}
static int spatial_slot(char* s, const uint32_t* voice)
{
    uintptr_t base = (uintptr_t)s + PSU_PERSIST_BANK + PSU_PERSIST_GENERATION, p = (uintptr_t)voice;
    if (p < base || p - base >= PSU_PERSIST_VOICES * PSU_PERSIST_STRIDE || (p - base) % PSU_PERSIST_STRIDE)
        return -1;
    return (int)((p - base) / PSU_PERSIST_STRIDE);
}
static int spatial_record(char* owner, uintptr_t p)
{
    uintptr_t base = (uintptr_t)owner + PSU_PERSIST_RECORDS;
    if (p < base || p - base >= PSU_PERSIST_RECORD_COUNT * PSU_PERSIST_RECORD_STRIDE ||
        (p - base) % PSU_PERSIST_RECORD_STRIDE)
        return -1;
    return (int)((p - base) / PSU_PERSIST_RECORD_STRIDE);
}
static int spatial_record_matches(char* owner, char* bank, const psu_persistent_voice* v)
{
    char* r = owner + PSU_PERSIST_RECORDS + v->record * PSU_PERSIST_RECORD_STRIDE;
    uint32_t kind = spatial_word(r, 0);
    return kind == v->kind && spatial_word(r, 4) == v->request &&
           spatial_word(r, 8) == (uintptr_t)(bank + PSU_PERSIST_GENERATION) &&
           spatial_vec_equal(*(const psu_spatial_vec*)(r + 0x18), v->source);
}
/* Direct continuous projection for ordinary poses; retain the native polar
 * path for undefined horizontal listener yaw. Culling stays disabled for
 * an already playing voice, as in H11. */
static int spatial_reproject(char* owner, const psu_persistent_voice* v, psu_spatial_vec origin, psu_spatial_vec look,
                             psu_spatial_vec* out)
{
    if (!spatial_vec_valid(origin) || !spatial_vec_valid(look) || !spatial_vec_valid(v->source) ||
        !psu_spatial_finite(v->factor) || v->factor < 0)
        return 0;
    double dx = (double)v->source.x - origin.x, dy = (double)v->source.y - origin.y,
           dz = (double)v->source.z - origin.z;
    double squared = dx * dx + dy * dy + dz * dz;
    if (!psu_spatial_finite(squared))
        return 0;
    double scaled = squared * v->factor;
    if (!(scaled >= 0 && scaled < 10485760000.0))
        return 0; /* distance WORD < 65536 */
    if (psu_spatial_project(out, &v->source, &origin, &look, v->factor))
        return 1;
    if (!SPATIAL_HAS_FALLBACK())
        return 0;
    uint16_t angle = 0, distance = 0;
    if (!SPATIAL_ENCODE(owner, &v->source, &angle, &distance, v->factor))
        return 0;
    float sn, cs, radius = distance * 0.05000000074505806f;
    SPATIAL_TRIG((uint32_t)((double)(angle ? angle : 360) * 182.04443359375), &sn, &cs);
    *out = (psu_spatial_vec){sn * radius, 0, cs * radius};
    if (!spatial_vec_valid(*out))
        return 0;
    (void)psu_spatial_elevate(out, &v->source, &origin);
    return spatial_vec_valid(*out);
}
/* Called only inside the original synchronous world submission. Capture the
 * value, not the source/COM pointer. The game publishes new records after the
 * descriptor, so their ownership is validated at the next native tick. */
static void spatial_remember(char* state, char* owner, const SpatialReceipt* receipt, const uint32_t* voice,
                             const void* descriptor, int32_t hr)
{
    int index = spatial_slot(state, voice);
    if (index < 0)
        return;
    unsigned i = (unsigned)index;
    spatial_forget(i);
    if (hr < 0 || !receipt || !owner || receipt->owner != (uintptr_t)owner ||
        spatial_word(owner, 0) != SPATIAL_VTABLE() || spatial_word(descriptor, 0) != 64)
        return;
    if (!receipt->source || !spatial_vec_valid(*receipt->source) || !psu_spatial_finite(receipt->factor) ||
        receipt->factor < 0)
        return;
    int record = spatial_record(owner, receipt->record);
    if (record < 0 || (receipt->kind != 2 && receipt->kind != 4))
        return;
    char* bank = spatial_bank(state, i);
    uint32_t generation = spatial_word(bank, PSU_PERSIST_GENERATION);
    if (!generation || bank[0] != 4 || !spatial_word(bank, PSU_PERSIST_3D))
        return;
    if (persistent_owner != (uintptr_t)owner || persistent_state != (uintptr_t)state)
    {
        spatial_reset();
        persistent_owner = (uintptr_t)owner;
        persistent_state = (uintptr_t)state;
    }
    psu_persistent_voice* v = &persistent_voices[i];
    v->kind = receipt->kind;
    v->request = receipt->request;
    v->record = (unsigned)record;
    v->source = *receipt->source;
    v->factor = receipt->factor;
    v->origin = *(const psu_spatial_vec*)(owner + PSU_SPATIAL_ORIGIN);
    v->look = *(const psu_spatial_vec*)(owner + PSU_PERSIST_LOOK);
    v->position = *(const psu_spatial_vec*)((const char*)descriptor + 4);
    v->generation = generation;
    ++persistent_count;
}
static int32_t spatial_submit_receipt(const SpatialReceipt* receipt, const uint32_t* voice, void* descriptor,
                                      uint32_t flags)
{
    if (!spatial_owned_thread())
        return SPATIAL_SUBMIT_NATIVE(voice, descriptor, flags);
    char *state = SPATIAL_STATE(), *owner = SPATIAL_OWNER();
    if (!state || !descriptor || spatial_slot(state, voice) < 0)
        return SPATIAL_SUBMIT_NATIVE(voice, descriptor, flags);
    SPATIAL_ENTER(state);
    int32_t hr = SPATIAL_SUBMIT_NATIVE(voice, descriptor, flags);
    spatial_remember(state, owner, flags == 0 ? receipt : 0, voice, descriptor, hr);
    SPATIAL_LEAVE(state);
    return hr;
}
/* Only this frame parser is offline-specific. The shared receipt carries
 * expected post-play publication fields, not a borrowed native frame. */
static int spatial_offline_receipt(const void* frame, SpatialReceipt* out)
{
    uintptr_t owner = 0;
    const psu_spatial_vec* source = spatial_source(frame, &owner);
    if (!source)
        return 0;
    const char* caller = (const char*)(uintptr_t)spatial_word(frame, 0);
    unsigned ret = spatial_word(frame, 4);
    uintptr_t record = spatial_word(caller, -8);
    if (spatial_record((char*)owner, record) < 0)
        return 0;
    union
    {
        uint32_t bits;
        float value;
    } factor;
    factor.bits = spatial_word(caller, (ret == 0x76fc3b || ret == 0x76fd5a) ? 0x1c : 0x18);
    const char* r = (const char*)record;
    out->owner = owner;
    out->record = record;
    out->source = source;
    out->factor = factor.value;
    out->kind = ret == 0x76f6ab ? 2u : (ret == 0x76fd5a || ret == 0x77052b ? 4u : spatial_word(r, 0));
    out->request = ret == 0x76fd5a
                       ? spatial_word(caller, 0xc)
                       : (ret == 0x76f6ab || ret == 0x77052b ? spatial_word(caller, 8) : spatial_word(r, 4));
    return 1;
}
__attribute__((noinline, used)) int32_t psu_spatial_submit(const void* frame, const uint32_t* voice, void* descriptor,
                                                           uint32_t flags)
{

#ifndef PSU_SPATIAL_PERSISTENCE_TEST
    if (spatial_native != &spatial_offline)
        return spatial_forward(&spatial_offline, voice, descriptor, flags);
#endif
    /* Native worker/early calls must not inspect game-owned frames or records. */
    if (!spatial_owned_thread())
        return SPATIAL_SUBMIT_NATIVE(voice, descriptor, flags);
    SpatialReceipt receipt;
    int known = flags == 0 && descriptor && spatial_word(descriptor, 0) == 64 &&
                spatial_offline_receipt(frame, &receipt) && spatial_receipt_valid(&receipt);
    if (known)
        psu_elevation_descriptor(frame, descriptor);
    return spatial_submit_receipt(known ? &receipt : 0, voice, descriptor, flags);
}
/* The timer can retire or recycle a voice while the game computes a new
 * position. Validate under the native lock both before and after the math. */
static int spatial_voice_matches(char* state, char* owner, unsigned i)
{
    psu_persistent_voice* v = &persistent_voices[i];
    char* bank = spatial_bank(state, i);
    return v->generation && bank[0] == 4 && spatial_word(bank, PSU_PERSIST_GENERATION) == v->generation &&
           spatial_word(bank, PSU_PERSIST_3D) && spatial_record_matches(owner, bank, v);
}
static void spatial_refresh(void)
{
    if (!spatial_owned_thread() || !persistent_count)
        return;
    char *state = SPATIAL_STATE(), *owner = SPATIAL_OWNER();
    if (!state || !owner || (uintptr_t)owner != persistent_owner || (uintptr_t)state != persistent_state ||
        spatial_word(owner, 0) != SPATIAL_VTABLE())
    {
        spatial_reset();
        return;
    }
    const psu_spatial_vec origin = *(const psu_spatial_vec*)(owner + PSU_SPATIAL_ORIGIN),
                          look = *(const psu_spatial_vec*)(owner + PSU_PERSIST_LOOK);
    /* Only this game thread owns sidecars and the listener pose. Middleware
     * bank fields are never inspected outside the existing timer lock. */
    struct
    {
        unsigned index;
        uint32_t generation;
        psu_spatial_vec position;
    } pending[PSU_PERSIST_VOICES];
    unsigned count = 0;
    SPATIAL_ENTER(state);
    if (state[PSU_PERSIST_DISABLE_3D])
    {
        spatial_reset();
        SPATIAL_LEAVE(state);
        return;
    }
    for (unsigned i = 0; i < PSU_PERSIST_VOICES; ++i)
    {
        psu_persistent_voice* v = &persistent_voices[i];
        if (!v->generation)
            continue;
        if (!spatial_voice_matches(state, owner, i))
        {
            spatial_forget(i);
            continue;
        }
        if (spatial_bank(state, i)[1] != 1 || !state[PSU_PERSIST_POSITION_ENABLED])
            continue;
        if (spatial_vec_equal(origin, v->origin) && spatial_vec_equal(look, v->look))
            continue;
        pending[count].index = i;
        pending[count].generation = v->generation;
        ++count;
    }
    SPATIAL_LEAVE(state);
    if (!count)
        return;
    unsigned ready = 0;
    for (unsigned j = 0; j < count; ++j)
    {
        unsigned i = pending[j].index;
        psu_spatial_vec position;
        if (!spatial_reproject(owner, &persistent_voices[i], origin, look, &position))
            continue;
        pending[ready].index = i;
        pending[ready].generation = pending[j].generation;
        pending[ready].position = position;
        ++ready;
    }
    if (!ready)
        return;
    if (SPATIAL_STATE() != state || SPATIAL_OWNER() != owner || !spatial_owned_thread())
        return;
    SPATIAL_ENTER(state);
    if (state[PSU_PERSIST_DISABLE_3D])
    {
        spatial_reset();
        SPATIAL_LEAVE(state);
        return;
    }
    for (unsigned j = 0; j < ready; ++j)
    {
        unsigned i = pending[j].index;
        psu_persistent_voice* v = &persistent_voices[i];
        if (v->generation != pending[j].generation)
            continue;
        if (!spatial_voice_matches(state, owner, i))
        {
            spatial_forget(i);
            continue;
        }
        if (spatial_bank(state, i)[1] != 1 || !state[PSU_PERSIST_POSITION_ENABLED])
            continue;
        psu_spatial_vec position = pending[j].position;
        if (!spatial_vec_equal(position, v->position))
        {
            uint32_t id = v->generation;
            if (SPATIAL_MOVE(&id, position) < 0)
            {
                spatial_forget(i);
                continue;
            }
            v->position = position;
        }
        v->origin = origin;
        v->look = look;
    }
    SPATIAL_LEAVE(state);
}
static int32_t spatial_start(void)
{
    __atomic_store_n(&persistent_thread, 0, __ATOMIC_RELEASE);
    spatial_reset();
    int32_t hr = SPATIAL_START();
    if (hr == 0)
        __atomic_store_n(&persistent_thread, SPATIAL_THREAD(), __ATOMIC_RELEASE);
    return hr;
}
static int32_t spatial_stop(void)
{
    __atomic_store_n(&persistent_thread, 0, __ATOMIC_RELEASE);
    spatial_reset();
    return SPATIAL_STOP();
}
static uint32_t spatial_tick(void)
{
    uint32_t result = SPATIAL_TICK();
    spatial_refresh();
    return result;
}
static int32_t hook_spatial_stop(void)
{
#ifndef PSU_SPATIAL_PERSISTENCE_TEST
    if (spatial_native != &spatial_offline)
        return ((int32_t (*)(void))spatial_offline.stop)();
#endif
    return spatial_stop();
}
static uint32_t hook_spatial_tick(void)
{
#ifndef PSU_SPATIAL_PERSISTENCE_TEST
    if (spatial_native != &spatial_offline)
        return ((uint32_t (*)(void))spatial_offline.tick)();
#endif
    return spatial_tick();
}
static int32_t hook_spatial_start(void)
{
#ifndef PSU_SPATIAL_PERSISTENCE_TEST
    spatial_native = &spatial_offline;
#endif
    return spatial_start();
}
#ifndef PSU_SPATIAL_PERSISTENCE_TEST
__attribute__((used)) static int32_t hook_online_spatial_start(void)
{
    spatial_native = &spatial_online;
    return spatial_start();
}
__attribute__((used)) static int32_t hook_online_spatial_stop(void)
{
    if (spatial_native != &spatial_online)
        return ((int32_t (*)(void))spatial_online.stop)();
    return spatial_stop();
}
__attribute__((used)) static uint32_t hook_online_spatial_tick(void)
{
    if (spatial_native != &spatial_online)
        return ((uint32_t (*)(void))spatial_online.tick)();
    return spatial_tick();
}
#endif
