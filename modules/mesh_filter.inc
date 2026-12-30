/* Scope AF to native indexed mesh draws. Preserve the native mip policy and
   restore actual sampler state before returning to the game's state cache. */
typedef u32(WIN* MeshFilterUInt)(void*);
typedef int(WIN* MeshFilterCaps)(void*, void*);
typedef int(WIN* MeshFilterGet)(void*, u32, u32*);
typedef int(WIN* MeshFilterSamplerGet)(void*, u32, u32, u32*);
typedef int(WIN* MeshFilterSamplerSet)(void*, u32, u32, u32);
typedef int(WIN* MeshFilterTexture)(void*, u32, void**);
typedef int(WIN* MeshFilterLevel)(void*, u32, void*);
typedef int(WIN* MeshFilterDraw)(void*, u32, int, u32, u32, u32, u32);
typedef struct
{
    u32 format, type, usage, pool, samples, quality, width, height;
} MeshFilterDesc;
typedef struct
{
    u32 adapter, type;
    HANDLE window;
    u32 behavior;
} MeshFilterCreation;
typedef struct
{
    u32 slot, min, max, changed_min, changed_max;
} MeshFilterChange;
#define MF(o, i, t) ((t)render_vtable(o)[i])
static u32 mf_generation, mf_limit, mf_fault, mf_draws, mf_samplers;
static void* mf_device;
static int mf_live_enabled = 1; /* Installed hook may pass through for A/B tests. */
static void mf_log(const char* msg)
{
    char line[160], *p = line;
    const char* end = line + sizeof(line) - 3;
    p = put(p, end, "mesh_filter ");
    p = put(p, end, msg);
    p = put(p, end, " generation=");
    p = dec(p, end, render_generation);
    p = put(p, end, " anisotropy=");
    p = dec(p, end, mf_limit);
    p = put(p, end, " draws=");
    p = dec(p, end, mf_draws);
    p = put(p, end, " samplers=");
    p = dec(p, end, mf_samplers);
    emit("render", line, p, sizeof(line));
}
static void mf_toggle(int enabled)
{
    if (mf_live_enabled == enabled)
        return;
    mf_live_enabled = enabled;
    mf_draws = mf_samplers = 0;
    mf_log(enabled ? "test_enabled" : "test_disabled");
}
static u32 mf_cap(void* d)
{
    u32 caps[128];
    MeshFilterCreation c;
    if (MF(d, 9, MeshFilterCaps)(d, &c) < 0 || (c.behavior & 4u) || MF(d, 7, MeshFilterCaps)(d, caps) < 0)
        return 0;
    if (!(caps[16] & 0x400u) || caps[27] < 2)
        return 0;
    return caps[27] < 16 ? caps[27] : 16;
}
static void mf_prepare(void* d)
{
    if (mf_device == d && mf_generation == render_generation)
        return;
    mf_device = d;
    mf_generation = render_generation;
    mf_fault = mf_draws = mf_samplers = 0;
    mf_limit = mf_cap(d);
    mf_log(mf_limit ? "ready" : "unsupported");
}
/* Native anisotropic presets request max=1; upgrade the strength without
   touching native magnification, mip mode, LOD bias or maximum mip level.
   Already sufficient anisotropy is not a modification. */
static int mf_sampler_upgrade(u32 mag, u32 min, u32 mip, u32 oldmax)
{
    return mf_limit >= 2 && mag == 2 && (min == 2 || min == 3) && mip <= 2 && oldmax >= 1 &&
           oldmax <= mf_limit && (min != 3 || oldmax != mf_limit);
}
static int mf_eligible(u32 usage, u32 mag, u32 min, u32 mip, u32 oldmax)
{
    return !(usage & 3u) && mf_sampler_upgrade(mag, min, mip, oldmax);
}
static void mf_restore(void* d, const MeshFilterChange* c)
{
    MeshFilterSamplerSet set = MF(d, 69, MeshFilterSamplerSet);
    int a = c->changed_min ? set(d, c->slot, 6, c->min) : 0;
    int b = c->changed_max ? set(d, c->slot, 10, c->max) : 0;
    if ((a < 0 || b < 0) && !mf_fault)
    {
        mf_fault = 1;
        mf_log("restore_failed_disabled");
    }
}
static u32 mf_begin(void* d, MeshFilterChange* changes)
{
    u32 n = 0, slot, z = 0, fvf = 0;
    MeshFilterSamplerGet get = MF(d, 68, MeshFilterSamplerGet);
    MeshFilterSamplerSet set = MF(d, 69, MeshFilterSamplerSet);
    if (mf_limit < 2 || mf_fault)
        return 0;
    if (MF(d, 58, MeshFilterGet)(d, 7, &z) < 0 || !z)
        return 0;
    /* GetFVF may return zero for a programmable declaration. The two native
       mesh sites are guarded; explicitly reject transformed FVF draws. */
    if (MF(d, 90, MeshFilterCaps)(d, &fvf) < 0 || (fvf & 0x400eu) == 4)
        return 0;
    for (slot = 0; slot < 8; slot++)
    {
        void* t = 0;
        MeshFilterDesc desc;
        u32 mag = 0, min = 0, mip = 0, max = 0;
        int eligible = 0;
        if (MF(d, 64, MeshFilterTexture)(d, slot, &t) >= 0 && t && get(d, slot, 6, &min) >= 0 &&
            (min == 2 || min == 3) &&
            get(d, slot, 5, &mag) >= 0 && mag == 2 && get(d, slot, 7, &mip) >= 0 && mip <= 2 &&
            get(d, slot, 10, &max) >= 0 && mf_sampler_upgrade(mag, min, mip, max) &&
            MF(t, 10, MeshFilterUInt)(t) == 3 &&
            MF(t, 17, MeshFilterLevel)(t, 0, &desc) >= 0)
            eligible = mf_eligible(desc.usage, mag, min, mip, max);
        if (t)
            MF(t, 2, RenderRelease)(t);
        if (!eligible)
            continue;
        changes[n].slot = slot;
        changes[n].min = min;
        changes[n].max = max;
        changes[n].changed_min = 0;
        changes[n].changed_max = max != mf_limit;
        if (changes[n].changed_max && set(d, slot, 10, mf_limit) < 0)
        {
            mf_restore(d, &changes[n]);
            if (mf_fault)
                break;
            continue;
        }
        if (min != 3)
        {
            changes[n].changed_min = 1;
            if (set(d, slot, 6, 3) < 0)
            {
                mf_restore(d, &changes[n]);
                if (mf_fault)
                    break;
                continue;
            }
        }
        n++;
    }
    return n;
}
/* Shared mesh interception point for later per-pixel lighting/AA. No second
   draw hook should claim either native site. Original HRESULT forwarded. */
static int WIN hook_mesh_indexed(void* d, u32 type, int base, u32 min, u32 verts, u32 start, u32 count)
{
    MeshFilterChange changes[8];
    u32 n = 0, changed;
    int hr;
    if (mf_live_enabled && d == render_device && render_ready && render_scene_open && (type == 4 || type == 5))
    {
        mf_prepare(d);
        n = mf_begin(d, changes);
    }
    changed = n;
    hr = MF(d, 82, MeshFilterDraw)(d, type, base, min, verts, start, count);
    while (n)
        mf_restore(d, &changes[--n]);
    if (changed && hr >= 0 && !mf_fault)
    {
        mf_samplers += changed;
        if (++mf_draws == 1)
            mf_log("applied");
    }
    return hr;
}
#undef MF
