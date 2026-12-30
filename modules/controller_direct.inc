/* SDL direct owner: physical devices are independent contributors to native
   gameplay record zero. Record one is reserved and never aliases gameplay. */
#ifndef CA_NATIVE_STATE
#define CA_NATIVE_STATE ((CaState*)PSU_PAD_ACTION_STATE)
#define CA_NATIVE_WINDOW (*(HANDLE*)PSU_PAD_WINDOW)
#define CA_NATIVE_INIT() ((void(__cdecl*)(void))PSU_PAD_INIT)()
#define CA_NATIVE_UPDATE() ((void(__cdecl*)(void))PSU_PAD_UPDATE)()
#define CA_NATIVE_SHUTDOWN() ((void(__cdecl*)(void))PSU_PAD_SHUTDOWN)()
#endif
#ifndef CA_NATIVE_RUMBLE_START
#define CA_NATIVE_RUMBLE_START(slot, magnitude) ((void(__cdecl*)(u32, int))PSU_PAD_RUMBLE_START)(slot, magnitude)
#define CA_NATIVE_RUMBLE_STOP(slot) ((void(__cdecl*)(u32))PSU_PAD_RUMBLE_STOP)(slot)
#endif
#include "../core/controller_rumble.h"
#ifndef CA_DIRECT_LINKAGE
#define CA_DIRECT_LINKAGE static
#endif
#ifndef CA_DIRECT_CONFIG
#define CA_DIRECT_CONFIG ca_config
#define CA_DIRECT_PROFILES ca_profiles
#endif
typedef struct CaDevice
{
    struct CaDevice* next;
    void* pad;
    u32 id, buttons;
    int armed;
    CaConfig config;
    CaState state;
    unsigned long long last_activity;
    float move_anchor_x, move_anchor_y, camera_anchor_x, camera_anchor_y;
} CaDevice;
static CaDevice *ca_devices, *ca_motor;
/* A tick serial gives stable attachment-order ties without losing earlier
   contributors when the most recent device disappears. */
static unsigned long long ca_activity_epoch;
static CaRumble ca_lease;
static int ca_mode, ca_scanned, ca_had_pad;
static u32 ca_last_scan;
static void ca_stop_motor(void)
{
    if (ca_motor && ca_lease.id && mc_sdl.rumble)
        mc_sdl.rumble(ca_motor->pad, 0, 0, 0);
    ca_motor = 0;
    mc_zero(&ca_lease, sizeof(ca_lease));
}
CA_DIRECT_LINKAGE void __cdecl hook_input_pad_rumble_start(u32 slot, int magnitude)
{
    CaDevice *d, *candidate;
    unsigned short amplitude;
    if (ca_mode != 2)
    {
        CA_NATIVE_RUMBLE_START(slot, magnitude);
        return;
    }
    if (slot || ca_motor || !mc_sdl.rumble || !input_has_focus(CA_NATIVE_WINDOW))
        return;
    d = 0;
    for (candidate = ca_devices; candidate; candidate = candidate->next)
        if (candidate->armed > 0 && mc_sdl.connected(candidate->pad) &&
            (!d || candidate->last_activity > d->last_activity))
            d = candidate;
    if (!d)
        return;
    amplitude = ca_rumble_amplitude(magnitude, d->config.rumble_strength);
    if (amplitude && mc_sdl.rumble(d->pad, amplitude, amplitude, CA_RUMBLE_LEASE))
    {
        ca_motor = d;
        ca_lease.id = d->id;
        ca_lease.amplitude = amplitude;
        ca_lease.stamp = mc_clock();
    }
}
CA_DIRECT_LINKAGE void __cdecl hook_input_pad_rumble_stop(u32 slot)
{
    if (ca_mode != 2)
    {
        CA_NATIVE_RUMBLE_STOP(slot);
        return;
    }
    if (!slot)
        ca_stop_motor();
}
static void ca_remove(CaDevice** link)
{
    CaDevice* d = *link;
    if (ca_motor == d)
        ca_stop_motor();
    *link = d->next;
    mc_sdl.close(d->pad);
    ca_release(d);
}
static void ca_discover(void)
{
    CaDevice **link = &ca_devices, *d;
    u32 now, *ids;
    int n = 0, k;
    while (*link)
    {
        if (!mc_sdl.connected((*link)->pad))
        {
            ca_remove(link);
            ca_scanned = 0;
        }
        else
            link = &(*link)->next;
    }
    now = mc_clock();
    if (ca_scanned && now - ca_last_scan < 250)
        return;
    ca_scanned = 1;
    ca_last_scan = now;
    ids = mc_sdl.list(&n);
    if (!ids)
        return;
    for (k = 0; k < n; k++)
    {
        u32 j;
        CaIdentity identity;
        McGuid guid;
        if (!ids[k])
            continue;
        for (d = ca_devices; d && d->id != ids[k]; d = d->next)
        {
        }
        if (d)
            continue;
        /* The SDL enumeration normally contains unique IDs. Skip duplicates
           even if their first open/allocation failed. */
        for (j = 0; j < (u32)k && ids[j] != ids[k]; j++)
        {
        }
        if (j != (u32)k)
            continue;
        d = (CaDevice*)ca_allocate(sizeof(*d));
        if (!d)
            continue;
        mc_zero(d, sizeof(*d));
        d->pad = mc_sdl.open(ids[k]);
        if (!d->pad)
        {
            ca_release(d);
            continue;
        }
        /* The enumeration/open snapshot can race a device removal. Never
           publish or sample a handle already reported disconnected. */
        if (!mc_sdl.connected(d->pad))
        {
            mc_sdl.close(d->pad);
            ca_release(d);
            continue;
        }
        d->id = ids[k];
        d->config = CA_DIRECT_CONFIG;
        if (mc_sdl.device_guid)
        {
            guid = mc_sdl.device_guid(d->id);
            mc_copy(identity.guid.data, guid.data, 16);
            ca_identity_serial(&identity, mc_sdl.serial ? mc_sdl.serial(d->pad) : 0);
            ca_profile_resolve(&CA_DIRECT_PROFILES, &identity, &CA_DIRECT_CONFIG, &d->config);
        }
        for (j = 0; j < CA_ACTIONS; j++)
            if (d->config.binding[j] && d->config.binding[j] <= 26)
                d->buttons |= 1u << (d->config.binding[j] - 1);
        *link = d;
        link = &d->next;
    }
    mc_sdl.free_list(ids);
}
static float ca_vector_sq(float x, float y)
{
    return x * x + y * y;
}
/* Compare against the last meaningful vector, not the previous poll: slow
   deliberate movement must accumulate. Neutral clears the anchor, but does
   not count as new activity. */
static int ca_stick_activity(float x, float y, float* ax, float* ay)
{
    if (x == 0 && y == 0)
    {
        *ax = *ay = 0;
        return 0;
    }
    if (ca_vector_sq(x - *ax, y - *ay) <= 0.0025f)
        return 0;
    *ax = x;
    *ay = y;
    return 1;
}
static void ca_sample_device(CaDevice* d, int focus)
{
    short a[6] = {0};
    u8 b[26] = {0};
    u32 j, mask;
    int move, camera;
    if (focus)
    {
        mask = d->armed > 0 ? d->buttons : 0x03ffffffu;
        for (j = 0; j < 6; j++)
            a[j] = mc_sdl.axis(d->pad, (int)j);
        for (j = 0; mask; mask >>= 1, j++)
            if (mask & 1u)
                b[j] = mc_sdl.button(d->pad, (int)j);
    }
    ca_tick(&d->state, &d->armed, &d->config, 1, focus, ca_sources(b, a, d->config.trigger), a);
    /* Meaningful activity, not a held button or steady stick, selects the
       next vibration recipient. Small stick noise cannot steal ownership. */
    move = ca_stick_activity(d->state.move_x, d->state.move_y, &d->move_anchor_x, &d->move_anchor_y);
    camera = ca_stick_activity(d->state.camera_x, d->state.camera_y, &d->camera_anchor_x, &d->camera_anchor_y);
    if (d->state.pressed || move || camera)
        d->last_activity = ca_activity_epoch;
}
static void ca_clear_native(void)
{
    CaState* s = CA_NATIVE_STATE;
    u32 i;
    for (i = 0; i < 2; i++)
    {
        mc_zero(s + i, sizeof(*s));
        s[i].not_held = ~0u;
    }
    ca_had_pad = 0;
}
CA_DIRECT_LINKAGE void __cdecl hook_input_pad_init(void)
{
    if (ca_mode)
        return;
    if (!mc_start())
    {
        ca_mode = 1;
        CA_NATIVE_INIT();
        return;
    }
    ca_mode = 2;
    ca_clear_native();
    ca_scanned = 0;
    ca_activity_epoch = 0;
}
CA_DIRECT_LINKAGE void __cdecl hook_input_pad_update(void)
{
    CaDevice* d;
    CaState* s;
    u32 held = 0;
    int focus, present;
    float x = 0, y = 0, rx = 0, ry = 0, move = 0, camera = 0;
    if (ca_mode != 2)
    {
        CA_NATIVE_UPDATE();
        return;
    }
    s = CA_NATIVE_STATE;
    mc_sdl.update();
    focus = input_has_focus(CA_NATIVE_WINDOW);
    /* Cancel before close and never replay an active lease on a replacement. */
    if (ca_motor && (!focus || !mc_sdl.connected(ca_motor->pad)))
        ca_stop_motor();
    ca_discover();
    if (ca_motor)
    {
        u32 now = mc_clock();
        if (now - ca_lease.stamp >= CA_RUMBLE_REFRESH)
        {
            if (!mc_sdl.rumble(ca_motor->pad, ca_lease.amplitude, ca_lease.amplitude, CA_RUMBLE_LEASE))
                ca_stop_motor();
            else
                ca_lease.stamp = now;
        }
    }
    ++ca_activity_epoch;
    for (d = ca_devices; d; d = d->next)
    {
        float m, c;
        ca_sample_device(d, focus);
        held |= d->state.held;
        m = ca_vector_sq(d->state.move_x, d->state.move_y);
        c = ca_vector_sq(d->state.camera_x, d->state.camera_y);
        if (m > move)
        {
            move = m;
            x = d->state.move_x;
            y = d->state.move_y;
        }
        if (c > camera)
        {
            camera = c;
            rx = d->state.camera_x;
            ry = d->state.camera_y;
        }
    }
    present = ca_devices != 0;
    /* Exactly one publish: overlapping holds produce no spurious edges.
       Deliver one neutral present tick when the final device disappears. */
    ca_publish(s, held, x, y, rx, ry, present || ca_had_pad);
    ca_had_pad = present;
}
CA_DIRECT_LINKAGE void __cdecl hook_input_pad_shutdown(void)
{
    if (ca_mode == 1)
        CA_NATIVE_SHUTDOWN();
    else if (ca_mode == 2)
    {
        ca_stop_motor();
        while (ca_devices)
            ca_remove(&ca_devices);
        ca_clear_native();
        ca_scanned = 0;
    }
    ca_mode = 0;
}
