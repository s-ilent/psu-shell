#include <stdint.h>
#include <stdio.h>
#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <stdlib.h>
#include <string.h>
typedef uint32_t u32;
typedef int32_t GHR;
#define WIN
#define GM(o, n, T) ((T)(*(void***)(o))[n])
typedef struct
{
    void** vt;
    u32 type, issued;
    unsigned long long value;
} Q;
static void *dv[119], *qv[8], **dev = dv;
static u32 allocations, alive, polls, issues, ready, disjoint, fail_create, fail_issue, fail_poll, report_count,
    report_frame, report_config, report_mask, report_cm, report_gpu[32], report_cpu[32];
static unsigned long long clock_tick;
static void ms_release(void** p)
{
    if (*p)
    {
        free(*p);
        alive--;
        *p = 0;
    }
}
static void g_msg(const char* s)
{
    HOST_CHECK(s);
}
static GHR create(void* d, u32 type, void** p)
{
    HOST_CHECK(type >= 10 && type <= 12);
    if (fail_create && !--fail_create)
        return -1;
    Q* q = calloc(1, sizeof *q);
    q->vt = qv;
    q->type = type;
    *p = q;
    allocations++;
    alive++;
    return 0;
}
static GHR issue(void* p, u32 f)
{
    Q* q = p;
    issues++;
    if (fail_issue && !--fail_issue)
        return -1;
    HOST_CHECK(f == 1 || (q->type == 11 && f == 2));
    if (f == 2)
    {
        q->issued = 0;
        return 0;
    }
    q->issued = 1;
    q->value = q->type == 10 ? clock_tick : q->type == 12 ? 1000000 : disjoint;
    return 0;
}
static GHR data(void* p, void* out, u32 size, u32 flags)
{
    Q* q = p;
    HOST_CHECK(!flags && q->issued);
    polls++;
    if (fail_poll)
        return -1;
    if (!ready)
        return 1;
    if (q->type == 11)
    {
        HOST_CHECK(size == 4);
        *(u32*)out = q->value;
    }
    else
    {
        HOST_CHECK(size == 8);
        *(unsigned long long*)out = q->value;
    }
    return 0;
}
#include "graphics_stage_timing.inc"
static GTick gt_cpu_now(void)
{
    return clock_tick;
}
static GTick gt_cpu_frequency(void)
{
    return 1000000;
}
static void gt_report(u32 frame, u32 config, u32 mask, const u32* gpu, const u32* cpu, u32 cm)
{
    report_count++;
    report_frame = frame;
    report_config = config;
    report_mask = mask;
    report_cm = cm;
    HOST_CHECK(GT_COUNT<=32);
    memcpy(report_gpu, gpu, GT_COUNT*sizeof(u32));
    memcpy(report_cpu, cpu, GT_COUNT*sizeof(u32));
}
static void sample(u32 frame, u32 config)
{
    clock_tick = 100;
    gt_frame_begin(&dev, frame, config, 1);
    HOST_CHECK(gt_active);
    clock_tick = 200;
    gt_begin(GT_OPAQUE);
    gt_begin(GT_OPAQUE);
    clock_tick = 500;
    gt_end(GT_OPAQUE);
    clock_tick = 550;
    gt_begin(GT_AO);
    clock_tick = 750;
    gt_end(GT_AO);
    gt_begin(GT_REPLAY);
    clock_tick = 900;
    gt_end(GT_REPLAY);
    gt_begin(GT_BLOOM);
    clock_tick = 1000;
    gt_frame_end();
    HOST_CHECK(!gt_active);
}
int main(void)
{
    dv[118] = create;
    qv[6] = issue;
    qv[7] = data;
    sample(240, 23);
    HOST_CHECK(alive == 2+2*GT_COUNT && !report_count);
    u32 old = polls;
    gt_frame_begin(&dev, 241, 0, 1);
    HOST_CHECK(polls == old + 1 && !report_count);
    ready = 1;
    gt_frame_begin(&dev, 242, 0, 1);
    HOST_CHECK(report_count == 1 && report_frame == 240 && report_config == 23 && report_mask == 15 && report_cm == 15 &&
           report_gpu[0] == 900 && report_gpu[1] == 300 && report_gpu[2] == 200 && report_gpu[3] == 150 &&
           report_cpu[3] == 150);
    u32 n = allocations;
    sample(480, 24);
    HOST_CHECK(allocations == n);
    ready = 0;
    sample(720, 25);
    sample(960, 26);
    HOST_CHECK(alive == GT_SLOTS*(2+2*GT_COUNT));
    gt_frame_begin(&dev, 1200, 0, 1);
    HOST_CHECK(!gt_active && gt_busy == 1 && alive == GT_SLOTS*(2+2*GT_COUNT));
    ready = 1;
    gt_frame_begin(&dev, 1201, 0, 1);
    HOST_CHECK(report_count == 4);
    disjoint = 1;
    sample(1440, 27);
    gt_frame_begin(&dev, 1441, 0, 1);
    HOST_CHECK(report_count == 5 && !report_mask && report_cm == 15 && gt_disjoint == 1);
    disjoint = 0;
    gt_free();
    HOST_CHECK(!alive);
    /* Authored glow must not consume the environmental bloom timing slot. */
    clock_tick=10;gt_frame_begin(&dev,1680,0,1);
    gt_begin(GT_GLOW);clock_tick=20;gt_end(GT_GLOW);
    gt_begin(GT_DOF);gt_begin(GT_DOF_HALF_H);clock_tick=40;gt_end(GT_DOF_HALF_H);gt_end(GT_DOF);
    gt_begin(GT_BLOOM);clock_tick=70;gt_end(GT_BLOOM);
    gt_frame_end();gt_frame_begin(&dev,1681,0,1);
    HOST_CHECK(report_gpu[GT_GLOW]==10&&report_gpu[GT_DOF]==20&&report_gpu[GT_DOF_HALF_H]==20&&report_gpu[GT_BLOOM]==30);
    gt_free();
    fail_create = 3;
    gt_frame_begin(&dev, 1680, 0, 1);
    HOST_CHECK(gt_fault && !alive && !gt_active);
    gt_free();
    fail_issue = 1;
    gt_frame_begin(&dev, 1920, 0, 1);
    HOST_CHECK(gt_fault && !alive);
    gt_free();
    sample(2160, 28);
    fail_poll = 1;
    gt_frame_begin(&dev, 2161, 0, 1);
    HOST_CHECK(gt_fault && !alive);
    fail_poll = 0;
    gt_free();
    gt_frame_begin(&dev, 2400, 0, 1);
    HOST_CHECK(gt_active);
    gt_abort_frame();
    HOST_CHECK(!alive && !gt_active);
    gt_free();
    u32 x;
    HOST_CHECK(!gt_us(2, 1, 1, &x) && !gt_us(1, 2, 0, &x) && !gt_us(0, ~0ULL, 1, &x));
    puts("async timing: stage intervals, delayed polling, bounded ring, reuse, disjoint, failure cleanup and abort "
         "PASS");
}
