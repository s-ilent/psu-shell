#ifndef PSU_HIGHFPS_REPLAY_BUDGET_H
#define PSU_HIGHFPS_REPLAY_BUDGET_H
/* All values are QPC ticks; no 64-bit division in the freestanding proxy.
   A replay is indivisible once begun. Estimate its measured work (excluding a verified deliberate grid wait),
   reserve native pacing/cleanup time, and drop slots rather than overrun. */
typedef struct
{
    unsigned frequency, estimate;
} BReplayBudget;
static void b_budget_reset(BReplayBudget* b)
{
    b->frequency = b->estimate = 0;
}
static void b_budget_begin(BReplayBudget* b, unsigned freq, unsigned ordinary)
{
    unsigned floor, tick, excess;
    if (freq < 1000)
    {
        b_budget_reset(b);
        return;
    }
    floor = freq / 500;
    tick = freq / 60;
    if (b->frequency != freq || !b->estimate)
    {
        b->frequency = freq;
        b->estimate = ordinary > tick ? tick : ordinary;
        if (b->estimate < floor)
            b->estimate = floor;
    }
    else if (b->estimate > floor)
    {
        /* Slow recovery after a costly frame, even if all replays were skipped. */
        excess = b->estimate - floor;
        b->estimate -= excess / 64 + (excess % 64 != 0);
    }
}
static int b_budget_allow(const BReplayBudget* b, unsigned offset, unsigned elapsed)
{
    unsigned tick, reserve, start, cost;
    if (!b || b->frequency < 1000 || !b->estimate)
        return 0;
    tick = b->frequency / 60;
    reserve = b->frequency / 1000;
    start = offset > elapsed ? offset : elapsed;
    if (start >= tick || reserve >= tick - start || b->estimate > tick)
        return 0;
    cost = b->estimate + b->estimate / 4;
    return cost <= tick - start - reserve;
}
static void b_budget_observe(BReplayBudget* b, unsigned duration)
{
    unsigned tick = b->frequency / 60;
    if (duration > tick)
        duration = tick;
    if (duration > b->estimate)
        b->estimate = duration;
}
/* Credit only a successful deliberate wait up to the scheduled target;
   scheduler oversleep, failed waits and driver Present stalls remain work. */
static unsigned b_budget_wait_credit(unsigned long long start, unsigned long long target, unsigned long long end,
                                     int success)
{
    if (!success || target <= start || end < target || target - start > ~0u)
        return 0;
    return (unsigned)(target - start);
}
static void b_budget_observe_work(BReplayBudget* b, unsigned long long elapsed, unsigned credit)
{
    unsigned tick = b->frequency / 60;
    if (credit <= elapsed)
        elapsed -= credit;
    b_budget_observe(b, elapsed > tick ? tick : (unsigned)elapsed);
}
#endif
