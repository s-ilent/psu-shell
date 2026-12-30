/* Native five-target scene family. 16-bit UNORM keeps full alpha and the SDR clamp range.
   No COM ownership escapes these calls except the game's original out pointer. */
#define SCENE_FORMAT_SDR 21u  /* A8R8G8B8 */
#define SCENE_FORMAT_HIGH 36u /* A16B16G16R16 */
#define SCENE_SLOTS 5u
#ifndef SCENE_PAIR
#define SCENE_PAIR(i) (((ScenePair*)PSU_SCENE_A_TEXTURE_PTR)[i])
#endif
#define SCENE_A_SURFACE (SCENE_PAIR(0).surface)
typedef struct
{
    void *texture, *surface;
} ScenePair;
typedef struct
{
    u32 format, type, usage, pool, samples, quality, width, height;
} SceneDesc;
typedef struct
{
    u32 width, height, refresh, format;
} SceneMode;
typedef struct
{
    u32 adapter, type;
    HANDLE window;
    u32 behavior;
} SceneCreation;
#ifndef HOST_TEST
typedef char SceneDescABI[sizeof(SceneDesc) == 32 ? 1 : -1];
typedef char SceneModeABI[sizeof(SceneMode) == 16 ? 1 : -1];
typedef char SceneCreationABI[sizeof(SceneCreation) == 16 ? 1 : -1];
#endif
typedef int(WIN* SceneTexture)(void*, u32, u32, u32, u32, u32, u32, void**, HANDLE*);
typedef int(WIN* SceneObject)(void*, void**);
typedef int(WIN* SceneDescCall)(void*, SceneDesc*);
typedef int(WIN* SceneLevelDesc)(void*, u32, SceneDesc*);
typedef int(WIN* SceneLevelSurface)(void*, u32, void**);
typedef int(WIN* SceneCreationCall)(void*, SceneCreation*);
typedef int(WIN* SceneModeCall)(void*, u32, SceneMode*);
typedef int(WIN* SceneCheckFormat)(void*, u32, u32, u32, u32, u32, u32);
typedef int(WIN* SceneCheckDepth)(void*, u32, u32, u32, u32, u32);
typedef int(WIN* SceneTarget)(void*, u32, void*);
typedef int(WIN* SceneGetTarget)(void*, u32, void**);
typedef int(WIN* SceneGetBack)(void*, u32, u32, u32, void**);
#define SCENE_METHOD(o, i, t) ((t)render_vtable(o)[i])
static u32 scene_bind_logged, scene_exit_logged;
static void scene_release(void* p)
{
    if (p)
        SCENE_METHOD(p, 2, RenderRelease)(p);
}
static int scene_surface_desc(void* s, SceneDesc* desc)
{
    return s && SCENE_METHOD(s, 12, SceneDescCall)(s, desc) == 0;
}
/* Check the actual adapter, render-target filtering/blending support and the
   existing depth surface. No temporary device or render-state changes. */
static int scene_precision_supported(void* d, u32 w, u32 h)
{
    SceneCreation c;
    SceneMode m;
    SceneDesc z;
    void *factory = 0, *depth = 0;
    int ok = 0;
    if (SCENE_METHOD(d, 9, SceneCreationCall)(d, &c) != 0 || SCENE_METHOD(d, 8, SceneModeCall)(d, 0, &m) != 0)
        goto done;
    if (SCENE_METHOD(d, 6, SceneObject)(d, &factory) != 0 || !factory)
        goto done;
    if (SCENE_METHOD(d, 40, SceneObject)(d, &depth) != 0 || !scene_surface_desc(depth, &z) || z.samples ||
        z.width < w || z.height < h)
        goto done;
    if (SCENE_METHOD(factory, 10, SceneCheckFormat)(factory, c.adapter, c.type, m.format, 1u | 0x80000u, 3,
                                                    SCENE_FORMAT_HIGH) != 0)
        goto done;
    if (SCENE_METHOD(factory, 10, SceneCheckFormat)(factory, c.adapter, c.type, m.format, 1u | 0x20000u, 3,
                                                    SCENE_FORMAT_HIGH) != 0)
        goto done;
    if (SCENE_METHOD(factory, 12, SceneCheckDepth)(factory, c.adapter, c.type, m.format, SCENE_FORMAT_HIGH, z.format) !=
        0)
        goto done;
    ok = 1;
done:
    scene_release(depth);
    scene_release(factory);
    return ok;
}
static int scene_texture_desc(void* texture, u32 w, u32 h, u32 format)
{
    SceneDesc x;
    return texture && SCENE_METHOD(texture, 17, SceneLevelDesc)(texture, 0, &x) == 0 && x.format == format &&
           x.type == 1 && x.pool == 0 && (x.usage & 1) && !x.samples && x.width == w && x.height == h;
}
static void scene_precision_log(const char* label, u32 requested, u32 actual, int hr)
{
    char b[200], *p = b;
    const char* end = b + sizeof(b) - 3;
    p = put(p, end, "scene_precision ");
    p = put(p, end, label);
    p = put(p, end, " generation=");
    p = dec(p, end, render_generation);
    p = put(p, end, " requested=");
    p = dec(p, end, requested);
    p = put(p, end, " actual=");
    p = dec(p, end, actual);
    p = put(p, end, " hr=");
    p = hex(p, end, (u32)hr);
    emit("render", b, p, sizeof(b));
}
/* Called after the native creation loop, before its resource consumers.
   Never publish a partial family; candidate refs belong to this function
   until all five texture/surface pairs have been verified. */
static int scene_owner(void* resource, void* d)
{
    void* owner = 0;
    int ok = SCENE_METHOD(resource, 3, SceneObject)(resource, &owner) == 0 && owner == d;
    scene_release(owner);
    return ok;
}
static int scene_pair_matches(void* d, ScenePair p, u32 w, u32 h, u32 format)
{
    SceneDesc x;
    void* level = 0;
    int ok = 0;
    if (!scene_texture_desc(p.texture, w, h, format) || !scene_surface_desc(p.surface, &x) || x.format != format ||
        x.width != w || x.height != h || x.samples || x.pool || !(x.usage & 1) || x.type != 1)
        return 0;
    if (!scene_owner(p.texture, d) || !scene_owner(p.surface, d))
        return 0;
    if (SCENE_METHOD(p.texture, 18, SceneLevelSurface)(p.texture, 0, &level) == 0 && level == p.surface)
        ok = 1;
    scene_release(level);
    return ok;
}
static int scene_promote_family(void* d)
{
    ScenePair candidates[SCENE_SLOTS], old[SCENE_SLOTS];
    SceneDesc first;
    void* bound = 0;
    u32 i, w, h;
    int hr = -1;
    if (!d || d != render_device || !render_ready || render_scene_open)
        return 0;
    for (i = 0; i < SCENE_SLOTS; i++)
    {
        candidates[i].texture = candidates[i].surface = 0;
        old[i] = SCENE_PAIR(i);
    }
    scene_bind_logged = scene_exit_logged = 0;
    if (!scene_surface_desc(old[0].surface, &first) || first.width < 2 || first.height < 2 ||
        first.format != SCENE_FORMAT_SDR)
        goto failed;
    if (SCENE_METHOD(d, 38, SceneGetTarget)(d, 0, &bound) != 0 || !bound)
        goto failed;
    for (i = 0; i < SCENE_SLOTS; i++)
    {
        w = i == 4 ? first.width / 2 : first.width;
        h = i == 4 ? first.height / 2 : first.height;
        if (bound == old[i].surface || !scene_pair_matches(d, old[i], w, h, SCENE_FORMAT_SDR))
            goto failed;
    }
    if (!scene_precision_supported(d, first.width, first.height))
        goto failed;
    for (i = 0; i < SCENE_SLOTS; i++)
    {
        w = i == 4 ? first.width / 2 : first.width;
        h = i == 4 ? first.height / 2 : first.height;
        hr = SCENE_METHOD(d, 23, SceneTexture)(d, w, h, 1, 1, SCENE_FORMAT_HIGH, 0, &candidates[i].texture, 0);
        if (hr != 0 || !scene_texture_desc(candidates[i].texture, w, h, SCENE_FORMAT_HIGH))
            goto failed;
        hr = SCENE_METHOD(candidates[i].texture, 18, SceneLevelSurface)(candidates[i].texture, 0,
                                                                        &candidates[i].surface);
        if (hr != 0 || !scene_pair_matches(d, candidates[i], w, h, SCENE_FORMAT_HIGH))
            goto failed;
    }
    for (i = 0; i < SCENE_SLOTS; i++)
        SCENE_PAIR(i) = candidates[i];
    for (i = 0; i < SCENE_SLOTS; i++)
    {
        scene_release(old[i].surface);
        scene_release(old[i].texture);
    }
    scene_release(bound);
    scene_precision_log("family_allocated_5", SCENE_FORMAT_HIGH, SCENE_FORMAT_HIGH, 0);
    return 1;
failed:
    for (i = 0; i < SCENE_SLOTS; i++)
    {
        scene_release(candidates[i].surface);
        scene_release(candidates[i].texture);
    }
    scene_release(bound);
    scene_precision_log("family_unchanged", SCENE_FORMAT_HIGH, 0, hr);
    return 0;
}
#ifndef HOST_TEST
/* Native caller pushes two cdecl arguments and discards EAX. The original
   state setter still executes once, after the candidate transaction. */
static void __cdecl hook_scene_precision_create(u32 state, u32 value)
{
    scene_promote_family(render_device);
    ((void(__cdecl*)(u32, u32))PSU_SCENE_INIT_STATE_TARGET)(state, value);
}
#endif
/* One actual bind and scene exit observation per allocation/generation.
   No changes to target state, viewport, blending, or native HRESULT. */
static void scene_report_target(void* d, void* expected, int hr, const char* label)
{
    void *actual = 0, *back = 0, *depth = 0;
    SceneDesc a, b, z;
    u32 af = 0, bf = 0, zf = 0;
    char line[280], *p = line;
    const char* end = line + sizeof(line) - 3;
    if (SCENE_METHOD(d, 38, SceneGetTarget)(d, 0, &actual) == 0 && scene_surface_desc(actual, &a))
        af = a.format;
    if (SCENE_METHOD(d, 18, SceneGetBack)(d, 0, 0, 0, &back) == 0 && scene_surface_desc(back, &b))
        bf = b.format;
    if (SCENE_METHOD(d, 40, SceneObject)(d, &depth) == 0 && scene_surface_desc(depth, &z))
        zf = z.format;
    p = put(p, end, "scene_precision ");
    p = put(p, end, label);
    p = put(p, end, " generation=");
    p = dec(p, end, render_generation);
    p = put(p, end, " target=");
    p = dec(p, end, af);
    p = put(p, end, " backbuffer=");
    p = dec(p, end, bf);
    p = put(p, end, " depth=");
    p = dec(p, end, zf);
    p = put(p, end, " matches_requested=");
    p = dec(p, end, actual && actual == expected);
    p = put(p, end, " is_backbuffer=");
    p = dec(p, end, actual && actual == back);
    p = put(p, end, " scene_a=");
    p = dec(p, end, actual && actual == SCENE_A_SURFACE);
    p = put(p, end, " hr=");
    p = hex(p, end, (u32)hr);
    emit("render", line, p, sizeof(line));
    scene_release(depth);
    scene_release(back);
    scene_release(actual);
}
static int WIN hook_scene_precision_bind(void* d, u32 index, void* s)
{
    int hr = SCENE_METHOD(d, 37, SceneTarget)(d, index, s);
    if (d == render_device && render_ready && !index && scene_bind_logged != render_generation)
    {
        scene_bind_logged = render_generation;
        scene_report_target(d, s, hr, "bind");
    }
    return hr;
}
static int WIN hook_scene_precision_exit(void* d, u32 index, void* s)
{
    int hr = SCENE_METHOD(d, 37, SceneTarget)(d, index, s);
    if (d == render_device && render_ready && !index && scene_exit_logged != render_generation)
    {
        scene_exit_logged = render_generation;
        scene_report_target(d, s, hr, "exit");
    }
    return hr;
}
#undef SCENE_METHOD
