#include "compiler_diagnostic.h"
/* Candidate fixed-function replacement, scoped to observed one- and two-texture
 * normal-bearing vertex layouts. Unknown state -> original draw. */
#include "legacy_lit_vs_source.inc"
#include "legacy_lit_ps_source.inc"
#define PL_VC 34
#define PL_PC 60
static u32 pl_enabled, pl_key = 118, pl_down, pl_fault, pl_candidates, pl_draws, pl_rigid, pl_weighted, pl_skip_state,
                       pl_skip_light, pl_skip_matrix, pl_fallback;
static u32 pl_debug, pl_report_pending, pl_reported_candidates, pl_reported_draws;
static u32 pl_skip_render, pl_skip_decl, pl_skip_combiner, pl_skip_texture, pl_skip_fog, pl_skip_material;
static void *pl_dev, *pl_shader[5], *pl_geometry_ps;
static u32 pl_geometry_fault;
static u32 pl_candidate_fvf, pl_combiner, pl_reason, pl_bad_key, pl_bad_value, pl_bad_want;
static u32 pl_wfog, pl_third_op, pl_third_draws;
typedef struct
{
    float vs[PL_VC * 4], ps[PL_PC * 4];
    u32 fog, active;
} PLChange;
static void pl_free(void)
{
    u32 i;
    for (i = 0; i < 5; i++)
        ms_release(&pl_shader[i]);
    ms_release(&pl_geometry_ps);
    pl_geometry_fault = 0;
    pl_dev = 0;
}
static void pl_error(const char* why, GHR hr)
{
    char b[200], *p = put(put(b, "perpixel failure: "), why);
    g_emit(b, g_hex(p, " hr=", (u32)hr));
    pl_fault = 1;
}
static int pl_compile(void* d)
{
    static const char* entries[] = {"RigidVS", "WeightedVS", "Rigid2VS", "Weighted2VS", "LitPS"};
    u32 i;
    void *blob = 0, *err = 0;
    GBCompile compile;
    GHR h;
    if (pl_dev == d && pl_shader[0] && pl_shader[1] && pl_shader[2] && pl_shader[3] && pl_shader[4])
        return 1;
    pl_free();
    pl_dev = d;
    compile = gb_get_compiler();
    if (!compile)
    {
        pl_error("compiler unavailable", -1);
        return 0;
    }
    for (i = 0; i < 5; i++)
    {
        const char* src = i == 4 ? pl_ps_source : pl_vs_source;
        u32 len = i == 4 ? sizeof(pl_ps_source) - 1 : sizeof(pl_vs_source) - 1;
        h = compile(src, len, "PSU per-pixel", 0, 0, entries[i], i == 4 ? "ps_3_0" : "vs_3_0", 0, 0, &blob, &err);
        if (h < 0 || !blob)
        {
            gp_compiler_diagnostic(err, "perpixel compiler: ");
            ms_release(&err);
            ms_release(&blob);
            pl_error(entries[i], h);
            return 0;
        }
        ms_release(&err);
        h = GM(d, i == 4 ? 106 : 91, Gshader)(d, GM(blob, 3, GBPointer)(blob), &pl_shader[i]);
        ms_release(&blob);
        if (h < 0 || !pl_shader[i])
        {
            pl_error(entries[i], h);
            return 0;
        }
    }
    g_msg("perpixel shaders compiled and created");
    return 1;
}
/* Lazy geometry-only variant. A compiler failure leaves the early diagnostic
 * branch available and does not disable ordinary lighting. */
static void* pl_geometry_shader(void* d)
{
    void *blob = 0, *err = 0;
    GBCompile compile;
    GHR h = -1;
    if (pl_geometry_fault)
        return 0;
    if (pl_geometry_ps)
        return pl_geometry_ps;
    compile = gb_get_compiler();
    if (compile)
    {
        h = compile(pl_ps_source, sizeof(pl_ps_source) - 1, "PSU lit geometry", 0, 0, "LitGeometryPS", "ps_3_0", 0, 0,
                    &blob, &err);
        if (h >= 0 && blob)
            h = GM(d, 106, Gshader)(d, GM(blob, 3, GBPointer)(blob), &pl_geometry_ps);
    }
    if (h < 0 || !pl_geometry_ps)
    {
        gp_compiler_diagnostic(err, "lit geometry compiler: ");
        ms_release(&pl_geometry_ps);
        pl_geometry_fault = 1;
        g_msg("lit geometry variant unavailable; diagnostic fallback");
    }
    ms_release(&blob);
    ms_release(&err);
    return pl_geometry_ps;
}
static float pl_float(u32 v)
{
    union
    {
        u32 u;
        float f;
    } x;
    x.u = v;
    return x.f;
}
static void pl_colour(float* c, u32 v)
{
    c[0] = (float)((v >> 16) & 255) / 255;
    c[1] = (float)((v >> 8) & 255) / 255;
    c[2] = (float)(v & 255) / 255;
    c[3] = (float)(v >> 24) / 255;
}
static void pl_mul(float* r, const float* a, const float* b)
{
    u32 i, j, k;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
        {
            float v = 0;
            for (k = 0; k < 4; k++)
                v += a[i * 4 + k] * b[k * 4 + j];
            r[i * 4 + j] = v;
        }
}
static int pl_normal(float* r, const float* m)
{
    float a = m[0], b = m[1], c = m[2], d = m[4], e = m[5], f = m[6], g = m[8], h = m[9], i = m[10];
    float det = a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g);
    if (!(det > 1e-10f || det < -1e-10f))
        return 0;
    r[0] = (e * i - f * h) / det;
    r[1] = (f * g - d * i) / det;
    r[2] = (d * h - e * g) / det;
    r[3] = 0;
    r[4] = (c * h - b * i) / det;
    r[5] = (a * i - c * g) / det;
    r[6] = (b * g - a * h) / det;
    r[7] = 0;
    r[8] = (b * f - c * e) / det;
    r[9] = (c * d - a * f) / det;
    r[10] = (a * e - b * d) / det;
    r[11] = 0;
    return 1;
}
static void pl_transform(float* r, const float* v, const float* m, float w)
{
    u32 j;
    for (j = 0; j < 3; j++)
        r[j] = v[0] * m[j] + v[1] * m[4 + j] + v[2] * m[8 + j] + w * m[12 + j];
}
static int pl_decl(void* d, u32 fvf)
{
    static const u32 rigid[] = {0, 2, 0x000c0000, 0x00030002, 0x00180000, 0x00050001, 0x00200000, 0x01050001};
    static const u32 weighted[] = {0,          2,          0x000c0000, 0x00010002, 0x00180000,
                                   0x00030002, 0x00240000, 0x00050001, 0x002c0000, 0x01050001};
    void* o = 0;
    u32 n = 65, elems[130], i, w = (fvf & 0xe) == 0xa, t = (fvf & 0xf00) == 0x200, used = (w ? 4 : 3) + t;
    const u32* expected = w ? weighted : rigid;
    int good = 0;
    if (GM(d, 88, Gout)(d, &o) >= 0 && o)
    {
        if (GM(o, 4, Gcode)(o, 0, &n) >= 0 && n == used + 1 && GM(o, 4, Gcode)(o, elems, &n) >= 0 && n == used + 1)
        {
            good = elems[used * 2] == 0xff && elems[used * 2 + 1] == 0x11;
            for (i = 0; i < used * 2; i++)
                if (elems[i] != expected[i])
                    good = 0;
        }
    }
    ms_release(&o);
    return good;
}
static int pl_state(void* d, u32 key, u32 want)
{
    u32 v = 0xffffffffu;
    if (GM(d, 58, Gget)(d, key, &v) >= 0 && v == want)
        return 1;
    pl_bad_key = key;
    pl_bad_value = v;
    pl_bad_want = want;
    return 0;
}
static int pl_stage(void* d, u32 stage, u32 key, u32 want)
{
    u32 v = 0xffffffffu;
    if (GM(d, 66, Gget2)(d, stage, key, &v) >= 0 && v == want)
        return 1;
    pl_bad_key = 0x10000u + stage * 256 + key;
    pl_bad_value = v;
    pl_bad_want = want;
    return 0;
}
/* Third stage: restrict to ordinary diffuse/current/texture arguments, no
 * modifiers, no TEMP output, no projected/generated UV. Stop at stage 3. */
static int pl_third(void* d, u32 two, u32* v)
{
    Gget2 get = GM(d, 66, Gget2);
    u32 j;
    static const u32 ids[] = {1, 2, 3, 11, 4, 5, 6};
    if (get(d, 2, 1, &v[0]) < 0)
        return 0;
    if (v[0] == 1)
    {
        v[0] = 0;
        return 1;
    }
    for (j = 1; j < 7; j++)
        if (get(d, 2, ids[j], &v[j]) < 0)
            return 0;
    if ((v[0] != 4 && v[0] != 13) || v[1] > 2 || v[2] > 2 || v[3] > two || v[5] > 2 || v[6] > 2 ||
        (v[4] != 2 && v[4] != 3 && v[4] != 4 && v[4] != 7 && v[4] != 10 && v[4] != 11 && v[4] != 13) ||
        !pl_stage(d, 2, 24, 0) || !pl_stage(d, 2, 28, 1) || !pl_stage(d, 3, 1, 1))
    {
        if (!pl_bad_key)
        {
            pl_bad_key = 0x10201;
            pl_bad_value = v[0];
            pl_bad_want = 1;
        }
        return 0;
    }
    v[7] = (v[0] == 13 || v[4] == 13 || v[1] == 2 || v[2] == 2 || (v[4] != 3 && v[5] == 2) || (v[4] != 2 && v[6] == 2));
    return 1;
}
/* Exact observed stage combinations. Disabled colour stage terminates the
 * fixed-function combiner regardless of stale alpha-stage states. */
static int pl_combiner_state(void* d, u32 two, u32* mode, u32* uv0, u32* uv1, u32* third)
{
    u32 c0 = 0, c1 = 0, a1 = 0;
    Gget2 get = GM(d, 66, Gget2);
    if (get(d, 0, 1, &c0) < 0 || get(d, 1, 1, &c1) < 0 || get(d, 0, 11, uv0) < 0 || *uv0 > two ||
        !pl_stage(d, 0, 24, 0) || !pl_stage(d, 0, 28, 1) || !pl_stage(d, 0, 2, 2) || !pl_stage(d, 0, 5, 2))
        return 0;
    *uv1 = 0;
    for (u32 k = 0; k < 8; k++)
        third[k] = 0;
    if (c0 == 4 && c1 == 1 && pl_stage(d, 0, 4, 4) && pl_stage(d, 0, 3, 1) && pl_stage(d, 0, 6, 1))
    {
        *mode = 0;
        return 1;
    }
    /* Texture stages and UV sets are independent. RigidVS/WeightedVS
     * already duplicate UV0, so the same supported combiner can use TEX1. */
    if (c0 != 2 || !pl_stage(d, 0, 4, 2) || get(d, 1, 11, uv1) < 0 || *uv1 > two || !pl_stage(d, 1, 24, 0) ||
        !pl_stage(d, 1, 28, 1) || get(d, 1, 4, &a1) < 0)
        return 0;
    if (!pl_third(d, two, third))
        return 0;
    if (c1 == 13 && a1 == 11 && pl_stage(d, 1, 2, 2) && pl_stage(d, 1, 3, 1) && pl_stage(d, 1, 5, 2) &&
        pl_stage(d, 1, 6, 1))
    {
        *mode = 1;
        return 1;
    }
    if (c1 == 4 && a1 == 4 && pl_stage(d, 1, 2, 0) && pl_stage(d, 1, 3, 1) && pl_stage(d, 1, 5, 0) &&
        pl_stage(d, 1, 6, 1))
    {
        *mode = 2;
        return 1;
    }
    if (c1 == 10 && a1 == 2 && pl_stage(d, 1, 2, 1) && pl_stage(d, 1, 3, 2) && pl_stage(d, 1, 5, 1))
    {
        *mode = 3;
        return 1;
    }
    return 0;
}
static int pl_texture(void* d, u32 stage)
{
    void* tex = 0;
    GDesc desc;
    int ok = 0;
    if (GM(d, 64, Gobj)(d, stage, &tex) >= 0 && tex)
        ok = GM(tex, 10, GU0)(tex) == 3 && ((GHR(WIN*)(void*, u32, GDesc*))GVT(tex)[17])(tex, 0, &desc) >= 0 &&
             !(desc.usage & 3);
    ms_release(&tex);
    return ok;
}
static int pl_restore(void* d, PLChange* c)
{
    int ok = 1;
    if (GM(d, 107, Gout)(d, 0) < 0)
        ok = 0;
    if (GM(d, 92, Gout)(d, 0) < 0)
        ok = 0;
    if (GM(d, 94, GBConst)(d, 0, c->vs, PL_VC) < 0)
        ok = 0;
    if (GM(d, 109, GBConst)(d, 0, c->ps, PL_PC) < 0)
        ok = 0;
    if (GM(d, 57, Gset)(d, 28, c->fog) < 0)
        ok = 0;
    c->active = 0;
    if (!ok)
        pl_error("restore", -1);
    return ok;
}
static __attribute__((noinline)) int pl_begin(void* d, PLChange* c)
{
    void *vs = 0, *ps = 0, *rt = 0;
    u32 fvf = 0, weights, two, comb = 0, uv0 = 0, uv1 = 0, mode = 0, table = 0, vertex = 0, range = 0, norm = 0,
        ambient = 0, spec = 0, viewer = 0, color = 0, start = 0, end = 0, density = 0, lightn = 0, i, j, third[8];
    float vc[PL_VC * 4], pc[PL_PC * 4], view[16], world[16], mat[17];
    union
    {
        u32 u[26];
        float f[26];
    } light;
    Gget get = GM(d, 58, Gget);
    GHR h;
    c->active = 0;
    pl_candidate_fvf = pl_combiner = pl_reason = pl_bad_key = pl_bad_value = pl_bad_want = pl_third_op = 0;
    if (!pl_enabled || pl_fault || g_recording || g_multithread)
        return 0;
    if (GM(d, 90, Gout)(d, &fvf) < 0 || (fvf != 0x112 && fvf != 0x11a && fvf != 0x212 && fvf != 0x21a) ||
        !pl_state(d, 137, 1))
        return 0;
    if (GM(d, 93, Gout)(d, &vs) < 0 || GM(d, 108, Gout)(d, &ps) < 0)
    {
        ms_release(&vs);
        ms_release(&ps);
        return 0;
    }
    if (vs || ps)
    {
        ms_release(&vs);
        ms_release(&ps);
        return 0;
    }
    if (GM(d, 38, Gobj)(d, 0, &rt) < 0 || !rt)
        return 0;
    i = ms_active ? ms_slot(rt) == 0 : ms_native_slot(rt) == 0;
    ms_release(&rt);
    if (!i)
        return 0;
    pl_candidates++;
    pl_candidate_fvf = fvf;
    weights = (fvf & 0xe) == 0xa;
    two = (fvf & 0xf00) == 0x200;
    if (!pl_state(d, 151, weights ? 3 : 0) || !pl_state(d, 167, 0) || !pl_state(d, 7, 1) || !pl_state(d, 9, 2) ||
        !pl_state(d, 152, 0) || !pl_state(d, 128, 0) || !pl_state(d, 129, 0) || !pl_state(d, 130, 0) ||
        !pl_state(d, 131, 0))
    {
        pl_skip_render++;
        pl_reason = 1;
        goto state;
    }
    if (!pl_decl(d, fvf))
    {
        pl_skip_decl++;
        pl_reason = 2;
        goto state;
    }
    if (!pl_combiner_state(d, two, &comb, &uv0, &uv1, third))
    {
        pl_skip_combiner++;
        pl_reason = 3;
        goto state;
    }
    pl_combiner = comb;
    pl_third_op = third[0];
    pl_bad_key = pl_bad_value = pl_bad_want = 0;
    if (!pl_texture(d, 0) || (comb && comb != 2 && !pl_texture(d, 1)) || (third[7] && !pl_texture(d, 2)))
    {
        pl_skip_texture++;
        pl_reason = 4;
        goto state;
    }
    if (get(d, 28, &mode) < 0 || get(d, 143, &norm) < 0 || get(d, 139, &ambient) < 0 || get(d, 29, &spec) < 0 ||
        get(d, 142, &viewer) < 0 ||
        (mode &&
         (get(d, 35, &table) < 0 || get(d, 140, &vertex) < 0 || get(d, 48, &range) < 0 || get(d, 34, &color) < 0 ||
          get(d, 36, &start) < 0 || get(d, 37, &end) < 0 || get(d, 38, &density) < 0 || table > 3 || vertex > 3)))
    {
        pl_skip_fog++;
        pl_reason = 5;
        goto state;
    }
    for (i = 0; i < PL_VC * 4; i++)
        ((volatile float*)vc)[i] = 0;
    for (i = 0; i < PL_PC * 4; i++)
        ((volatile float*)pc)[i] = 0;
    if (GM(d, 45, Gget)(d, 2, (u32*)view) < 0 || GM(d, 45, Gget)(d, 3, (u32*)(vc + 112)) < 0)
        goto matrix;
    for (i = 0; i < (weights ? 4u : 1u); i++)
    {
        if (GM(d, 45, Gget)(d, 256 + i, (u32*)world) < 0)
            goto matrix;
        pl_mul(vc + i * 16, world, view);
        if (!pl_normal(vc + 64 + i * 12, vc + i * 16))
            goto matrix;
    }
    if (GM(d, 50, Gout)(d, mat) < 0)
    {
        pl_skip_material++;
        pl_reason = 6;
        goto state;
    }
    for (i = 0; i < 16; i++)
        pc[i] = mat[i];
    pl_colour(pc + 16, ambient);
    pc[21] = (float)(spec != 0);
    pc[22] = mat[16];
    pc[23] = (float)(viewer != 0);
    pl_colour(pc + 24, color);
    pc[28] = vc[128] = pl_float(start);
    pc[29] = vc[129] = pl_float(end);
    pc[30] = vc[130] = pl_float(density);
    pc[31] = mode ? (float)table : 0;
    vc[131] = mode && !table ? (float)vertex : 0;
    vc[132] = (float)(norm != 0);
    vc[133] = (float)(range != 0);
    pc[32] = (float)(mode != 0);
    pc[33] = (float)(pl_wfog && vc[115] == 0 && vc[119] == 0 && vc[123] == 1 && vc[127] == 0);
    pc[34] = (float)vertex;
    pc[35] = (float)pl_debug;
    pc[228] = (float)comb;
    pc[229] = (float)uv0;
    pc[230] = (float)uv1;
    for (i = 0; i < 8; i++)
        pc[232 + i] = (float)third[i];
    if (mode && (table == 3 || (!table && vertex == 3)) && !(pc[29] > pc[28]))
    {
        pl_skip_fog++;
        pl_reason = 5;
        goto state;
    }
    for (i = 0; i < 8; i++)
    {
        u32 enabled = 0;
        float* l;
        if (GM(d, 54, Gget)(d, i, &enabled) < 0 || !enabled)
            continue;
        light.u[0] = 0xffffffffu;
        if (GM(d, 52, Gget)(d, i, light.u) < 0 || (light.u[0] != 1 && light.u[0] != 3))
        {
            pl_bad_key = i;
            pl_bad_value = light.u[0];
            goto lights;
        }
        l = pc + 36 + 24 * lightn++;
        for (j = 0; j < 12; j++)
            l[j] = light.f[1 + j]; /* D3DLIGHT9 order: diffuse,specular,ambient; swap to shader order. */
        for (j = 0; j < 4; j++)
        {
            l[4 + j] = light.f[9 + j];
            l[8 + j] = light.f[5 + j];
        }
        pl_transform(l + 12, light.f + 13, view, 1);
        l[15] = (float)light.u[0];
        pl_transform(l + 16, light.f + 16, view, 0);
        l[19] = light.f[19];
        for (j = 0; j < 3; j++)
            l[20 + j] = light.f[21 + j];
    }
    pc[20] = (float)lightn;
    if (!pl_compile(d))
    {
        pl_reason = 9;
        return 0;
    }
    if (GM(d, 95, GBConst)(d, 0, c->vs, PL_VC) < 0 || GM(d, 110, GBConst)(d, 0, c->ps, PL_PC) < 0)
    {
        pl_error("save constants", -1);
        pl_reason = 9;
        return 0;
    }
    c->fog = mode;
    c->active = 1;
    h = GM(d, 94, GBConst)(d, 0, vc, PL_VC);
    if (h >= 0)
        h = GM(d, 109, GBConst)(d, 0, pc, PL_PC);
    if (h >= 0)
        h = GM(d, 57, Gset)(d, 28, 0);
    if (h >= 0)
        h = GM(d, 92, Gout)(d, pl_shader[weights + two * 2]);
    if (h >= 0)
        h = GM(d, 107, Gout)(d, pl_shader[4]);
    if (h < 0)
    {
        pl_restore(d, c);
        pl_error("bind", h);
        pl_reason = 9;
        return 0;
    }
    return weights ? 2 : 1;
state:
    pl_skip_state++;
    return 0;
matrix:
    pl_reason = 7;
    pl_skip_matrix++;
    return 0;
lights:
    pl_reason = 8;
    pl_skip_light++;
    return 0;
}
