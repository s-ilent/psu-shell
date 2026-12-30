/* Final-device policy: preserve native parameters unless a fully checked
   RGB10 candidate is actually created. All structs match the x86 D3D9 ABI. */
#define PRESENT_FORMAT_XRGB8 22u
#define PRESENT_FORMAT_RGB10 35u
#define PRESENT_FORMAT_RGBA8 21u
#define PRESENT_METHOD(o, i, t) ((t)render_vtable(o)[i])
typedef struct
{
    u32 width, height, format, count, samples, quality, swap, window, windowed, auto_depth, depth, flags, refresh,
        interval;
} PrecisionParams;
typedef struct
{
    u32 width, height, refresh, format;
} PrecisionMode;
typedef struct
{
    u32 format, type, usage, pool, samples, quality, width, height;
} PrecisionDesc;
typedef char PrecisionParamsABI[sizeof(PrecisionParams) == 56 ? 1 : -1];
typedef char PrecisionModeABI[sizeof(PrecisionMode) == 16 ? 1 : -1];
typedef char PrecisionDescABI[sizeof(PrecisionDesc) == 32 ? 1 : -1];
typedef int(WIN* PrecisionDisplay)(void*, u32, PrecisionMode*);
typedef u32(WIN* PrecisionModeCount)(void*, u32, u32);
typedef int(WIN* PrecisionEnum)(void*, u32, u32, u32, PrecisionMode*);
typedef int(WIN* PrecisionType)(void*, u32, u32, u32, u32, u32);
typedef int(WIN* PrecisionFormat)(void*, u32, u32, u32, u32, u32, u32);
typedef int(WIN* PrecisionDepth)(void*, u32, u32, u32, u32, u32);
typedef int(WIN* PrecisionConversion)(void*, u32, u32, u32, u32);
typedef int(WIN* PrecisionBack)(void*, u32, u32, u32, void**);
typedef int(WIN* PrecisionSurfaceDesc)(void*, PrecisionDesc*);
static void precision_release(void* o)
{
    if (o)
        PRESENT_METHOD(o, 2, RenderRelease)(o);
}
static int precision_back_desc(void* d, PrecisionDesc* desc)
{
    void* s = 0;
    int ok = 0;
    if (d && PRESENT_METHOD(d, 18, PrecisionBack)(d, 0, 0, 0, &s) == 0 && s)
        ok = PRESENT_METHOD(s, 12, PrecisionSurfaceDesc)(s, desc) == 0;
    precision_release(s);
    return ok;
}
static void precision_log(const char* label, const PrecisionDesc* desc, int hr)
{
    u32 fmt = desc ? desc->format : 0, w = desc ? desc->width : 0, h = desc ? desc->height : 0;
    char line[200], *p = line;
    const char* end = line + sizeof(line) - 3;
    p = put(p, end, "presentation_precision ");
    p = put(p, end, label);
    p = put(p, end, " requested=35 actual=");
    p = dec(p, end, fmt);
    p = put(p, end, " width=");
    p = dec(p, end, w);
    p = put(p, end, " height=");
    p = dec(p, end, h);
    p = put(p, end, " hr=");
    p = hex(p, end, (u32)hr);
    emit("render", line, p, sizeof(line));
}
static void precision_report(const char* label, void* d, int hr)
{
    PrecisionDesc desc;
    precision_log(label, hr >= 0 && precision_back_desc(d, &desc) ? &desc : 0, hr);
}
/* Native scene initialization uses the backbuffer description's format as
   AdapterFormat, even in windowed mode. Check that exact contract as well
   as the display-format contract used by device creation. */
static int precision_scene_eligible(void* f, u32 adapter, u32 type, u32 format, u32 depth)
{
    if (PRESENT_METHOD(f, 10, PrecisionFormat)(f, adapter, type, format, 1, 1, format) != 0)
        return 0;
    if (PRESENT_METHOD(f, 10, PrecisionFormat)(f, adapter, type, format, 2, 1, depth) != 0)
        return 0;
    if (PRESENT_METHOD(f, 12, PrecisionDepth)(f, adapter, type, format, format, depth) != 0)
        return 0;
    if (PRESENT_METHOD(f, 10, PrecisionFormat)(f, adapter, type, format, 1, 1, PRESENT_FORMAT_RGBA8) != 0)
        return 0;
    if (PRESENT_METHOD(f, 10, PrecisionFormat)(f, adapter, type, format, 1, 3, PRESENT_FORMAT_RGBA8) != 0)
        return 0;
    if (PRESENT_METHOD(f, 12, PrecisionDepth)(f, adapter, type, format, PRESENT_FORMAT_RGBA8, depth) != 0)
        return 0;
    return 1;
}
/* Require an exact existing fullscreen mode; never select a different refresh.
   In windowed mode only attempt driver-supported format conversion. */
static int precision_eligible(void* f, u32 adapter, u32 type, u32 behavior, const PrecisionParams* p)
{
    PrecisionMode m;
    u32 display, i, n;
    int found = 0;
    if (!f || !p || type != 1 || (behavior & 0x200u) || p->format != PRESENT_FORMAT_XRGB8 || !p->width || !p->height ||
        p->count > 1 || p->samples || p->quality || p->swap != 1 || p->flags || !p->auto_depth)
        return 0;
    if (p->windowed)
    {
        if (p->refresh || PRESENT_METHOD(f, 8, PrecisionDisplay)(f, adapter, &m) != 0)
            return 0;
        display = m.format;
        if (display != PRESENT_FORMAT_XRGB8)
            return 0;
        if (PRESENT_METHOD(f, 13, PrecisionConversion)(f, adapter, type, PRESENT_FORMAT_RGB10, display) != 0)
            return 0;
    }
    else
    {
        display = PRESENT_FORMAT_RGB10;
        n = PRESENT_METHOD(f, 6, PrecisionModeCount)(f, adapter, display);
        if (n > 4096)
            return 0;
        for (i = 0; i < n; i++)
            if (PRESENT_METHOD(f, 7, PrecisionEnum)(f, adapter, display, i, &m) == 0 && m.format == display &&
                m.width == p->width && m.height == p->height && (!p->refresh || m.refresh == p->refresh))
            {
                found = 1;
                break;
            }
        if (!found)
            return 0;
    }
    if (PRESENT_METHOD(f, 9, PrecisionType)(f, adapter, type, display, PRESENT_FORMAT_RGB10, p->windowed) != 0)
        return 0;
    if (PRESENT_METHOD(f, 10, PrecisionFormat)(f, adapter, type, display, 1u | 0x80000u, 1, PRESENT_FORMAT_RGB10) != 0)
        return 0;
    if (PRESENT_METHOD(f, 12, PrecisionDepth)(f, adapter, type, display, PRESENT_FORMAT_RGB10, p->depth) != 0)
        return 0;
    if (!precision_scene_eligible(f, adapter, type, display, p->depth))
        return 0;
    if (display != PRESENT_FORMAT_RGB10 && !precision_scene_eligible(f, adapter, type, PRESENT_FORMAT_RGB10, p->depth))
        return 0;
    return 1;
}
static int precision_create(void* f, u32 adapter, u32 type, HANDLE window, u32 behavior, void* params, void** out)
{
    RenderCreate create = PRESENT_METHOD(f, 16, RenderCreate);
    PrecisionParams *native = (PrecisionParams*)params, trial;
    PrecisionDesc desc;
    void* candidate = 0;
    int hr, described;
    if (!feature_enabled(FEATURE_PRESENT_PRECISION))
        return create(f, adapter, type, window, behavior, params, out);
    if (out && !*out && precision_eligible(f, adapter, type, behavior, native))
    {
        trial = *native;
        trial.format = PRESENT_FORMAT_RGB10;
        hr = create(f, adapter, type, window, behavior, &trial, &candidate);
        described = hr >= 0 && candidate && precision_back_desc(candidate, &desc);
        if (described && desc.format == PRESENT_FORMAT_RGB10 && desc.type == 1 && (desc.usage & 1) && !desc.pool &&
            !desc.samples && desc.width == native->width && desc.height == native->height)
        {
            *native = trial;
            native->format = PRESENT_FORMAT_RGB10;
            *out = candidate;
            precision_log("created", &desc, hr);
            return hr;
        }
        precision_log("candidate_rejected", described ? &desc : 0, hr);
        precision_release(candidate);
    }
    hr = create(f, adapter, type, window, behavior, params, out);
    precision_report("native_fallback", hr >= 0 && out ? *out : 0, hr);
    return hr;
}
#undef PRESENT_METHOD
