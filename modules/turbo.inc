/* Sole engine pacing adapter. Legacy symbol retained for patch inventory and
   baseline comparison. Native counter remains owned by the original pacer. */
#ifndef HOST_TEST
static void __cdecl hook_turbo_pacer(void)
{
    static int previous;
    volatile TimingTick* interval = (volatile TimingTick*)PSU_TURBO_INTERVAL;
    volatile TimingTick* counter = (volatile TimingTick*)PSU_TIMING_COUNTER;
    volatile TimingTick* frequency = (volatile TimingTick*)PSU_TIMING_FREQUENCY;
    TimingEvent e;
    int active, changed, observe;
    /* Recursive native invocation is outside the supported callback contract.
       Do not invoke policies or observers recursively. */
    if (timing_active)
        return;
    timing_active = timing_frozen = 1;
    e.native_interval = *interval;
    e.turbo_requested = feature_enabled(FEATURE_TURBO) && input_foreground_key(*(HANDLE volatile*)PSU_GAME_HWND, 0x78);
    e.selected_interval = feature_enabled(FEATURE_TIMING)
                              ? timing_select(e.native_interval, e.turbo_requested)
                              : turbo_interval(e.native_interval, e.turbo_requested, e.turbo_requested);
    changed = e.selected_interval != e.native_interval;
    active = e.turbo_requested && changed;
    if (active != previous)
    {
        char line[96], *p = line;
        previous = active;
        p = put(p, line + sizeof(line) - 3,
                active ? ((feature_enabled(FEATURE_TIMING) && timing_policy) ? "turbo F9 held: timing policy active"
                                                                             : "turbo F9 held: pacing interval /4")
                       : ((feature_enabled(FEATURE_TIMING) && timing_policy) ? "turbo released: policy pacing"
                                                                             : "turbo released: native pacing"));
        emit("timing", line, p, sizeof(line));
    }
    observe = feature_enabled(FEATURE_TIMING) && timing_observer_count != 0;
    if (observe)
    {
        e.event = TIMING_BEFORE_PACE;
        e.sequence = ++timing_sequence;
        e.frequency = *frequency;
        e.previous_counter = e.current_counter = *counter;
        timing_notify(&e);
    }
    if (changed)
        *interval = e.selected_interval;
    ((void(__cdecl*)(void))PSU_TURBO_PACER)();
    if (changed)
        *interval = e.native_interval;
    if (observe)
    {
        e.event = TIMING_AFTER_PACE;
        e.current_counter = *counter;
        timing_notify(&e);
    }
    timing_active = 0;
}
#endif
#ifndef HOST_TEST
static TimingBatch timing_diagnostic_batch;
static void timing_log_event(const TimingEvent* e, void* context)
{
    TimingBatch* b = &timing_diagnostic_batch;
    char line[240], *p = line;
    const char* end = line + sizeof(line) - 3;
    TimingTick elapsed;
    (void)context;
    if (!timing_batch_add(b, e))
        return;
    elapsed = b->last - b->first;
    p = put(p, end, "timing batch calls=");
    p = dec(p, end, b->calls);
    p = put(p, end, " counter_advances=");
    p = dec(p, end, b->advanced);
    p = put(p, end, " turbo_requests=");
    p = dec(p, end, b->turbo_requests);
    p = put(p, end, " qpc_frequency_hi_lo=");
    p = hex(p, end, (u32)(b->frequency >> 32));
    p = put_char(p, end, ',');
    p = hex(p, end, (u32)b->frequency);
    p = put(p, end, " elapsed_ticks_hi_lo=");
    p = hex(p, end, (u32)(elapsed >> 32));
    p = put_char(p, end, ',');
    p = hex(p, end, (u32)elapsed);
    emit("timing", line, p, sizeof(line));
}
#endif
