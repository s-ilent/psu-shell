/* Scoped character material view and lighting variants.
 * Included after material_probe_native.inc; no new provenance publication. */
#define MD_FIRST 62u
#define MD_REGS 13u
#define MD_SLOT 3u
static const u32 md_keys[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
static const unsigned char md_rgb[10][3] = {{40, 40, 40},    {255, 116, 72},  {64, 178, 255},  {255, 205, 40},
                                            {80, 255, 118},  {207, 110, 255}, {255, 100, 180}, {100, 230, 220},
                                            {110, 135, 255}, {255, 255, 255}};
static const char md_source[] =
    "float4 Diffuse:register(c0);float4 Combiner:register(c57);\n"
    "float4 Counts:register(c62);float4 Lane[12]:register(c63);\n"
    "sampler2D Base:register(s0);sampler2D Layer:register(s1);sampler2D Mask:register(s3);\n"
    "float3 Weights(float v,float n){v=saturate(v)*255;\n"
    "if(n==1)return float3(v/255,0,0);\n"
    "if(n==2)return saturate(float3(min(v/128,(255-v)/127),(v-128)/127,0));\n"
    "if(n==3)return saturate(float3(min(v,170-v),min(v-85,255-v),v-170)/85);return 0;}\n"
    "float4 MaterialID(float4 uv:TEXCOORD2):COLOR0{\n"
    "float2 baseUV=Combiner.y!=0?uv.zw:uv.xy;float4 tex=tex2D(Base,baseUV);\n"
    "float alpha=(Combiner.x==0||Combiner.x==2)?saturate(Diffuse.a)*tex.a:tex.a;\n"
    "if(Combiner.x==1){float a=tex2D(Layer,Combiner.z!=0?uv.zw:uv.xy).a;alpha=a+tex.a*(1-a);}\n"
    "float4 m=tex2D(Mask,baseUV);float3 "
    "r=Weights(m.r,Counts.x),g=Weights(m.g,Counts.y),b=Weights(m.b,Counts.z),a=Weights(m.a,Counts.w);\n"
    "float3 "
    "rgb=r.x*Lane[0].rgb+r.y*Lane[1].rgb+r.z*Lane[2].rgb+g.x*Lane[3].rgb+g.y*Lane[4].rgb+g.z*Lane[5].rgb+b.x*Lane[6]."
    "rgb+b.y*Lane[7].rgb+b.z*Lane[8].rgb+a.x*Lane[9].rgb+a.y*Lane[10].rgb+a.z*Lane[11].rgb;\n"
    "float coverage=dot(r+g+b+a,float3(1,1,1));return "
    "float4(saturate(rgb+max(0,1-coverage)*(40.0/255.0)),saturate(alpha));}\n";
static void *md_shader, *md_lit_shader, *md_lit_ao_shader;
static u32 md_draws, md_lit_draws, md_lit_fault, md_ao_fault;
typedef struct
{
    void* texture;
    u32 saved[11], active;
    float constants[MD_REGS * 4];
} MDChange;
static int md_constants_mode(const MRLayout* l, float* out, int lighting)
{
    unsigned int present, c, j, k, id, active = 0;
    if (!mr_layout_valid(l, &present) || !present)
        return 0;
    for (c = 0; c < MD_REGS * 4; c++)
        ((volatile float*)out)[c] = 0;
    for (c = 0; c < 4; c++)
    {
        out[c] = (float)l->count[c];
        for (j = 0; j < l->count[c]; j++)
        {
            id = l->family[c][j];
            if (lighting)
            {
                if (id <= 4)
                {
                    out[4 + 4 * (3 * c + j) + id - 1] = 1;
                    active = 1;
                }
            }
            else
                for (k = 0; k < 3; k++)
                    out[4 + 4 * (3 * c + j) + k] = (float)md_rgb[id][k] / 255.0f;
        }
    }
    return !lighting || active;
}
static void md_free(void)
{
    ms_release(&md_shader);
    ms_release(&md_lit_shader);
    ms_release(&md_lit_ao_shader);
    mt_debug_fault = md_lit_fault = md_ao_fault = 0;
}
/* AO is optional: failure of the larger replay shader must never disable the
 * ordinary character-lighting shader. Latch each entry independently. */
static int md_compile_variant(void* d, unsigned int variant)
{
    static const char* entries[] = {"MaterialID", "LitMaterialPS", "LitMaterialAOReplacePS"};
    void** out = variant == 0 ? &md_shader : variant == 1 ? &md_lit_shader : &md_lit_ao_shader;
    u32* fault = variant == 0 ? &mt_debug_fault : variant == 1 ? &md_lit_fault : &md_ao_fault;
    const char* src = variant ? pl_ps_source : md_source;
    u32 len = variant ? sizeof(pl_ps_source) - 1 : sizeof(md_source) - 1;
    void *blob = 0, *err = 0;
    GBCompile compile;
    GHR h;
    if (*fault)
        return 0;
    if (*out)
        return 1;
    compile = gb_get_compiler();
    if (!compile)
        goto fail;
    h = compile(src, len, "PSU character material", 0, 0, entries[variant], "ps_3_0", 0, 0, &blob, &err);
    if (h < 0 || !blob)
        goto fail;
    h = GM(d, 106, Gshader)(d, GM(blob, 3, GBPointer)(blob), out);
    if (h < 0 || !*out)
        goto fail;
    ms_release(&blob);
    ms_release(&err);
    return 1;
fail:
    g_msg(entries[variant]);
    if (err)
    {
        const char* msg = GM(err, 3, GBPointer)(err);
        u32 size = GM(err, 4, GU0)(err), i = 0;
        char line[256];
        for (; msg && i < size && i < sizeof(line) - 1 && msg[i]; i++)
            line[i] = msg[i];
        line[i] = 0;
        if (i)
            g_msg(line);
    }
    ms_release(&blob);
    ms_release(&err);
    ms_release(out);
    *fault = 1;
    g_msg("material shader setup failed; variant disabled");
    return 0;
}
static int md_compile(void* d)
{
    return md_compile_variant(d, 0);
}
static int md_lit_compile(void* d)
{
    return md_compile_variant(d, 1);
}
static int md_lit_ao_compile(void* d)
{
    return md_compile_variant(d, 2);
}
/* Shader restoration is needed before replay/fallback or the outer pl_restore.
 * Always attempt every saved state even if a preceding restoration fails. */
static int md_end(void* d, MDChange* c)
{
    unsigned int i;
    int ok = 1;
    if (!c->active)
        return 1;
    if (GM(d, 107, Gout)(d, pl_shader[4]) < 0)
        ok = 0;
    if (GM(d, 65, Gbind)(d, MD_SLOT, c->texture) < 0)
        ok = 0;
    for (i = 0; i < COUNT(md_keys); i++)
        if (GM(d, 69, Gset2)(d, MD_SLOT, md_keys[i], c->saved[i]) < 0)
            ok = 0;
    if (GM(d, 109, GBConst)(d, MD_FIRST, c->constants, MD_REGS) < 0)
        ok = 0;
    ms_release(&c->texture);
    c->active = 0;
    if (!ok)
    {
        mt_debug_fault = 1;
        pl_fault = 1;
        g_msg("material ID state restoration failed");
    }
    return ok;
}
static int md_begin_mode(void* d, MDChange* c, int lighting)
{
    void *base = 0, *mask = 0;
    MTMeta meta;
    float constants[MD_REGS * 4];
    u32 i, u, v;
    GHR h;
    u32 values[11] = {0, 0, 3, 0, 1, 1, 0, 0, 0, 1, 0};
    c->active = 0;
    c->texture = 0;
    if ((lighting ? !mt_lighting_active() : !mt_debug_active()) || pl_third_op || pl_combiner > 3 || g_recording ||
        g_multithread)
        return 0;
    if (lighting && pl_combiner != 0 && pl_combiner != 2)
        return 0;
    if (GM(d, 64, Gobj)(d, 0, &base) < 0 || !base || !mt_mask_get(base, &mask, &meta) ||
        !md_constants_mode(&meta.layout, constants, lighting))
        goto end;
    if (GM(d, 68, Gget2)(d, 0, 1, &u) < 0 || GM(d, 68, Gget2)(d, 0, 2, &v) < 0 || u < 1 || u > 3 || v < 1 || v > 3)
        goto end;
    values[0] = u;
    values[1] = v;
    if (lighting)
        values[4] = values[5] = 2;
    if (!(lighting ? md_lit_compile(d) : md_compile(d)) || GM(d, 64, Gobj)(d, MD_SLOT, &c->texture) < 0 ||
        GM(d, 110, GBConst)(d, MD_FIRST, c->constants, MD_REGS) < 0)
        goto end;
    for (i = 0; i < COUNT(md_keys); i++)
        if (GM(d, 68, Gget2)(d, MD_SLOT, md_keys[i], &c->saved[i]) < 0)
            goto end;
    c->active = 1;
    h = GM(d, 65, Gbind)(d, MD_SLOT, mask);
    for (i = 0; i < COUNT(md_keys) && h >= 0; i++)
        h = GM(d, 69, Gset2)(d, MD_SLOT, md_keys[i], values[i]);
    if (h >= 0)
        h = GM(d, 109, GBConst)(d, MD_FIRST, constants, MD_REGS);
    if (h >= 0)
        h = GM(d, 107, Gout)(d, lighting ? md_lit_shader : md_shader);
    if (h < 0)
    {
        md_end(d, c);
        if (lighting)
            md_lit_fault = 1;
        else
            mt_debug_fault = 1;
        g_msg("material bind failed");
    }
end:
    ms_release(&base);
    ms_release(&mask);
    if (!c->active)
        ms_release(&c->texture);
    return c->active != 0;
}
static int md_begin(void* d, MDChange* c)
{
    return md_begin_mode(d, c, 0);
}
static int md_begin_lit(void* d, MDChange* c)
{
    return md_begin_mode(d, c, 1);
}
/* State block retains the exact mask used for the original draw. Never replay
 * an enhanced draw using stale material data. */
static int md_replay_current(void* d)
{
    void *base = 0, *bound = 0, *current = 0;
    MTMeta meta;
    int ok = 0;
    if (GM(d, 64, Gobj)(d, 0, &base) >= 0 && base && GM(d, 64, Gobj)(d, MD_SLOT, &bound) >= 0 && bound &&
        mt_mask_get(base, &current, &meta) && current == bound)
        ok = 1;
    ms_release(&base);
    ms_release(&bound);
    ms_release(&current);
    return ok;
}
