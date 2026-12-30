/* Capture-only mode transaction. Every mode occupies one complete frame;
 * restore the user's mode when the final frame finishes. */
typedef struct
{
    u32 active, enabled, debug, bloom;
} GCaptureModes;
static void gcm_select(u32 step, u32* enabled, u32* debug, u32* bloom)
{
    *enabled = step != 0;
    *debug = step >= 2 ? step - 1 : 0;
    *bloom = 1; /* bypass environmental bloom in all views */
}
static void gcm_begin(GCaptureModes* c, u32* enabled, u32* debug, u32* bloom)
{
    c->active = 1;
    c->enabled = *enabled;
    c->debug = *debug;
    c->bloom = *bloom;
    gcm_select(0, enabled, debug, bloom);
}
static void gcm_end(GCaptureModes* c, u32* enabled, u32* debug, u32* bloom)
{
    if (c->active)
    {
        *enabled = c->enabled;
        *debug = c->debug;
        *bloom = c->bloom;
        c->active = 0;
    }
}
