/* Experimental paired scene surfaces. Native targets remain authoritative;
 * multisampled colour is resolved back into their original texture surfaces.
 * All allocation is opt-in and original device/backbuffer settings unchanged. */
#define MS_SLOTS 4
#ifndef MS_CHECK_CAPS
#define MS_CHECK_CAPS(d, c, z, n) 1 /* standalone host mocks */
#endif
#ifndef MS_NATIVE_SURFACE
#define MS_NATIVE_SURFACE(i) (*(void**)(0xd51038u + (i) * 8u))
#endif
#ifndef MS_NATIVE_TEXTURE
#define MS_NATIVE_TEXTURE(i) (*(void**)(0xd51034u + (i) * 8u))
#endif
static u32 ms_proven, ms_scene_lost, ms_copy_retries, ms_restart_retries;
static GHR ms_last_error;
static u32 ms_request, ms_active, ms_fault, ms_resolves, ms_binds, ms_frames, ms_skips, ms_width, ms_height, ms_format;
static void *ms_dev, *ms_color[MS_SLOTS], *ms_logical[MS_SLOTS], *ms_depth, *ms_old_depth, *ms_back;
static void ms_release(void** p)
{
    if (*p)
    {
        GM(*p, 2, GU0)(*p);
        *p = 0;
    }
}
static void ms_refs(void)
{
    u32 i;
    for (i = 0; i < MS_SLOTS; i++)
        ms_release(&ms_logical[i]);
    ms_release(&ms_old_depth);
    ms_release(&ms_back);
    ms_active = 0;
}
static void ms_free(void)
{
    u32 i;
    ms_refs();
    for (i = 0; i < MS_SLOTS; i++)
        ms_release(&ms_color[i]);
    ms_release(&ms_depth);
    ms_dev = 0;
    ms_width = ms_height = ms_format = 0;
    ms_proven = 0;
}
static int ms_desc(void* s, GDesc* x)
{
    return s && GM(s, 12, Gout)(s, x) >= 0;
}
static int ms_slot(void* s)
{
    u32 i;
    for (i = 0; i < MS_SLOTS; i++)
        if (s && ms_color[i] == s)
            return (int)i;
    return -1;
}
static int ms_native_slot(void* s)
{
    u32 i;
    for (i = 0; i < MS_SLOTS; i++)
        if (s && MS_NATIVE_SURFACE(i) == s)
            return (int)i;
    return -1;
}
static void ms_error(const char* why, GHR h)
{
    char b[240], *p = put(put(b, "scene_msaa failure: "), why);
    g_emit(b, g_hex(p, " hr=", (u32)h));
    ms_fault = 1;
}
/* Native BeginScene is active at these frame sites. End/restart it around
 * StretchRect, which is not required to work inside a scene in D3D9. */
#include "msaa_resolve_transaction.inc"
static int ms_resolve(void* d, int i, int in_scene)
{
    if (i < 0 || i >= MS_SLOTS || !ms_logical[i] || !ms_color[i])
    {
        ms_last_error = (GHR)0x8876086cu;
        ms_error("missing resolve attachments", ms_last_error);
        return 0;
    }
    return ms_resolve_transaction(d, ms_color[i], ms_logical[i], in_scene) >= 0;
}
#include "graphics_restore.inc"
static int ms_allocate(void* d, int i, void* s)
{
    GDesc x;
    GHR h;
    if (!ms_desc(s, &x) || x.format != ms_format || x.ms || x.w != ms_width || x.h != ms_height)
        return 0;
    if (!ms_color[i])
    {
        h = GM(d, 28, Gsurface_create)(d, x.w, x.h, x.format, ms_request, 0, 0, &ms_color[i], 0);
        if (h < 0 || !ms_color[i])
        {
            ms_error("CreateRenderTarget", h);
            return 0;
        }
    }
    {
        GDesc actual;
        if (!ms_desc(ms_color[i], &actual) || actual.format != x.format || actual.w != x.w || actual.h != x.h ||
            actual.ms != ms_request || actual.quality)
        {
            ms_error("MSAA colour descriptor", -1);
            return 0;
        }
    }
    if (ms_logical[i] != s)
    {
        ms_release(&ms_logical[i]);
        GM(s, 1, GU0)(s);
        ms_logical[i] = s;
    }
    return 1;
}
/* 1: MSAA installed; 0: no installation; negative: attachment rollback failed. */
static GHR ms_begin(void* d, void* s)
{
    GDesc rt, ds;
    GHR h, restore = 0;
    void *old = 0, *depth = 0;
    u32 i;
    char b[160], *p;
    if (ms_scene_lost)
        return ms_last_error;
    if (!ms_request || ms_fault || g_multithread || ms_active || ms_native_slot(s) != 0)
        return 0;
    if (!ms_desc(s, &rt) || (rt.format != 21 && rt.format != 36) || rt.ms || !rt.w || !rt.h ||
        GM(d, 38, Gobj)(d, 0, &old) < 0 || !old)
        goto skip;
    if (GM(d, 40, Gout)(d, &depth) < 0 || !ms_desc(depth, &ds) || ds.format != 75 || ds.ms || ds.w != rt.w ||
        ds.h != rt.h)
        goto skip;
    if (ms_dev != d || ms_width != rt.w || ms_height != rt.h || ms_format != rt.format)
    {
        ms_free();
        ms_dev = d;
        ms_width = rt.w;
        ms_height = rt.h;
        ms_format = rt.format;
    }
    if (!ms_proven && !MS_CHECK_CAPS(d, rt.format, ds.format, ms_request))
        goto skip;
    /* Allocate all existing full-size native scene colour targets before switching.
       A partial set would be unsafe for later post passes. */
    for (i = 0; i < MS_SLOTS; i++)
    {
        void* t = MS_NATIVE_SURFACE(i);
        if (t && !ms_allocate(d, i, t))
        {
            if (!ms_fault)
                ms_error("native target incompatible", -1);
            goto skip;
        }
    }
    if (!ms_depth)
    {
        h = GM(d, 29, Gsurface_create)(d, rt.w, rt.h, 75, ms_request, 0, 0, &ms_depth, 0);
        if (h < 0 || !ms_depth)
        {
            ms_error("CreateDepthStencilSurface", h);
            goto skip;
        }
    }
    {
        GDesc actual;
        if (!ms_desc(ms_depth, &actual) || actual.format != ds.format || actual.w != rt.w || actual.h != rt.h ||
            actual.ms != ms_request || actual.quality)
        {
            ms_error("MSAA depth descriptor", -1);
            goto skip;
        }
    }
    /* Prove the resolve on this device before changing live targets. This
       happens before the original clear of A. */
    if (!ms_proven)
    {
        if (!ms_resolve(d, 0, 1))
        {
            if (ms_scene_lost)
                restore = ms_last_error;
            goto skip;
        }
        ms_proven = 1;
    }
    h = ms_pair(d, ms_color[0], ms_depth);
    if (h < 0)
    {
        ms_error("initial target pair", h);
        restore = ms_pair(d, old, depth);
        if (restore < 0)
            ms_error("restore after failed initial target pair", restore);
        goto skip;
    }
    ms_back = old;
    ms_old_depth = depth;
    ms_active = 1;
    ms_binds++;
    if (ms_binds == 1)
    {
        p = g_num(put(b, "scene_msaa active"), " samples=", ms_request);
        p = g_num(p, " format=", rt.format);
        p = g_num(p, " w=", rt.w);
        g_emit(b, g_num(p, " h=", rt.h));
    }
    return 1;
skip:
    if (!ms_skips++)
        g_msg("scene_msaa skipped: allocation/attachment requirements not met; see preceding failure if any");
    if (old)
        GM(old, 2, GU0)(old);
    if (depth)
        GM(depth, 2, GU0)(depth);
    if (ms_fault)
        ms_free();
    else
        ms_refs();
    return restore;
}
typedef GHR(WIN* Gclear)(void*, u32, const void*, u32, u32, float, u32);
static GHR WIN ms_clear(void* d, u32 n, const void* r, u32 flags, u32 color, float depth, u32 stencil)
{
    /* Original A clear is colour-only because game already cleared the
       original depth. Fresh MS depth must be initialized too. */
    if (ms_active)
    {
        GHR h = GM(d, 43, Gclear)(d, n, r, flags | 6, color, depth, stencil);
        if (h >= 0)
            return h;
        ms_error("clear paired depth/stencil", h);
        h = ms_pair(d, ms_logical[0], ms_old_depth);
        ms_refs();
        /* Native fallback is safe only after both attachments were restored. */
        if (h < 0)
        {
            ms_error("restore after failed MSAA clear", h);
            return h;
        }
    }
    return GM(d, 43, Gclear)(d, n, r, flags, color, depth, stencil);
}
static GHR ms_switch(void* d, u32 site, u32 slot, void* s)
{
    void* current = 0;
    int from, to;
    GHR h, failure = 0;
    if (slot)
        return GM(d, 37, Gbind)(d, slot, s);
    if (site == 0x49b497u)
    {
        h = ms_begin(d, s);
        if (h < 0)
            return h;
        if (h > 0)
            return 0;
    }
    if (!ms_active)
        return GM(d, 37, Gbind)(d, slot, s);
    h = GM(d, 38, Gobj)(d, 0, &current);
    if (h < 0 || !current)
    {
        failure = h < 0 ? h : (GHR)0x8876086cu;
        ms_error("query outgoing target", failure);
    }
    from = ms_slot(current);
    ms_release(&current);
    to = ms_native_slot(s);
    if (to < 0)
        to = ms_slot(s);
    if (!failure && site != 0x5d09a2u && from >= 0 && from != to && !ms_resolve(d, from, 1))
        failure = ms_last_error;
    /* Several native post-pass callers ignore this HRESULT. Still bind the
       requested destination to avoid rendering the next pass into its source.
       Report the first failure if binding itself succeeds. */
    if (ms_scene_lost && !failure)
        failure = ms_last_error;
    if (site == 0x49b540u)
    {
        h = ms_pair(d, s, ms_old_depth);
        if (h < 0)
            ms_error("restore original target/depth", h);
        ms_refs();
        return h < 0 ? h : failure;
    }
    if (to >= 0 && (!ms_color[to] || !ms_logical[to]))
    {
        if (!ms_allocate(d, to, s))
        {
            ms_error("unmapped native target", -1);
            h = ms_pair(d, s, ms_old_depth);
            if (h < 0)
                ms_error("restore after unmapped native target", h);
            ms_refs();
            return h < 0 ? h : failure;
        }
    }
    if (to >= 0 && ms_color[to] && ms_logical[to])
    {
        h = GM(d, 37, Gbind)(d, 0, ms_color[to]);
        if (h >= 0)
            ms_binds++;
        else
            ms_error("mapped target", h);
        return h < 0 ? h : failure;
    }
    /* Shadow/auxiliary targets use their own depth binding. Never substitute
       a differently-sized or non-scene surface. */
    h = GM(d, 37, Gbind)(d, slot, s);
    return h < 0 ? h : failure;
}
static void ms_present(void* d)
{
    if (!ms_active)
        return;
    void* current = 0;
    GM(d, 38, Gobj)(d, 0, &current);
    int i = ms_slot(current);
    ms_release(&current);
    if (i >= 0)
        ms_resolve(d, i, 0);
    GHR h = ms_pair(d, ms_back, ms_old_depth);
    if (h < 0)
        ms_error("restore at Present after missing scene exit", h);
    ms_error("frame ended without native scene exit; disabled", -1);
    ms_refs();
}
static void ms_finish(void* d)
{
    void* current = 0;
    int i;
    GHR h;
    if (!ms_active)
        return;
    GM(d, 38, Gobj)(d, 0, &current);
    i = ms_slot(current);
    if (i >= 0)
        ms_resolve(d, i, 1);
    if (i != 0)
    {
        ms_error("scene exit target is not A", -1);
        if (i < 0 && ms_logical[0])
            ms_resolve(d, 0, 1);
    }
    h = ms_pair(d, ms_logical[0], ms_old_depth);
    if (h < 0)
        ms_error("scene exit restore", h);
    else if (!ms_fault)
        ms_frames++;
    ms_release(&current);
    ms_refs();
}
