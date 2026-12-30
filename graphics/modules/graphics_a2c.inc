/* Legacy cutout AA compatibility path. Raw material alpha is NOT coverage.
 * Use NVIDIA transparency supersampling so native alpha testing, blending,
 * colour/alpha output and depth remain unchanged. ATOC is deliberately not
 * used until material replacements provide explicit coverage alpha. */
#define A2C_TOKEN 0x434f5441u
#define SSAA_TOKEN 0x41415353u
#define A2C_STATE 181u
static u32 ga_mode, ga_supported, ga_ssaa_supported, ga_fault, ga_candidates, ga_draws, ga_converted, ga_rejected;
static u32 ga_key, ga_down, ga_paused;
typedef struct
{
    u32 enabled;
} GAChange;
static int ga_policy(u32 mode, u32 z, u32 zw, u32 at, u32 func, u32 ref, u32 blend, u32 src, u32 dst, u32 op,
                     u32 separate, u32 aa, u32 mask)
{
    if (!mode || !z || !zw || !at || (func != 5 && func != 7) || ref < 128 || ref >= 255 || !aa ||
        mask != 0xffffffffu || separate)
        return 0;
    if (!blend || (src == 2 && dst == 1 && op == 1))
        return 1;
    if (src == 5 && dst == 6 && op == 1 && ref >= 192)
        return 1;
    return 0;
}
static int ga_begin(void* d, GAChange* c)
{
    u32 z, zw, at, func, ref, blend, src = 0, dst = 0, op = 0, separate, aa, mask, fvf, old;
    void *rt = 0, *tex = 0;
    GDesc desc;
    int slot;
    Gget get = GM(d, 58, Gget);
    Gset set = GM(d, 57, Gset);
    c->enabled = 0;
    if (!ga_mode || !ga_ssaa_supported || ga_fault || ga_paused || !ms_active || ms_fault || g_multithread ||
        g_recording)
        return 0;
    /* Reject non-cutouts before attachment and unrelated state queries. */
    if (get(d, 15, &at) < 0 || !at)
        return 0;
    if (GM(d, 38, Gobj)(d, 0, &rt) < 0 || !rt)
        return 0;
    slot = ms_slot(rt);
    ms_release(&rt);
    if (slot != 0)
        return 0;
    if (GM(d, 90, Gout)(d, &fvf) < 0 || (fvf & 0x400eu) == 4)
        return 0;
    if (get(d, 7, &z) < 0 || get(d, 14, &zw) < 0 || get(d, 25, &func) < 0 || get(d, 24, &ref) < 0 ||
        get(d, 27, &blend) < 0 || get(d, 206, &separate) < 0 || get(d, 161, &aa) < 0 || get(d, 162, &mask) < 0)
        return 0;
    if (blend && (get(d, 19, &src) < 0 || get(d, 20, &dst) < 0 || get(d, 171, &op) < 0))
        return 0;
    if (!ga_policy(ga_mode, z, zw, at, func, ref, blend, src, dst, op, separate, aa, mask))
    {
        ga_rejected++;
        return 0;
    }
    if (GM(d, 64, Gobj)(d, 0, &tex) < 0 || !tex)
        return 0;
    if (GM(tex, 10, GU0)(tex) != 3 || ((GHR(WIN*)(void*, u32, GDesc*))GVT(tex)[17])(tex, 0, &desc) < 0 ||
        (desc.usage & 3))
    {
        ms_release(&tex);
        return 0;
    }
    ms_release(&tex);
    /* The documented extension OFF value is D3DFMT_UNKNOWN (zero). Do not
       overwrite a nonzero value owned by another component. */
    if (get(d, A2C_STATE, &old) < 0 || old != 0)
    {
        ga_rejected++;
        return 0;
    }
    ga_candidates++;
    if (set(d, A2C_STATE, SSAA_TOKEN) < 0)
    {
        ga_fault = 1;
        g_msg("cutout SSAA enable rejected; disabled");
        return 0;
    }
    c->enabled = 1;
    return 1;
}
static void ga_end(void* d, GAChange* c)
{
    Gset set = GM(d, 57, Gset);
    if (!c->enabled)
        return;
    if (set(d, A2C_STATE, 0) < 0)
    {
        ga_fault = 1;
        g_msg("cutout SSAA disable failed; further overrides disabled");
    }
    ga_draws++;
}
