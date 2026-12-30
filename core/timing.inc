/* Shared pacing boundary, game thread only. No wall-clock virtualization.
   One optional policy owner; observers cannot alter the selected interval.
   All registration freezes before the first native pacing call. */
typedef unsigned long long TimingTick;
enum
{
    TIMING_BEFORE_PACE = 1,
    TIMING_AFTER_PACE = 2
};
typedef struct
{
    u32 event;
    TimingTick sequence, native_interval, selected_interval, frequency, previous_counter, current_counter;
    int turbo_requested;
} TimingEvent;
typedef TimingTick (*TimingPolicy)(TimingTick native, int turbo_requested, void* context);
typedef void (*TimingObserver)(const TimingEvent*, void*);
typedef struct
{
    TimingObserver callback;
    void* context;
} TimingSubscription;
static TimingPolicy timing_policy;
static void* timing_policy_context;
static TimingSubscription timing_observers[8];
static u32 timing_observer_count;
static int timing_frozen, timing_active;
static TimingTick timing_sequence;
static int timing_register_policy(TimingPolicy policy, void* context)
{
    if (!policy || timing_frozen || timing_policy)
        return 0;
    timing_policy = policy;
    timing_policy_context = context;
    return 1;
}
static int timing_subscribe(TimingObserver callback, void* context)
{
    u32 i;
    if (!callback || timing_frozen || timing_observer_count == COUNT(timing_observers))
        return 0;
    for (i = 0; i < timing_observer_count; i++)
        if (timing_observers[i].callback == callback && timing_observers[i].context == context)
            return 0;
    timing_observers[timing_observer_count].callback = callback;
    timing_observers[timing_observer_count++].context = context;
    return 1;
}
static TimingTick turbo_interval(TimingTick native, int held, int foreground)
{
    if (!held || !foreground || native < 4 || native > 0x7fffffffffffffffULL)
        return native;
    return native >> 2;
}
static TimingTick timing_select(TimingTick native, int turbo_requested)
{
    TimingTick selected;
    if (!native || native > 0x7fffffffffffffffULL)
        return native;
    selected = timing_policy ? timing_policy(native, turbo_requested, timing_policy_context)
                             : turbo_interval(native, turbo_requested, turbo_requested);
    /* Only acceleration policies are supported by this initial adapter.
       Zero, signed-invalid or larger-than-native intervals fall back to
       native; increasing the interval could overflow native arithmetic. */
    return selected && selected <= native ? selected : native;
}
static void timing_notify(const TimingEvent* e)
{
    u32 i;
    for (i = 0; i < timing_observer_count; i++)
        timing_observers[i].callback(e, timing_observers[i].context);
}
/* Count observed native counter changes, not rendered frames or simulation
   ticks. A discontinuity discards the current batch rather than fabricating
   elapsed time. Report exactly 120 consecutive valid pacing observations. */
#define TIMING_BATCH 120
typedef struct
{
    u32 calls, advanced, turbo_requests;
    TimingTick frequency, first, last;
} TimingBatch;
static int timing_batch_add(TimingBatch* b, const TimingEvent* e)
{
    if (e->event != TIMING_AFTER_PACE)
        return 0;
    if (!e->frequency || e->frequency > 0x7fffffffffffffffULL || e->current_counter < e->previous_counter)
    {
        b->calls = 0;
        return 0;
    }
    if (b->calls == TIMING_BATCH || b->frequency != e->frequency || (b->calls && b->last != e->previous_counter))
        b->calls = 0;
    if (!b->calls)
    {
        b->frequency = e->frequency;
        b->first = e->previous_counter;
        b->advanced = b->turbo_requests = 0;
    }
    b->last = e->current_counter;
    b->calls++;
    if (e->current_counter != e->previous_counter)
        b->advanced++;
    if (e->turbo_requested)
        b->turbo_requests++;
    return b->calls == TIMING_BATCH;
}
