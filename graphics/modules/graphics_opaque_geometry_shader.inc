/* Live opaque geometry variants have no material texture dependencies.
 * Cache independently; failure falls back to the original geometry PS. */
static void* rp_opaque_shader[3];
static u32 rp_opaque_faults;
static void rp_opaque_free(void)
{
    for (u32 i = 0; i < 3; i++)
        ms_release(&rp_opaque_shader[i]);
    rp_opaque_faults = 0;
}
static void* rp_batch_opaque_shader(void* d, u32 family)
{
    static const char* names[] = {"LitOpaqueGeometryPS", "EnvironmentOpaqueGeometryPS", "NativeOpaqueGeometryPS"};
    void *blob = 0, *err = 0;
    GBCompile compile;
    GHR h = -1;
    if (family >= 3 || (rp_opaque_faults & (1u << family)))
        return 0;
    if (rp_opaque_shader[family])
        return rp_opaque_shader[family];
    compile = gb_get_compiler();
    if (compile)
    {
        h = compile(family == 1 ? de_source : pl_ps_source,
                    family == 1 ? sizeof(de_source) - 1 : sizeof(pl_ps_source) - 1, names[family], 0, 0, names[family],
                    "ps_3_0", 0, 0, &blob, &err);
        if (h >= 0 && blob)
            h = GM(d, 106, Gshader)(d, GM(blob, 3, GBPointer)(blob), &rp_opaque_shader[family]);
    }
    if (h < 0 || !rp_opaque_shader[family])
    {
        gp_compiler_diagnostic(err, "opaque geometry compiler: ");
        ms_release(&rp_opaque_shader[family]);
        rp_opaque_faults |= 1u << family;
        g_msg("opaque geometry variant unavailable; original geometry shader retained");
    }
    ms_release(&blob);
    ms_release(&err);
    return rp_opaque_shader[family];
}
