/* World colour receiver. Preserve native baked illumination/shadows until
 * each programmable material's complete colour contract is replaced.
 * An immutable opaque-scene source makes equal-depth replays idempotent. */
static void *wa_texture, *wa_surface, *wa_shaders[6];
static u32 wa_w, wa_h, wa_format, wa_shader_faults, wa_copy_fault;
static u32 wa_copies, wa_resolves, wa_draws, wa_skips;
static void wa_free(void)
{
    ms_release(&wa_surface);
    ms_release(&wa_texture);
    for (u32 i = 0; i < 6; i++)
        ms_release(&wa_shaders[i]);
    wa_w = wa_h = wa_format = wa_shader_faults = wa_copy_fault = 0;
}
static void* wa_shader(void* d, u32 kind)
{
    static const char* entries[] = {"WorldColourAO",      "WorldTextureAO",      "WorldTwoStageAO",
                                    "WorldFixedColourAO", "WorldFixedTextureAO", "WorldFixedTwoStageAO"};
    void *blob = 0, *err = 0;
    GBCompile compile;
    GHR h;
    u32 k;
    if (!rp_world_colour(kind))
        return 0;
    k = kind - RP_WORLD_COLOUR;
    if (wa_shader_faults & (1u << k))
        return 0;
    if (wa_shaders[k])
        return wa_shaders[k];
    compile = gb_get_compiler();
    if (!compile)
        goto fail;
    h = compile(pl_ps_source, sizeof(pl_ps_source) - 1, "PSU world receiver", 0, 0, entries[k], "ps_3_0", 0, 0, &blob,
                &err);
    if (h < 0 || !blob)
        goto fail;
    h = GM(d, 106, Gshader)(d, GM(blob, 3, GBPointer)(blob), &wa_shaders[k]);
    if (h < 0 || !wa_shaders[k])
        goto fail;
    ms_release(&blob);
    ms_release(&err);
    return wa_shaders[k];
fail:
    gp_compiler_diagnostic(err, "world AO compiler: ");
    ms_release(&blob);
    ms_release(&err);
    ms_release(&wa_shaders[k]);
    wa_shader_faults |= 1u << k;
    g_msg(entries[k]);
    return 0;
}
/* Cache a native-format copy only for the non-MSAA scene. With MSAA, reuse
 * its existing logical resolve texture; source and destination differ. */
static int wa_alloc(void* d, const GDesc* x)
{
    GDesc desc;
    if (wa_texture && wa_surface && wa_w == x->w && wa_h == x->h && wa_format == x->format)
        return 1;
    ms_release(&wa_surface);
    ms_release(&wa_texture);
    if (GM(d, 23, Gtex_create)(d, x->w, x->h, 1, 1, x->format, 0, &wa_texture, 0) < 0 || !wa_texture ||
        GM(wa_texture, 18, Gobj)(wa_texture, 0, &wa_surface) < 0 || !wa_surface || !ms_desc(wa_surface, &desc) ||
        desc.w != x->w || desc.h != x->h || desc.format != x->format || desc.ms)
        goto fail;
    wa_w = x->w;
    wa_h = x->h;
    wa_format = x->format;
    return 1;
fail:
    ms_release(&wa_surface);
    ms_release(&wa_texture);
    return 0;
}
static void* wa_scene(void* d, void* rt, int* scene_ok, u32* multisampled)
{
    GDesc x;
    void *tex = 0, *surf = 0;
    GHR h, b;
    *scene_ok = 1;
    *multisampled = 0;
    if (wa_copy_fault || !rt || !ms_desc(rt, &x) || (x.format != 21 && x.format != 36) || !x.w || !x.h ||
        x.w > 16777216u / x.h)
        return 0;
    if (ms_active)
    {
        if (rt != ms_color[0] || !x.ms || ms_logical[0] != MS_NATIVE_SURFACE(0))
            return 0;
        tex = MS_NATIVE_TEXTURE(0);
        if (!tex || GM(tex, 18, Gobj)(tex, 0, &surf) < 0 || surf != ms_logical[0] || surf == rt)
        {
            ms_release(&surf);
            return 0;
        }
        ms_release(&surf);
        if (!ms_resolve(d, 0, 1))
        {
            *scene_ok = 0;
            goto fail;
        }
        *multisampled = 1;
        wa_resolves++;
        GM(tex, 1, GU0)(tex);
        return tex;
    }
    if (x.ms || ms_native_slot(rt) != 0)
        return 0;
    if (!wa_alloc(d, &x) || wa_surface == rt)
        goto fail;
    /* D3D9 StretchRect must be outside BeginScene, as in ms_resolve. */
    if (GM(d, 42, G0)(d) < 0)
    {
        *scene_ok = 0;
        goto fail;
    }
    h = GM(d, 34, Gstretch)(d, rt, 0, wa_surface, 0, 0);
    b = GM(d, 41, G0)(d);
    if (b < 0)
        *scene_ok = 0;
    if (h < 0 || b < 0)
        goto fail;
    wa_copies++;
    GM(wa_texture, 1, GU0)(wa_texture);
    return wa_texture;
fail:
    wa_copy_fault = 1;
    g_msg("world AO scene copy failed; native colour retained");
    return 0;
}
