/* Dormant AOTI x86 candidate; never call the native update from a UI thread. */
#include "music.h"
#include "music_scope.h"
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
#if !defined(__i386__) && !defined(_M_IX86)
#error x86 only
#endif
#define STDCALL __attribute__((stdcall))
#define NAKED __attribute__((naked, noinline, used))
psu_music_state psu_audio_music = PSU_MUSIC_INIT;
typedef void* (*create_fn)(void*, void*, unsigned);
typedef void (*stream_fn)(void*);
typedef int32_t (*ordinary_fn)(void*, float);
static psu_music_scope scope;
typedef int32_t(STDCALL* volume_fn)(void*, int32_t);
#ifndef PSU_MUSIC_FIXTURE
#define ORDINARY ((ordinary_fn)(uintptr_t)0x74d2d0u)
#define LOCK_POINTER (*(void* volatile*)(uintptr_t)0xa5ed64u)
#define LOCK ((int32_t (*)(void*))(uintptr_t)0x748040u)
#define UNLOCK ((int32_t (*)(void*))(uintptr_t)0x7480f0u)
#define THREAD_ID() ((unsigned)GetCurrentThreadId())
#define CREATE ((create_fn)(uintptr_t)0x7fffe0u)
#define DESTROY ((stream_fn)(uintptr_t)0x800f40u)
#define UPDATE ((stream_fn)(uintptr_t)0x801d30u)
#define DISPATCH_ASM "movl $0x801420,%edx\n\tcalll *%edx\n\t"
#else
extern int32_t psu_fixture_ordinary(void*, float);
extern int32_t psu_fixture_lock(void*);
extern int32_t psu_fixture_unlock(void*);
extern unsigned psu_fixture_thread(void);
#define ORDINARY psu_fixture_ordinary
#define LOCK_POINTER ((void*)1)
#define LOCK psu_fixture_lock
#define UNLOCK psu_fixture_unlock
#define THREAD_ID() psu_fixture_thread()
extern void* psu_fixture_create(void*, void*, unsigned);
extern void psu_fixture_destroy(void*);
extern void psu_fixture_update(void*);
extern void psu_fixture_dispatch(void*, void*);
#define CREATE psu_fixture_create
#define DESTROY psu_fixture_destroy
#define UPDATE psu_fixture_update
#ifdef _WIN32
#define DISPATCH_ASM "pushl %edi\n\tpushl %eax\n\tcalll _psu_fixture_dispatch\n\taddl $8,%esp\n\t"
#else
#define DISPATCH_ASM "pushl %edi\n\tpushl %eax\n\tcalll psu_fixture_dispatch\n\taddl $8,%esp\n\t"
#endif
#endif
/* Replace only selector-0 creation call. No change to returned handle. */
void* psu_music_create(void* config, void* work, unsigned size)
{
    /* Native creation recursively acquires this same critical section. Keep
       successful publication inside its lifetime domain. On failure, do not
       classify the returned handle; preserve original creation behavior. */
    void* lock = LOCK_POINTER;
    if (!lock || LOCK(lock) < 0)
        return CREATE(config, work, size);
    void* stream = CREATE(config, work, size);
    psu_music_created(&psu_audio_music, (uintptr_t)stream);
    (void)UNLOCK(lock);
    return stream;
}
/* All registry removals call this boundary before freeing output objects. */
void psu_music_destroy(void* stream)
{
    psu_music_destroying(&psu_audio_music, (uintptr_t)stream);
    DESTROY(stream);
}
static uint32_t word(void* p, unsigned offset)
{
    return *(const uint32_t*)((const uint8_t*)p + offset);
}
static void* ptr(void* p, unsigned offset)
{
    return (void*)(uintptr_t)word(p, offset);
}
static uintptr_t output(void* stream, unsigned index)
{
    void *w = ptr(stream, index * 4), *instance, *mix, *out;
    unsigned sub = 0x18 + index * 12;
    if (!w || w != ptr(stream, sub) || !ptr(stream, sub + 8) || word(w, 0) != 0x86d618u)
        return 0;
    instance = ptr(w, 4);
    if (!instance)
        return 0;
    mix = ptr(instance, 0xc);
    if (!mix)
        return 0;
    out = ptr(mix, 0x118);
    if (!out || !word(out, 0) || !ptr(out, 8))
        return 0;
    return (uintptr_t)out;
}
static int ready(void* stream)
{
    return stream && (uintptr_t)stream == psu_music_primary(&psu_audio_music) && word(stream, 0x58) == 1 &&
           word(stream, 0x9c) == 0 && word(stream, 0xa8) == 2;
}
/* Bridge to EAX=subrecord, EDI=stream; original RET, no stack args. */
NAKED void psu_music_dispatch(void* sub, void* stream)
{
    __asm__ volatile("pushl %edi\n\tmovl 8(%esp),%eax\n\tmovl 12(%esp),%edi\n\t" DISPATCH_ASM "popl %edi\n\tretl");
}
/* 800DD2, under registry lock. Dispatch current envelopes after original
   update; no writes to target, cache or native envelope counters. */
void psu_music_update(void* stream)
{
    int refresh = 0;
    unsigned generation = __atomic_load_n(&psu_audio_music.generation, __ATOMIC_RELAXED);
    if ((uintptr_t)stream == psu_music_primary(&psu_audio_music) && stream)
    {
        uintptr_t a = 0, b = 0;
        if (ready(stream))
        {
            a = output(stream, 0);
            b = output(stream, 1);
        }
        refresh = psu_music_select(&psu_audio_music, (uintptr_t)stream, a, b);
    }
    UPDATE(stream);
    /* Observed registry removal invalidates identity before destruction.
       Recheck generation and graph; concurrent teardown remains a gate. */
    if (refresh && generation == __atomic_load_n(&psu_audio_music.generation, __ATOMIC_RELAXED) && ready(stream))
    {
        uintptr_t a = output(stream, 0), b = output(stream, 1);
        if (a && b && a == __atomic_load_n(&psu_audio_music.output[0], __ATOMIC_RELAXED) &&
            b == __atomic_load_n(&psu_audio_music.output[1], __ATOMIC_RELAXED))
        {
            psu_music_dispatch((uint8_t*)stream + 0x18, stream);
            if (generation == __atomic_load_n(&psu_audio_music.generation, __ATOMIC_RELAXED) && ready(stream) &&
                output(stream, 0) == a && output(stream, 1) == b)
            {
                psu_music_dispatch((uint8_t*)stream + 0x24, stream);
                if (generation == __atomic_load_n(&psu_audio_music.generation, __ATOMIC_RELAXED) && ready(stream) &&
                    output(stream, 0) == a && output(stream, 1) == b)
                    psu_music_complete(&psu_audio_music, generation);
            }
        }
        else
        {
            /* Do not claim applied gain after a changed graph; retry next tick. */
            psu_music_clear_outputs(&psu_audio_music);
        }
    }
}
/* 749A0E: ordinary gain dispatch, after native registry lock acquisition.
   Scope is revalidated from the live graph, not H5's refresh bookkeeping.
   The recursive acquisition supplies an explicit success result. A failed
   acquisition passes through without touching the graph or scope. */
int32_t psu_music_ordinary(void* out, float db)
{
    void* lock = LOCK_POINTER;
    if (!lock || LOCK(lock) < 0)
    {
        unsigned tid = THREAD_ID();
        if (tid && tid == __atomic_load_n(&scope.thread, __ATOMIC_ACQUIRE))
        {
            psu_music_scope old = psu_music_scope_enter(&scope, tid, 0, 100);
            int32_t result = ORDINARY(out, db);
            psu_music_scope_leave(&scope, old);
            return result;
        }
        return ORDINARY(out, db);
    }
    void* stream = (void*)psu_music_primary(&psu_audio_music);
    uintptr_t key = 0;
    if (ready(stream))
    {
        uintptr_t a = output(stream, 0), b = output(stream, 1);
        if (a && b && a != b && ((uintptr_t)out == a || (uintptr_t)out == b))
            key = (uintptr_t)out;
    }
    psu_music_scope old =
        psu_music_scope_enter(&scope, THREAD_ID(), key, __atomic_load_n(&psu_audio_music.selected, __ATOMIC_RELAXED));
    int32_t result = ORDINARY(out, db);
    psu_music_scope_leave(&scope, old);
    (void)UNLOCK(lock);
    return result;
}
__attribute__((noinline, used)) int32_t STDCALL psu_music_set_volume(void* self, int32_t native, void* output_object)
{
    volume_fn call = (volume_fn)(*(void***)self)[15];
    return call(self, psu_music_scope_gain(&scope, THREAD_ID(), (uintptr_t)output_object, native));
}
#ifdef _WIN32
#define SET_VOLUME "calll \"_psu_music_set_volume@12\"\n\t"
#else
#define SET_VOLUME "calll psu_music_set_volume\n\t"
#endif
/* 74C14C: native push eax; push ecx; call [edx+3C]. ESI=output owner. */
NAKED void psu_music_volume_gate(void)
{
    __asm__ volatile("pushl %esi\n\tpushl %eax\n\tpushl %ecx\n\t" SET_VOLUME "retl");
}
