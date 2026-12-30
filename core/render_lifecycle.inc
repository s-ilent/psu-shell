/* Native D3D9 lifecycle observers, game render thread only. Borrowed pointers,
   no AddRef, no resource creation in registration, no reentrant native calls.
   A generation is an epoch for default-pool resources, not a COM identity. */
enum
{
    RENDER_CREATED = 1,
    RENDER_BEGIN,
    RENDER_BEFORE_END,
    RENDER_END,
    RENDER_BEFORE_PRESENT,
    RENDER_PRESENT,
    RENDER_BEFORE_RESET,
    RENDER_RESET,
    RENDER_BEFORE_RELEASE
};
typedef struct
{
    u32 event, generation;
    void* device;
    void* parameters;
    int result, ready, scene_open;
} RenderEvent;
typedef void (*RenderObserver)(const RenderEvent*, void*);
typedef struct
{
    RenderObserver callback;
    void* context;
} RenderSubscription;
static RenderSubscription render_observers[16];
static u32 render_observer_count, render_generation;
static void* render_device;
static int render_ready, render_scene_open, render_frozen, render_dispatching;
static int render_subscribe(RenderObserver callback, void* context)
{
    u32 i;
    if (!callback || render_frozen || render_observer_count == COUNT(render_observers))
        return 0;
    for (i = 0; i < render_observer_count; i++)
        if (render_observers[i].callback == callback && render_observers[i].context == context)
            return 0;
    render_observers[render_observer_count].callback = callback;
    render_observers[render_observer_count++].context = context;
    return 1;
}
static void render_notify(u32 event, void* device, void* parameters, int result)
{
    RenderEvent e;
    u32 i;
    if (render_dispatching)
        return;
    e.event = event;
    e.generation = render_generation;
    e.device = device;
    e.parameters = parameters;
    e.result = result;
    e.ready = render_ready;
    e.scene_open = render_scene_open;
    render_dispatching = 1;
    for (i = 0; i < render_observer_count; i++)
        render_observers[i].callback(&e, render_observers[i].context);
    render_dispatching = 0;
}
static void render_next_generation(void)
{
    if (++render_generation == 0)
        ++render_generation;
}
static void render_created(void* device, void* params, int result)
{
    render_frozen = 1;
    if (result < 0 || !device)
        return;
    render_device = device;
    render_ready = 1;
    render_scene_open = 0;
    render_next_generation();
    render_notify(RENDER_CREATED, device, params, result);
}
static void render_before_reset(void* device, void* params)
{
    if (device != render_device || !device)
        return;
    render_ready = 0;
    render_scene_open = 0;
    render_notify(RENDER_BEFORE_RESET, device, params, 0);
}
static void render_after_reset(void* device, void* params, int result)
{
    if (device != render_device || !device)
        return;
    if (result >= 0)
    {
        render_next_generation();
        render_ready = 1;
    }
    render_notify(RENDER_RESET, device, params, result);
}
static void render_before_release(void* device)
{
    if (device != render_device || !device)
        return;
    render_ready = 0;
    render_scene_open = 0;
    render_notify(RENDER_BEFORE_RELEASE, device, 0, 0);
    render_device = 0;
}
static void render_frame_event(u32 event, void* device, int result)
{
    if (!device || device != render_device)
        return;
    if (event == RENDER_BEGIN)
        render_scene_open = result >= 0;
    if (event == RENDER_END || event == RENDER_PRESENT)
        render_scene_open = 0;
    /* Only documented D3DERR_DEVICELOST / DEVICENOTRESET invalidate readiness;
       other HRESULTs still flow unchanged to both observers and native code. */
    if (event == RENDER_PRESENT && ((u32)result == 0x88760868u || (u32)result == 0x88760869u))
        render_ready = 0;
    render_notify(event, device, 0, result);
}
