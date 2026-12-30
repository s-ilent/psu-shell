/* No input bytes or COM references retained. All native events synchronous on
   game thread, same contract as the lifecycle dispatchers. */
#include "../debug/debug_api.h"
typedef struct
{
    PsuDebugSnapshot snapshot;
    void* device;
    int mode, key_down, rate_started, previous_success;
    unsigned long long rate_first, rate_last, rate_count, rate_frequency;
} DebugMonitor;
static void debug_timing(DebugMonitor* m, const TimingEvent* e)
{
    if (e->event != TIMING_AFTER_PACE)
        return;
    m->snapshot.pacing_calls++;
    m->snapshot.native_interval = e->native_interval;
    m->snapshot.selected_interval = e->selected_interval;
    m->snapshot.frequency = e->frequency;
    m->snapshot.turbo_requested = e->turbo_requested != 0;
}
static void debug_input(DebugMonitor* m, const InputEvent* e)
{
    if (e->event == INPUT_STATE)
    {
        m->snapshot.input_reads++;
        if (e->result < 0)
            m->snapshot.input_failures++;
    }
}
/* Actual successful Present returns per elapsed QPC second, not simulation
   frames. Exclude the first observation, reject discontinuities and long gaps. */
static void debug_rate_reset(DebugMonitor* m)
{
    m->rate_started = 0;
    m->rate_count = 0;
    m->previous_success = 0;
    m->snapshot.history_count = m->snapshot.history_next = 0;
    m->snapshot.present_sample_successes = m->snapshot.present_sample_elapsed = m->snapshot.present_sample_frequency =
        0;
}
static void debug_rate_observe(DebugMonitor* m, unsigned long long now, unsigned long long frequency, int success)
{
    if (!frequency || frequency > 0x7fffffffffffffffULL)
    {
        debug_rate_reset(m);
        return;
    }
    if (!m->rate_started || m->rate_frequency != frequency || now < m->rate_last || now - m->rate_last > frequency)
    {
        debug_rate_reset(m);
        m->rate_started = 1;
        m->rate_first = m->rate_last = now;
        m->rate_frequency = frequency;
        m->previous_success = success;
        return;
    }
    if (success && m->previous_success && now > m->rate_last)
    {
        unsigned n = m->snapshot.history_next;
        m->snapshot.present_ms[n] = (float)(1000.0 * (double)(now - m->rate_last) / (double)frequency);
        m->snapshot.history_next = (n + 1) % PSU_DEBUG_HISTORY;
        if (m->snapshot.history_count < PSU_DEBUG_HISTORY)
            m->snapshot.history_count++;
    }
    m->previous_success = success;
    m->rate_last = now;
    if (success)
        m->rate_count++;
    if (now - m->rate_first >= ((frequency + 1) >> 1))
    {
        m->snapshot.present_sample_successes = m->rate_count;
        m->snapshot.present_sample_elapsed = now - m->rate_first;
        m->snapshot.present_sample_frequency = frequency;
        m->rate_first = now;
        m->rate_count = 0;
    }
}
/* Action flags are deliberately independent of ImGui for host-side testing. */
enum
{
    DEBUG_DRAW = 1,
    DEBUG_INVALIDATE = 2,
    DEBUG_SHUTDOWN = 4
};
/* Mode bits accumulate independently (workspace and HUD may both be set).
   `keys` bits: 1 F10, 2 Ctrl, 4 Shift, 8 Alt, 16 F11, 32 Escape. Hotkey
   edges use only the trigger keys (F10/F11/Escape) so modifier transitions
   alone never produce a new shortcut. A key held across focus loss updates
   `key_down` without acting, and must be released before it can fire. */
static int debug_render(DebugMonitor* m, const RenderEvent* e, int keys, int focused)
{
    int key_down = keys & (1 | 16 | 32);
    PsuDebugSnapshot* s = &m->snapshot;
    int action = 0;
    if (e->event == RENDER_CREATED)
    {
        if (m->device && m->device != e->device)
            action |= DEBUG_SHUTDOWN;
        m->device = e->device;
        debug_rate_reset(m);
    }
    else if (!m->device || m->device != e->device)
        return 0;
    s->generation = e->generation;
    s->ready = e->ready;
    s->scene_open = e->scene_open;
    switch (e->event)
    {
    case RENDER_BEGIN:
        if (e->result >= 0)
            s->scenes++;
        break;
    case RENDER_PRESENT:
        s->presents++;
        if (e->result < 0)
            s->present_failures++;
        break;
    case RENDER_BEFORE_RESET:
        debug_rate_reset(m);
        action |= DEBUG_INVALIDATE;
        break;
    case RENDER_RESET:
        s->resets++;
        if (e->result < 0)
            s->reset_failures++;
        break;
    case RENDER_BEFORE_RELEASE:
        debug_rate_reset(m);
        action |= DEBUG_SHUTDOWN;
        m->device = 0;
        m->key_down = 0;
        break;
    case RENDER_BEFORE_END:
        /* F10 cycles hidden -> interactive workspace -> HUD -> hidden.
           F11 toggles the HUD independently; Escape hides all debug UI.
           Shift+F10 still changes UI size. Keys bits: 1 F10, 2 Ctrl,
           4 Shift, 8 Alt, 16 F11, 32 Escape. Suppress held keys across
           focus loss; only a fresh press while focused acts. */
        if (focused && key_down && !m->key_down)
        {
            if (keys & 32)
                m->mode = 0;
            else if ((keys & 16) && (keys & 14) == 0)
                m->mode ^= PSU_DEBUG_MODE_HUD;
            else if ((keys & 1) && (keys & 6) == 0)
                m->mode = m->mode == 0 ? PSU_DEBUG_MODE_WORKSPACE
                                      : m->mode == PSU_DEBUG_MODE_WORKSPACE ? PSU_DEBUG_MODE_HUD : 0;
            else if ((keys & 4) && !(keys & 2) && m->mode)
                s->size_index = (s->size_index + 1) % PSU_DEBUG_SIZES;
            else if ((keys & 2) && m->mode)
                s->page = (s->page + 1) % PSU_DEBUG_PAGES;
        }
        m->key_down = key_down;
        if (m->mode != 0 && focused && s->ready && s->scene_open)
            action |= DEBUG_DRAW;
        break;
    }
    return action;
}
