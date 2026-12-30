/* Sparse asynchronous D3D9 timing; no GetData FLUSH or spin. All calls are
 * on the render thread. Unsupported queries disable telemetry only. */
typedef unsigned long long GTick;
typedef GHR(WIN* GTCreate)(void*, u32, void**);
typedef GHR(WIN* GTIssue)(void*, u32);
typedef GHR(WIN* GTData)(void*, void*, u32, u32);
enum
{
    GT_SCENE,
    GT_OPAQUE,
    GT_AO,
    GT_REPLAY,
    GT_BLOOM,
    GT_GRADE,
    GT_GLOW,
    GT_DOF,
    GT_DOF_PREPARE,
    GT_DOF_HALF_H,
    GT_DOF_HALF_V,
    GT_DOF_REDUCE,
    GT_DOF_QUARTER_H,
    GT_DOF_QUARTER_V,
    GT_DOF_COMPOSITE,
    GT_COUNT
};
#define GT_SLOTS 3u
#define GT_INTERVAL 240u
struct GTFrame
{
    void *disjoint, *frequency, *stamp[GT_COUNT][2];
    GTick cpu[GT_COUNT][2];
    u32 frame, config, open, done, cpu_valid, state;
};
static struct GTFrame gt_ring[GT_SLOTS];
static struct GTFrame* gt_active;
static u32 gt_fault, gt_busy, gt_disjoint, gt_invalid, gt_reports;
/* Provided by the host; zero frequency/tick disables CPU measurement. */
static GTick gt_cpu_now(void);
static GTick gt_cpu_frequency(void);
static void gt_report(u32 frame, u32 config, u32 mask, const u32* gpu, const u32* cpu, u32 cpu_mask);
static void gt_drop(struct GTFrame* q)
{
    ms_release(&q->disjoint);
    ms_release(&q->frequency);
    for (u32 i = 0; i < GT_COUNT; i++)
        for (u32 j = 0; j < 2; j++)
            ms_release(&q->stamp[i][j]);
    q->state = q->open = q->done = q->cpu_valid = 0;
}
static void gt_free(void)
{
    gt_active = 0;
    for (u32 i = 0; i < GT_SLOTS; i++)
        gt_drop(&gt_ring[i]);
    gt_fault = 0;
}
static void gt_fail(void)
{
    gt_free();
    gt_fault = 1;
    g_msg("graphics stage timing unavailable; rendering unchanged");
}
static int gt_allocate(void* d, struct GTFrame* q)
{
    if (q->disjoint)
        return 1;
    if (GM(d, 118, GTCreate)(d, 11, &q->disjoint) < 0 || !q->disjoint ||
        GM(d, 118, GTCreate)(d, 12, &q->frequency) < 0 || !q->frequency)
        return 0;
    for (u32 i = 0; i < GT_COUNT; i++)
        for (u32 j = 0; j < 2; j++)
            if (GM(d, 118, GTCreate)(d, 10, &q->stamp[i][j]) < 0 || !q->stamp[i][j])
                return 0;
    return 1;
}
static int gt_us(GTick a, GTick b, GTick frequency, u32* out)
{
    if (!frequency || b < a)
        return 0;
    double us = (double)(b - a) * 1000000.0 / (double)frequency;
    if (!(us >= 0 && us <= 4294967295.0))
        return 0;
    *out = (u32)us;
    return 1;
}
/* One poll per pending slot per frame; S_FALSE leaves it untouched. */
static int gt_poll(struct GTFrame* q)
{
    GTick freq = 0, cpu_freq = gt_cpu_frequency(), stamp[2];
    u32 disjoint = 0, gpu[GT_COUNT] = {0}, cpu[GT_COUNT] = {0}, mask = q->done, cm = q->cpu_valid & mask;
    GHR h;
    h = GM(q->disjoint, 7, GTData)(q->disjoint, &disjoint, 4, 0);
    if (h)
        return h < 0 ? -1 : 0;
    h = GM(q->frequency, 7, GTData)(q->frequency, &freq, 8, 0);
    if (h)
        return h < 0 ? -1 : 0;
    for (u32 i = 0; i < GT_COUNT; i++)
        if (mask & (1u << i))
        {
            for (u32 j = 0; j < 2; j++)
            {
                h = GM(q->stamp[i][j], 7, GTData)(q->stamp[i][j], &stamp[j], 8, 0);
                if (h)
                    return h < 0 ? -1 : 0;
            }
            if (!gt_us(stamp[0], stamp[1], freq, &gpu[i]))
            {
                mask &= ~(1u << i);
                gt_invalid++;
            }
            if ((cm & (1u << i)) && !gt_us(q->cpu[i][0], q->cpu[i][1], cpu_freq, &cpu[i]))
                cm &= ~(1u << i);
        }
    if (disjoint)
    {
        gt_disjoint++;
        mask = 0;
    }
    else if (!freq)
        gt_invalid++;
    gt_report(q->frame, q->config, mask, gpu, cpu, cm);
    gt_reports++;
    q->state = 0;
    return 1;
}
static void gt_begin(u32 stage)
{
    struct GTFrame* q = gt_active;
    if (!q || stage >= GT_COUNT)
        return;
    u32 bit = 1u << stage;
    if ((q->open | q->done) & bit)
        return;
    q->cpu[stage][0] = gt_cpu_now();
    if (GM(q->stamp[stage][0], 6, GTIssue)(q->stamp[stage][0], 1) < 0)
    {
        gt_fail();
        return;
    }
    q->open |= bit;
}
static void gt_end(u32 stage)
{
    struct GTFrame* q = gt_active;
    if (!q || stage >= GT_COUNT)
        return;
    u32 bit = 1u << stage;
    if (!(q->open & bit))
        return;
    q->cpu[stage][1] = gt_cpu_now();
    if (GM(q->stamp[stage][1], 6, GTIssue)(q->stamp[stage][1], 1) < 0)
    {
        gt_fail();
        return;
    }
    q->open &= ~bit;
    q->done |= bit;
    if (q->cpu[stage][0] && q->cpu[stage][1])
        q->cpu_valid |= bit;
}
static void gt_abort_frame(void)
{
    if (gt_active)
    {
        struct GTFrame* q = gt_active;
        gt_active = 0;
        gt_drop(q);
    }
}
static void gt_frame_begin(void* d, u32 frame, u32 config, int enabled)
{
    gt_abort_frame();
    if (gt_fault)
        return;
    for (u32 i = 0; i < GT_SLOTS; i++)
        if (gt_ring[i].state == 2 && gt_poll(&gt_ring[i]) < 0)
        {
            gt_fail();
            return;
        }
    if (!enabled || !frame || frame % GT_INTERVAL)
        return;
    for (u32 i = 0; i < GT_SLOTS; i++)
        if (!gt_ring[i].state)
        {
            struct GTFrame* q = &gt_ring[i];
            if (!gt_allocate(d, q))
            {
                gt_fail();
                return;
            }
            q->frame = frame;
            q->config = config;
            q->open = q->done = q->cpu_valid = 0;
            q->state = 1;
            gt_active = q;
            if (GM(q->disjoint, 6, GTIssue)(q->disjoint, 2) < 0)
            {
                gt_fail();
                return;
            }
            gt_begin(GT_SCENE);
            return;
        }
    gt_busy++;
}
static void gt_frame_end(void)
{
    if (!gt_active)
        return;
    gt_end(GT_SCENE);
    if (!gt_active)
        return;
    struct GTFrame* q = gt_active;
    gt_active = 0;
    /* Any unfinished optional interval is omitted, not fabricated. */
    q->open = 0;
    if (GM(q->frequency, 6, GTIssue)(q->frequency, 1) < 0 || GM(q->disjoint, 6, GTIssue)(q->disjoint, 1) < 0)
    {
        gt_fail();
        return;
    }
    q->state = 2;
}
