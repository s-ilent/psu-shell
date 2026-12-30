#include <stdint.h>
#include <string.h>
#include "../audio/prototype/music.h"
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
extern psu_music_state psu_audio_music;
extern void* psu_music_create(void*, void*, unsigned);
extern void psu_music_destroy(void*);
extern void psu_music_update(void*);
extern int32_t psu_music_ordinary(void*, float);
extern int32_t __attribute__((stdcall)) psu_music_set_volume(void*, int32_t, void*);
extern void psu_music_volume_gate(void);
static uint32_t stream[0xe0 / 4], w[2][4], instance[2][4], mix[2][0x11c / 4], out[2][0x54 / 4], env[2][0x44 / 4];
static unsigned native_updates, dispatches, volume_calls, creates, destroys;
static int32_t received;
static unsigned lock_depth, thread_id = 1, nested, fail_lock;
int32_t psu_fixture_lock(void* p)
{
    HOST_CHECK(p);
    if (fail_lock)
        return -1;
    ++lock_depth;
    return 0;
}
int32_t psu_fixture_unlock(void* p)
{
    HOST_CHECK(p && lock_depth);
    --lock_depth;
    return 0;
}
unsigned psu_fixture_thread(void)
{
    return thread_id;
}
static int32_t __attribute__((stdcall)) volume(void* self, int32_t db)
{
    HOST_CHECK(self);
    received = db;
    ++volume_calls;
    return 123;
}
static void* vt[16];
static void** buffer = vt;
static uint32_t addr(void* p)
{
    return (uint32_t)(uintptr_t)p;
}
static void graph(void)
{
    memset(stream, 0, sizeof stream);
    vt[15] = (void*)volume;
    stream[0x58 / 4] = 1;
    stream[0xa8 / 4] = 2;
    for (unsigned i = 0; i < 2; ++i)
    {
        unsigned j = 0x18 / 4 + 3 * i;
        stream[i] = stream[j] = addr(w[i]);
        stream[j + 2] = addr(env[i]);
        w[i][0] = 0x86d618;
        w[i][1] = addr(instance[i]);
        instance[i][3] = addr(mix[i]);
        mix[i][0x118 / 4] = addr(out[i]);
        out[i][0] = 1;
        out[i][2] = addr(&buffer);
        env[i][0x1c / 4] = 0x1234;
    }
}
void* psu_fixture_create(void* a, void* b, unsigned n)
{
    HOST_CHECK(a && b && n == 42);
    ++creates;
    graph();
    return stream;
}
void psu_fixture_destroy(void* p)
{
    HOST_CHECK(p == stream && !psu_music_primary(&psu_audio_music));
    ++destroys;
}
void psu_fixture_update(void* p)
{
    HOST_CHECK(p);
    ++native_updates;
}
void psu_fixture_dispatch(void* sub, void* owner)
{
    HOST_CHECK(owner == stream);
    unsigned i = (uint32_t*)sub == stream + 0x18 / 4 ? 0 : 1;
    HOST_CHECK((uint32_t*)sub == stream + 0x18 / 4 + 3 * i);
    ++dispatches;
    HOST_CHECK(psu_music_ordinary(out[i], -3.f) == 123);
    HOST_CHECK(env[i][0x1c / 4] == 0x1234);
}
#ifdef _WIN32
#define GATE "calll _psu_music_volume_gate\n"
#else
#define GATE "calll psu_music_volume_gate\n"
#endif
__attribute__((naked)) static int32_t invoke(void* self, int32_t native, void* obj)
{
    __asm__ volatile("pushl %esi\n movl 8(%esp),%ecx\n movl 12(%esp),%eax\n movl 16(%esp),%esi\n" GATE
                     "popl %esi\n retl");
}
int32_t psu_fixture_ordinary(void* obj, float db)
{
    HOST_CHECK(db == -3.f);
    if (nested == 1)
    {
        nested = 2;
        HOST_CHECK(psu_music_ordinary(w[0], db) == 123 && received == -300);
        thread_id = 2;
        HOST_CHECK(invoke(&buffer, -300, obj) == 123 && received == -300);
        thread_id = 1;
        nested = 0;
    }
    return invoke(&buffer, -300, obj);
}
int main(void)
{
    HOST_CHECK(psu_music_create(stream, out, 42) == stream);
    HOST_CHECK(creates == 1);
    psu_music_update(stream);
    HOST_CHECK(!dispatches);
    HOST_CHECK(psu_music_request(&psu_audio_music, 50));
    psu_music_update(stream);
    HOST_CHECK(dispatches == 2 && received == -902);
    for (unsigned i = 0; i < 1000; ++i)
        psu_music_update(stream);
    HOST_CHECK(dispatches == 2);
    HOST_CHECK(invoke(&buffer, -300, out[0]) == 123 && received == -300); /* no live scope */
    nested = 1;
    HOST_CHECK(psu_music_ordinary(out[0], -3.f) == 123 && received == -902);
    HOST_CHECK(psu_music_ordinary(out[1], -3.f) == 123 && received == -902);
    HOST_CHECK(lock_depth == 0);
    fail_lock = 1;
    HOST_CHECK(psu_music_ordinary(out[0], -3.f) == 123 && received == -300);
    fail_lock = 0;
    /* Replace an output at a reused address: old refresh bookkeeping must
       not classify the old output, even before the next registry update. */
    mix[0][0x118 / 4] = addr(w[0]);
    w[0][2] = addr(&buffer);
    HOST_CHECK(psu_music_ordinary(out[0], -3.f) == 123 && received == -300);
    HOST_CHECK(psu_music_ordinary(w[0], -3.f) == 123 && received == -902);
    mix[0][0x118 / 4] = addr(out[0]);
    w[0][2] = 0;
    HOST_CHECK(invoke(&buffer, -300, w[0]) == 123 && received == -300);
    HOST_CHECK(psu_music_request(&psu_audio_music, 0));
    psu_music_update(stream);
    HOST_CHECK(dispatches == 4 && received == -10000);
    HOST_CHECK(psu_music_request(&psu_audio_music, 100));
    stream[0x58 / 4] = 0;
    psu_music_update(stream);
    HOST_CHECK(dispatches == 4);
    stream[0x58 / 4] = 1;
    psu_music_update(stream);
    HOST_CHECK(dispatches == 6 && received == -300);
    psu_music_destroy(stream);
    HOST_CHECK(destroys == 1);
    HOST_CHECK(invoke(&buffer, -300, out[0]) == 123 && received == -300);
    HOST_CHECK(psu_music_create(stream, out, 42) == stream);
    HOST_CHECK(psu_music_request(&psu_audio_music, 25));
    psu_music_update(stream);
    HOST_CHECK(dispatches == 8 && received == -1504);
    HOST_CHECK(lock_depth == 0);
    printf("%u original updates, %u native-shaped redispatches, %u mock COM calls, scoped identity/nesting/lock "
           "failure PASS\n",
           native_updates, dispatches, volume_calls);
}
