/* A failing receiver shader must not prevent other materials from receiving
 * AO. Called after applying the retained packet state, before changing it. */
static u32 rp_lit_fault;
static void* rp_select_shader(void* d, u32 kind, int scene_available)
{
    if (kind == RP_LIT)
    {
        if (rp_lit_fault)
            return 0;
        if (!rp_live_shader && !rp_compile(d, &rp_live_shader, 1))
        {
            ms_release(&rp_live_shader);
            rp_lit_fault = 1;
            g_msg("ordinary material AO shader unavailable");
            return 0;
        }
        return rp_live_shader;
    }
    if (kind == RP_CHARACTER)
        return md_replay_current(d) && md_lit_ao_compile(d) ? md_lit_ao_shader : 0;
    if (rp_native_material(kind))
        return ns_ao_shader(d, kind);
    if (rp_world_colour(kind))
    {
        void* shader = 0;
        if (!rp_world_needs_scene(kind) || scene_available)
            shader = wa_shader(d, kind);
        if (!shader)
            wa_skips++;
        return shader;
    }
    return 0;
}
