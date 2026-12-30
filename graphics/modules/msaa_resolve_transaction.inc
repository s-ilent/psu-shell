/* EndScene/StretchRect/BeginScene form one transaction. Never repeat a
 * failed EndScene; only retry a copy before restarting, or scene recovery
 * after a successful EndScene. A lost restart blocks further in-scene copies. */
static GHR ms_resolve_transaction(void* d, void* src, void* dst, int in_scene)
{
    GHR h, b;
    if (in_scene)
    {
        if (ms_scene_lost)
            return ms_last_error;
        h = GM(d, 42, G0)(d);
        if (h < 0)
        {
            ms_last_error = h;
            ms_error("EndScene before resolve", h);
            return h;
        }
    }
    h = GM(d, 34, Gstretch)(d, src, 0, dst, 0, 0);
    if (h < 0)
    {
        ms_copy_retries++;
        h = GM(d, 34, Gstretch)(d, src, 0, dst, 0, 0);
    }
    if (in_scene)
    {
        b = GM(d, 41, G0)(d);
        if (b < 0)
        {
            ms_restart_retries++;
            b = GM(d, 41, G0)(d);
        }
        if (b < 0)
        {
            ms_scene_lost = 1;
            ms_last_error = b;
            ms_error("BeginScene after resolve", b);
            return b;
        }
    }
    if (h < 0)
    {
        ms_last_error = h;
        ms_error("StretchRect", h);
        return h;
    }
    ms_resolves++;
    return 0;
}
