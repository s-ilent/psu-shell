/* Exercise the real probe orchestration with mock NN routines, not game code.
   Low addresses model the x86 pointer ABI without executing x86 instructions. */
#define _GNU_SOURCE
#include <stdint.h>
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
#include <string.h>
#include <sys/mman.h>
#include <stdarg.h>
typedef uint32_t u32;
typedef uint8_t u8;
#define __declspec(x)
#define __cdecl
static u32 global_word, tick, root = 7;
#define PSU_B_MOTION_GLOBAL 1
#define PSU_B_TICK 2
#define PSU_B_ROOT 3
#define B_U32(a) (*(a == 1 ? &global_word : a == 2 ? &tick : &root))
static int b_config_native = 1, b_config_native_smooth = 1, b_armed = 1, b_failed, b_active;
static u32 b_frame, b_tick, b_root = 7, b_generation = 1, render_generation = 1, b_slot = 1, b_config_rate = 120;
#include "../modules/highfps/schedule.h"
#include "../modules/highfps/camera_predict.h"
#include "../modules/highfps/model_pose.h"
static uintptr_t low;
static int bad_palette;
static u32 b_ord_native_ok;
#include "../modules/highfps/read_scope.h"
static unsigned queries;
static int mock_query(unsigned a, BPoseMem* m)
{
    ++queries;
    if (a < low || a - low >= 65536)
        return 0;
    *m = (BPoseMem){(unsigned)low, (unsigned)low, 4, 65536, 0x1000, 4, 0};
    return 1;
}
static int b_pose_scoped(BReadScope* s, u32 a, u32 n)
{
    return b_read_scoped(s, mock_query, a, n);
}
static char* put(char* p, const char* e, const char* s)
{
    (void)e;
    (void)s;
    return p;
}
static char* dec(char* p, const char* e, u32 v)
{
    (void)e;
    (void)v;
    return p;
}
typedef struct LogBatch LogBatch;
static void log_batch_line(const char* area, LogBatch* batch, char* a, char* b, u32 n)
{
    (void)area;
    (void)batch;
    (void)a;
    (void)b;
    (void)n;
}
static char* put_char(char* p, const char* e, char c)
{
    (void)e;
    (void)c;
    return p;
}
static void mock_eval(void* o, const void* m, const void* c, float t)
{
    float* out = o;
    (void)m;
    (void)c;
    for (int i = 0; i < 12; i++)
        out[i] = 0;
    out[0] = t;
    out[7] = out[8] = out[9] = out[10] = 1;
    global_word = 99;
}
static void mock_matrix(void* o, const void* m, const void* l, const void* r)
{
    float* out = o;
    const float* local = l;
    (void)m;
    (void)r;
    for (int i = 0; i < 16; i++)
        out[i] = 0;
    out[0] = out[5] = out[10] = out[15] = 1;
    out[12] = local[0];
    global_word = 99;
}
static void mock_palette(void* o, const void* m, const void* l, const void* r)
{
    (void)m;
    (void)r;
    memcpy(o, l, 64);
    if (bad_palette)
        ((float*)o)[12] += 1;
    global_word = 99;
}
#define PSU_B_MOTION_EVAL mock_eval
#define PSU_B_MOTION_BUILD mock_matrix
#define PSU_B_MOTION_PALETTE mock_palette
#include "../modules/highfps/native_probe.inc"
static u32 bits(float f)
{
    union
    {
        u32 u;
        float f;
    } a;
    a.f = f;
    return a.u;
}
static u32 addr(void* p)
{
    HOST_CHECK((uintptr_t)p <= UINT32_MAX);
    return (u32)(uintptr_t)p;
}
static void native_frame(u32 frame, float time, int bad)
{
    u32 *model = (u32*)(low + 0x100), *clip = (u32*)(low + 0x200), *nodes = (u32*)(low + 0x300),
        *local = (u32*)(low + 0x500), *hier = (u32*)(low + 0x600), *pal = (u32*)(low + 0x700),
        *args = (u32*)(low + 0x900), saved[8] = {0};
    b_frame = frame;
    tick = frame;
    b_tick = frame - 1;
    b_active = 0;
    bn_begin();
    saved[0] = 0x111;
    saved[3] = addr(args);
    args[2] = addr(local);
    args[3] = addr(model);
    args[4] = addr(clip);
    args[5] = bits(time);
    bn_record(60, saved);
    mock_eval(local, model, clip, time);
    bn_record(61, saved);
    args[2] = addr(hier);
    args[3] = addr(model);
    args[4] = addr(local);
    args[5] = 0;
    bn_record(63, saved);
    mock_matrix(hier, model, local, 0);
    bn_record(64, saved);
    args[2] = addr(pal);
    args[3] = addr(model);
    args[4] = addr(hier);
    args[5] = 0;
    bn_record(66, saved);
    mock_palette(pal, model, hier, 0);
    bad_palette = bad;
    bn_record(67, saved);
    bad_palette = 0;
    HOST_CHECK(((float*)local)[0] == time && ((float*)hier)[12] == time && ((float*)pal)[12] == time && global_word == 99);
}
int main(void)
{
    void* p = mmap(0, 65536, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_32BIT, -1, 0);
    HOST_CHECK(p != MAP_FAILED);
    low = (uintptr_t)p;
    u32 *m = (u32*)(low + 0x100), *c = (u32*)(low + 0x200), *n = (u32*)(low + 0x300), *pal = (u32*)(low + 0x700),
        *args = (u32*)(low + 0x900), saved[8] = {0};
    m[0x28 / 4] = 1;
    m[0x30 / 4] = addr(n);
    m[0x34 / 4] = 1;
    *(int16_t*)((char*)n + 4) = 0;
    *(int16_t*)((char*)n + 6) = -1;
    c[0] = 0x10040001;
    c[1] = bits(0);
    c[2] = bits(100);
    c[3] = 1;
    c[4] = (u32)(low + 0x400);
    BModelKey key = {addr(m), addr(pal), 8, 9, 10, 7, 1};
    u32 stack[7] = {0};
    native_frame(1, 1.f, 0);
    HOST_CHECK(!bn_draw_count);
    queries = 0;
    native_frame(2, 1.5f, 0);
    HOST_CHECK(queries == 4);
    HOST_CHECK(bn_pass[0] == 1 && bn_pass[1] == 1 && bn_pass[2] == 1 && bn_draw_count == 1);
    stack[3] = addr(pal);
    HOST_CHECK(!bn_draw_select(&key, stack, b_active ? b_visual_fraction(b_config_rate, b_frame, b_slot) : 0.0) &&
           stack[3] == addr(pal));
    b_active = 1;
    /* On a 64-bit host, inspect the cache directly: the real stack substitution
       is a 32-bit pointer and its address is not dereferenced here. */
    HOST_CHECK(bn_draw_select(&key, stack, b_active ? b_visual_fraction(b_config_rate, b_frame, b_slot) : 0.0) &&
           stack[3] != addr(pal) && bn_used == 1);
    HOST_CHECK(((float*)bn_draws[0].pose[0])[12] == 1.75f && ((float*)pal)[12] == 1.5f);
    saved[3] = addr(args);
    args[2] = addr(pal);
    bn_record(66, saved);
    stack[3] = addr(pal);
    HOST_CHECK(!bn_draw_select(&key, stack, b_active ? b_visual_fraction(b_config_rate, b_frame, b_slot) : 0.0) &&
           stack[3] == addr(pal));
    b_config_rate = 240;
    native_frame(3, 2.f, 0);
    HOST_CHECK(bn_draw_count == 1 && bn_draws[0].slots == 3);
    HOST_CHECK(!bn_draw_select(&key, stack, b_active ? b_visual_fraction(b_config_rate, b_frame, b_slot) : 0.0));
    b_active = 1;
    for (b_slot = 1; b_slot <= 3; b_slot++)
    {
        stack[3] = addr(pal);
        HOST_CHECK(bn_draw_select(&key, stack, b_active ? b_visual_fraction(b_config_rate, b_frame, b_slot) : 0.0) &&
               ((float*)bn_draws[0].pose[b_slot - 1])[12] == 2.f + .125f * b_slot);
    }
    b_config_rate = 180;
    native_frame(4, 2.5f, 0);
    HOST_CHECK(bn_draw_count == 1 && bn_draws[0].slots == 2);
    HOST_CHECK(!bn_draw_select(&key, stack, b_active ? b_visual_fraction(b_config_rate, b_frame, b_slot) : 0.0));
    b_active = 1;
    for (b_slot = 1; b_slot <= 2; b_slot++)
    {
        stack[3] = addr(pal);
        HOST_CHECK(bn_draw_select(&key, stack, b_active ? b_visual_fraction(b_config_rate, b_frame, b_slot) : 0.0) &&
               ((float*)bn_draws[0].pose[b_slot - 1])[12] == 2.5f + (float)(.5 * b_rate_fraction(180, b_slot)));
    }
    native_frame(5, 3.f, 1);
    HOST_CHECK(!bn_draw_count && bn_mismatch[2] == 1);
    munmap(p, 65536);
    puts("mock native sampler/hierarchy/palette to draw: 120/180/240, rebuild and mismatch guards PASS");
    return 0;
}
