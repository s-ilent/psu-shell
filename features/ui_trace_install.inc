/* Research-only interceptors are opt-in, independent of performance tracing.
   Keep the original inventory for diagnostic builds. Normal UI still owns the
   telop size override and the two producers of anchor_offset_known/active.
   Preflight and staging use the same selection, in the original order. */
#ifndef PSU_UI_RESEARCH_TRACE
#define PSU_UI_RESEARCH_TRACE 0
#endif
static int ui_trace_call(u32 site, u32 original, u32 replacement, int stage)
{
    return stage ? patch_call(site, replacement) : check_call(site, original);
}
static int prepare_ui_trace_sites(int stage)
{
    u32 i;
    if (!stage && (!match(g_getter, getter_sig, COUNT(getter_sig)) || !match(g_offset, offset_sig, COUNT(offset_sig))))
        return 0;
    if (PSU_UI_RESEARCH_TRACE)
        for (i = 0; i < COUNT(screen_sites); ++i)
            if (!ui_trace_call(screen_sites[i], g_getter, (u32)hook_screen, stage))
                return 0;
    for (i = 0; i < COUNT(secondary_sites); ++i)
    {
        u32 site = secondary_sites[i];
        int telop = WORLD_LABELS && site == PSU_QUEST_TITLE_SIZE_SITE;
        if ((telop || PSU_UI_RESEARCH_TRACE) &&
            !ui_trace_call(site, g_secondary, telop ? (u32)hook_telop_size : (u32)hook_secondary, stage))
            return 0;
    }
    for (i = 0; i < COUNT(offset_sites); ++i)
    {
        u32 site = offset_sites[i];
        if ((PSU_UI_RESEARCH_TRACE || site == PSU_VA_493C3B || site == PSU_VA_572B5F) &&
            !ui_trace_call(site, g_offset, (u32)hook_offset, stage))
            return 0;
    }
    if (PSU_UI_RESEARCH_TRACE)
        for (i = 0; i < COUNT(lookup_sites); ++i)
            if (!ui_trace_call(lookup_sites[i], g_lookup, (u32)hook_lookup, stage))
                return 0;
    return 1;
}
