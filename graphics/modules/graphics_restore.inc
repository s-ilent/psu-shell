/* Temporary rendering passes must restore the original depth attachment even
 * when the first SetRenderTarget/SetDepthStencilSurface transaction fails.
 * Retry only recovery, never a failed render or a new attachment transition. */
static GHR ms_pair(void* d, void* rt, void* ds)
{
    GHR h = GM(d, 39, Gout)(d, 0);
    if (h < 0)
        return h;
    h = GM(d, 37, Gbind)(d, 0, rt);
    if (h < 0)
        return h;
    return GM(d, 39, Gout)(d, ds);
}
static u32 ms_restore_retries, ms_block_retries;
static GHR ms_restore_pair(void* d, void* rt, void* ds)
{
    GHR h = ms_pair(d, rt, ds);
    if (h >= 0)
        return h;
    if (!ms_restore_retries++)
        g_msg("temporary pass attachment restore retry");
    return ms_pair(d, rt, ds);
}
static GHR ms_restore_block(void* state)
{
    GHR h = GM(state, 5, G0)(state);
    if (h >= 0)
        return h;
    if (!ms_block_retries++)
        g_msg("temporary pass state restore retry");
    return GM(state, 5, G0)(state);
}
