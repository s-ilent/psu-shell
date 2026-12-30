/* Typed COM dispatch at six verified engine call sites. All original arguments
   and return values preserved except opt-in final-device presentation negotiation.
   No proxy COM identity or global vtable edits. */
typedef int(WIN* RenderCreate)(void*, u32, u32, HANDLE, u32, void*, void**);
typedef int(WIN* RenderScene)(void*);
typedef int(WIN* RenderPresent)(void*, const void*, const void*, HANDLE, const void*);
typedef int(WIN* RenderReset)(void*, void*);
typedef u32(WIN* RenderRelease)(void*);
static void** render_vtable(void* object)
{
    return *(void***)object;
}
#ifdef PSU_PRESENT_PRECISION
#include "presentation_precision.inc"
#endif
static int WIN hook_render_create(void* factory, u32 adapter, u32 type, HANDLE window, u32 behavior, void* params,
                                  void** out)
{
#ifdef PSU_PRESENT_PRECISION
    int result = precision_create(factory, adapter, type, window, behavior, params, out);
#else
    int result = ((RenderCreate)render_vtable(factory)[16])(factory, adapter, type, window, behavior, params, out);
#endif
    render_created(result >= 0 && out ? *out : 0, params, result);
    return result;
}
static int WIN hook_render_begin(void* device)
{
    int result = ((RenderScene)render_vtable(device)[41])(device);
    render_frame_event(RENDER_BEGIN, device, result);
    return result;
}
static int WIN hook_render_end(void* device)
{
    int result;
    render_frame_event(RENDER_BEFORE_END, device, 0);
    result = ((RenderScene)render_vtable(device)[42])(device);
    render_frame_event(RENDER_END, device, result);
    return result;
}
static int WIN hook_render_present(void* device, const void* source, const void* destination, HANDLE window,
                                   const void* dirty)
{
    int result;
    render_frame_event(RENDER_BEFORE_PRESENT, device, 0);
    result = ((RenderPresent)render_vtable(device)[17])(device, source, destination, window, dirty);
    render_frame_event(RENDER_PRESENT, device, result);
    return result;
}
static int WIN hook_render_reset(void* device, void* params)
{
    int result;
    render_before_reset(device, params);
    result = ((RenderReset)render_vtable(device)[16])(device, params);
    render_after_reset(device, params, result);
#ifdef PSU_PRESENT_PRECISION
    if (device == render_device && feature_enabled(FEATURE_PRESENT_PRECISION))
        precision_report("reset", device, result);
#endif
    return result;
}
static u32 WIN hook_render_release(void* device)
{
    render_before_release(device);
    return ((RenderRelease)render_vtable(device)[2])(device);
}
/* Low-frequency diagnostic observer makes the opt-in build useful without a
   graphics consumer. Never log per-frame events or touch device resources. */
static void render_log_event(const RenderEvent* e, void* context)
{
    char line[160], *p = line;
    const char* end = line + sizeof(line) - 3;
    (void)context;
    if (e->event != RENDER_CREATED && e->event != RENDER_RESET && e->event != RENDER_BEFORE_RELEASE)
        return;
    p = put(p, end, "render lifecycle event=");
    p = dec(p, end, e->event);
    p = put(p, end, " generation=");
    p = dec(p, end, e->generation);
    p = put(p, end, " result=");
    p = hex(p, end, (u32)e->result);
    emit("render", line, p, sizeof(line));
}
