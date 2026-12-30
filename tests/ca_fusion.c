/* Actual direct owner, mock SDL and profile resolution. */
#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
typedef uint32_t u32;
typedef uint8_t u8;
typedef void* HANDLE;
#define __cdecl
#include "../core/controller_actions.h"
typedef struct
{
    u8 data[16];
} McGuid;
typedef struct
{
    McGuid guid;
} CaIdentity;
static struct
{
    u32 before;
    CaState state[2];
    u32 after;
} native_mem;
static CaConfig ca_config, alternate;
static int ca_profiles, focused = 1, n = 4, start_ok = 1, alloc_fail, allocs, native_init, native_update,
                        native_shutdown, native_start, native_stop;
static u32 now, ids[8] = {1, 2, 3, 1}, live = 14, fail = 2, opened, updates, scans, clocks, attempts[4], closes[4],
                axis_reads[4], button_reads[4], renew[4], stop[4], last_amp[4];
static u8 buttons[4][26];
static int lose_focus, disconnect, rumble_fail, stale_open, list_fail;
static short axes[4][6];
static void mc_zero(void* p, u32 n)
{
    memset(p, 0, n);
}
static void mc_copy(void* d, const void* s, u32 n)
{
    memcpy(d, s, n);
}
static int input_has_focus(HANDLE w)
{
    return w && focused;
}
static void ca_identity_serial(CaIdentity* i, const char* s)
{
    (void)i;
    (void)s;
}
static void ca_profile_resolve(int* p, CaIdentity* i, const CaConfig* c, CaConfig* out)
{
    (void)p;
    *out = i->guid.data[0] == 3 ? alternate : *c;
}
static McGuid guid(u32 id)
{
    McGuid g = {{0}};
    g.data[0] = (u8)id;
    return g;
}
static u32 mc_clock(void)
{
    clocks++;
    return now;
}
static void update(void)
{
    updates++;
    if (lose_focus)
    {
        focused = 0;
        lose_focus = 0;
    }
    if (disconnect)
    {
        live &= ~(1u << disconnect);
        disconnect = 0;
    }
}
static u32* list(int* out)
{
    scans++;
    *out = n;
    return list_fail ? 0 : ids;
}
static void free_list(void* p)
{
    HOST_CHECK(p == ids);
}
static void* openpad(u32 id)
{
    HOST_CHECK(id && id < 4 && (live & (1u << id)) && !(opened & (1u << id)));
    attempts[id]++;
    if (fail & (1u << id))
        return 0;
    opened |= 1u << id;
    if (stale_open == (int)id)
    {
        live &= ~(1u << id);
        stale_open = 0;
    }
    return (void*)(uintptr_t)id;
}
static void closepad(void* p)
{
    u32 id = (u32)(uintptr_t)p;
    HOST_CHECK(opened & (1u << id));
    opened &= ~(1u << id);
    closes[id]++;
}
static u8 connected(void* p)
{
    return (live & (1u << (uintptr_t)p)) != 0;
}
static short axis(void* p, int i)
{
    u32 id = (u32)(uintptr_t)p;
    HOST_CHECK((opened & (1u << id)) && i >= 0 && i < 6);
    axis_reads[id]++;
    return axes[id][i];
}
static u8 button(void* p, int i)
{
    u32 id = (u32)(uintptr_t)p;
    HOST_CHECK((opened & (1u << id)) && i >= 0 && i < 26);
    button_reads[id]++;
    return buttons[id][i];
}
static u8 rumble(void* p, unsigned short a, unsigned short b, u32 duration)
{
    u32 id = (u32)(uintptr_t)p;
    HOST_CHECK((opened & (1u << id)) && a == b);
    if (a)
    {
        HOST_CHECK(duration == 250);
        renew[id]++;
        last_amp[id] = a;
    }
    else
    {
        HOST_CHECK(!duration);
        stop[id]++;
    }
    return !rumble_fail;
}
static struct
{
    McGuid (*device_guid)(u32);
    const char* (*serial)(void*);
    short (*axis)(void*, int);
    u8 (*button)(void*, int);
    u8 (*connected)(void*);
    void (*close)(void*);
    u8 (*rumble)(void*, unsigned short, unsigned short, u32);
    void (*update)(void);
    u32* (*list)(int*);
    void (*free_list)(void*);
    void* (*open)(u32);
} mc_sdl = {guid, 0, axis, button, connected, closepad, rumble, update, list, free_list, openpad};
static int mc_start(void)
{
    return start_ok;
}
static void* ca_allocate(u32 n)
{
    if (alloc_fail)
    {
        alloc_fail--;
        return 0;
    }
    allocs++;
    return malloc(n);
}
static void ca_release(void* p)
{
    HOST_CHECK(p && allocs > 0);
    allocs--;
    free(p);
}
#define CA_NATIVE_STATE native_mem.state
#define CA_NATIVE_WINDOW ((HANDLE)1)
#define CA_NATIVE_INIT() (++native_init)
#define CA_NATIVE_UPDATE() (++native_update)
#define CA_NATIVE_SHUTDOWN() (++native_shutdown)
#define CA_NATIVE_RUMBLE_START(i, m) (++native_start)
#define CA_NATIVE_RUMBLE_STOP(i) (++native_stop)
#include "../modules/controller_direct.inc"
static void secondary(void)
{
    const CaState* s = &native_mem.state[1];
    HOST_CHECK(!s->flags && !s->held && !s->pressed && !s->released && s->not_held == ~0u && !s->move_x && !s->move_y &&
           !s->camera_x && !s->camera_y);
    HOST_CHECK(native_mem.before == 0x12345678 && native_mem.after == 0x87654321);
}
static void tick(void)
{
    hook_input_pad_update();
    secondary();
}
static u32 rng = 0x389102ab;
static u32 random_word(void)
{
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return rng;
}
int main(void)
{
    CaState *s = native_mem.state, ref[4] = {{0}}, expected = {0};
    int armed[4] = {0};
    u32 i, j, k;
    ca_defaults_init(&ca_config);
    alternate = ca_config;
    alternate.binding[0] = 2;
    alternate.binding[1] = 1;
    alternate.move_dead = 5;
    alternate.rumble_strength = 20;
    alternate.invert_y = 1;
    native_mem.before = 0x12345678;
    native_mem.after = 0x87654321;
    start_ok = 0;
    hook_input_pad_init();
    hook_input_pad_update();
    hook_input_pad_rumble_start(1, 100);
    hook_input_pad_rumble_stop(1);
    hook_input_pad_shutdown();
    HOST_CHECK(native_init == 1 && native_update == 1 && native_shutdown == 1 && native_start == 1 && native_stop == 1 &&
           !allocs);
    start_ok = 1;
    hook_input_pad_init();
    buttons[3][0] = 1;
    tick();
    HOST_CHECK(opened == 12 && attempts[1] == 1 && attempts[2] == 1 && attempts[3] == 1 && allocs == 2 && s->flags &&
           !s->held);
    /* The held input on the newly attached alternate profile cannot leak. */
    buttons[2][1] = 1;
    tick();
    HOST_CHECK(s->held == 2 && s->pressed == 2);
    buttons[3][0] = 0;
    tick();
    buttons[3][0] = 1;
    tick();
    HOST_CHECK(s->held == 2 && !s->pressed && !s->released);
    buttons[2][1] = 0;
    tick();
    HOST_CHECK(s->held == 2 && !s->released);
    buttons[3][0] = 0;
    tick();
    HOST_CHECK(!s->held && s->released == 2);
    /* Entire stick vectors, not independent X/Y maxima. Camera independently selected. */
    axes[2][0] = 32767;
    axes[3][1] = 24000;
    axes[3][3] = 32767;
    tick();
    HOST_CHECK(s->move_x == 1 && !s->move_y && !s->camera_x && s->camera_y == -1);
    memset(axes, 0, sizeof(axes));
    tick();
    /* Most recently used device gets rumble; lease stays there until stopped. */
    buttons[3][0] = 1;
    tick();
    hook_input_pad_rumble_start(1, 10000);
    HOST_CHECK(!ca_motor);
    hook_input_pad_rumble_start(0, 10000);
    HOST_CHECK(renew[3] == 1 && last_amp[3] == 13107);
    buttons[2][2] = 1;
    tick();
    hook_input_pad_rumble_start(0, 5000);
    HOST_CHECK(!renew[2]);
    now += 100;
    tick();
    HOST_CHECK(renew[3] == 2);
    hook_input_pad_rumble_stop(0);
    HOST_CHECK(stop[3] == 1);
    hook_input_pad_rumble_start(0, 5000);
    HOST_CHECK(renew[2] == 1 && last_amp[2] == 32768);
    /* Pending SDL disconnect: no renewal on old handle, other held action survives. */
    buttons[2][1] = 1;
    tick();
    now += 100;
    disconnect = 2;
    n = 3;
    ids[0] = 1;
    ids[1] = 3;
    ids[2] = 1;
    fail = 0;
    alloc_fail = 1;
    tick();
    HOST_CHECK(opened == 8 && allocs == 1 && closes[2] == 1 && stop[2] == 1 && renew[2] == 1 && s->held == 2 &&
           s->released == 4 && !s->pressed && !ca_motor);
    now += 249;
    tick();
    HOST_CHECK(opened == 8);
    now++;
    tick();
    HOST_CHECK(opened == 10 && allocs == 2 && attempts[1] == 2);
    /* A third mapped controller can join; all contributors retain their profiles. */
    live |= 4;
    n = 3;
    ids[0] = 2;
    ids[1] = 1;
    ids[2] = 3;
    buttons[2][1] = buttons[2][2] = 0;
    now += 250;
    tick();
    HOST_CHECK(opened == 14 && allocs == 3);
    buttons[3][0] = 0;
    tick();
    memset(ref, 0, sizeof(ref));
    memset(armed, 0, sizeof(armed));
    for (i = 1; i <= 3; i++)
        armed[i] = 1;
    expected = *s;
    /* Armed neutral contributors retain the D15 polling fast path. */
    {
        u32 bc[4], ac[4], prior_scans = scans;
        memcpy(bc, button_reads, sizeof(bc));
        memcpy(ac, axis_reads, sizeof(ac));
        for (k = 0; k < 100; k++)
            tick();
        for (i = 1; i <= 3; i++)
        {
            HOST_CHECK(button_reads[i] - bc[i] == 1400);
            HOST_CHECK(axis_reads[i] - ac[i] == 600);
        }
        HOST_CHECK(scans == prior_scans && allocs == 3);
        focused = 0;
        memcpy(bc, button_reads, sizeof(bc));
        memcpy(ac, axis_reads, sizeof(ac));
        tick();
        HOST_CHECK(!memcmp(bc, button_reads, sizeof(bc)) && !memcmp(ac, axis_reads, sizeof(ac)));
        focused = 1;
        tick();
        for (i = 1; i <= 3; i++)
            HOST_CHECK(button_reads[i] - bc[i] == 26 && axis_reads[i] - ac[i] == 6);
    }
    /* Independent full-read reference for 10,000 randomized fused ticks. */
    for (k = 0; k < 10000; k++)
    {
        u32 held = 0;
        float x = 0, y = 0, rx = 0, ry = 0, m = 0, c = 0;
        static const u32 order[] = {3, 1, 2};
        focused = k % 17 != 0;
        now++;
        for (i = 1; i <= 3; i++)
        {
            const CaConfig* cfg = i == 3 ? &alternate : &ca_config;
            for (j = 0; j < 26; j++)
                buttons[i][j] = (k % 7) ? random_word() & 1 : 0;
            for (j = 0; j < 6; j++)
                axes[i][j] = (k % 7) ? (short)random_word() : 0;
            ca_tick(ref + i, armed + i, cfg, 1, focused, ca_sources(buttons[i], axes[i], cfg->trigger), axes[i]);
        }
        for (i = 0; i < 3; i++)
        {
            CaState* t = ref + order[i];
            float mm = t->move_x * t->move_x + t->move_y * t->move_y,
                  cc = t->camera_x * t->camera_x + t->camera_y * t->camera_y;
            held |= t->held;
            if (mm > m)
            {
                m = mm;
                x = t->move_x;
                y = t->move_y;
            }
            if (cc > c)
            {
                c = cc;
                rx = t->camera_x;
                ry = t->camera_y;
            }
        }
        ca_publish(&expected, held, x, y, rx, ry, 1);
        tick();
        HOST_CHECK(!memcmp(&expected, s, sizeof(expected)));
    }
    focused = 1;
    memset(buttons, 0, sizeof(buttons));
    memset(axes, 0, sizeof(axes));
    tick();
    buttons[1][1] = 1;
    tick();
    hook_input_pad_rumble_start(0, 10000);
    HOST_CHECK(ca_motor && ca_motor->id == 1);
    now += 100;
    lose_focus = 1;
    tick();
    HOST_CHECK(!ca_motor && !s->held && s->released == 2 && stop[1] == 1);
    focused = 1;
    tick();
    HOST_CHECK(!s->held);
    buttons[1][1] = 0;
    tick();
    buttons[1][1] = 1;
    tick();
    HOST_CHECK(s->held == 2);
    hook_input_pad_rumble_start(0, 10000);
    now += 100;
    rumble_fail = 1;
    tick();
    HOST_CHECK(!ca_motor);
    rumble_fail = 0;
    live = 0;
    n = 0;
    tick();
    HOST_CHECK(!opened && !allocs && s->flags && s->released == 2);
    tick();
    HOST_CHECK(!s->flags && !s->released);
    hook_input_pad_shutdown();
    secondary();
    HOST_CHECK(!allocs && !opened);
    live = 2;
    n = 1;
    ids[0] = 1;
    buttons[1][1] = 0;
    now = 0xfffffff0u;
    hook_input_pad_init();
    tick();
    HOST_CHECK(opened == 2);
    i = scans;
    now += 249;
    tick();
    HOST_CHECK(scans == i);
    now++;
    tick();
    HOST_CHECK(scans == i + 1);
    hook_input_pad_shutdown();
    HOST_CHECK(!allocs && !opened);
    secondary();
    /* Most recent surviving contributor, not simply first attached. */
    live = 14;
    n = 3;
    ids[0] = 1;
    ids[1] = 2;
    ids[2] = 3;
    memset(buttons, 0, sizeof(buttons));
    memset(axes, 0, sizeof(axes));
    hook_input_pad_init();
    tick();
    buttons[1][1] = 1;
    tick();
    buttons[2][1] = 1;
    tick();
    buttons[3][0] = 1;
    tick();
    hook_input_pad_rumble_start(0, 10000);
    HOST_CHECK(ca_motor && ca_motor->id == 3);
    hook_input_pad_rumble_stop(0);
    live = 6;
    n = 2;
    tick();
    hook_input_pad_rumble_start(0, 10000);
    HOST_CHECK(ca_motor && ca_motor->id == 2);
    hook_input_pad_rumble_stop(0);
    /* Slow calibrated movement accumulates across many sub-threshold samples. */
    for (i = 8192; i <= 11400; i += 100)
    {
        axes[1][0] = (short)i;
        tick();
    }
    hook_input_pad_rumble_start(0, 10000);
    HOST_CHECK(ca_motor && ca_motor->id == 1);
    buttons[2][2] = 1;
    tick();
    HOST_CHECK(ca_motor->id == 1);
    hook_input_pad_rumble_stop(0);
    hook_input_pad_rumble_start(0, 10000);
    HOST_CHECK(ca_motor && ca_motor->id == 2);
    hook_input_pad_rumble_stop(0);
    /* Release does not steal the next effect, nor does tiny jitter. */
    axes[1][0] = 0;
    buttons[1][1] = 0;
    tick();
    axes[1][0] = 8400;
    tick();
    hook_input_pad_rumble_start(0, 10000);
    HOST_CHECK(ca_motor && ca_motor->id == 2);
    hook_input_pad_rumble_stop(0);
    /* Equal-time activity: first attached wins, but retain the other rank. */
    buttons[1][2] = 1;
    buttons[2][3] = 1;
    tick();
    hook_input_pad_rumble_start(0, 10000);
    HOST_CHECK(ca_motor && ca_motor->id == 1);
    hook_input_pad_rumble_stop(0);
    live = 4;
    n = 1;
    ids[0] = 2;
    tick();
    hook_input_pad_rumble_start(0, 10000);
    HOST_CHECK(ca_motor && ca_motor->id == 2);
    hook_input_pad_rumble_stop(0);
    hook_input_pad_shutdown();
    HOST_CHECK(!allocs && !opened);
    secondary();
    /* SDL may return a handle whose device disconnected during open.
       Reject it before sampling, even when its ID remains in the snapshot. */
    live = 2;
    n = 2;
    ids[0] = ids[1] = 1;
    memset(buttons, 0, sizeof(buttons));
    memset(axes, 0, sizeof(axes));
    stale_open = 1;
    hook_input_pad_init();
    {
        u32 a = axis_reads[1], b = button_reads[1], c = closes[1], o = attempts[1];
        tick();
        HOST_CHECK(!ca_devices && !opened && !allocs && !s->flags && closes[1] == c + 1 && attempts[1] == o + 1);
        HOST_CHECK(axis_reads[1] == a && button_reads[1] == b);
        live = 2;
        now += 249;
        tick();
        HOST_CHECK(!opened && attempts[1] == o + 1);
        buttons[1][1] = 1;
        now++;
        tick();
        HOST_CHECK(opened == 2 && s->flags && !s->held && !ca_devices->armed);
        buttons[1][1] = 0;
        tick();
        HOST_CHECK(ca_devices->armed);
        buttons[1][1] = 1;
        tick();
        HOST_CHECK(s->held == 2);
    }
    /* Failed enumeration must not disrupt a connected contributor. */
    list_fail = 1;
    now += 250;
    tick();
    HOST_CHECK(opened == 2 && allocs == 1 && s->held == 2 && !s->pressed && !s->released);
    buttons[1][1] = 0;
    tick();
    HOST_CHECK(!s->held && s->released == 2);
    live = 0;
    tick();
    HOST_CHECK(!opened && !allocs && s->flags);
    tick();
    HOST_CHECK(!s->flags);
    list_fail = 0;
    hook_input_pad_shutdown();
    secondary();
    puts("Discovery: stale opened handle, no phantom presence, retry throttle, neutral rearm and list failure PASS");
    puts("Rumble recency: surviving history, slow stick motion, stable ties, jitter and active lease ownership PASS");
    puts("Fusion: 10000 full-read reference ticks, overlapping actions, coherent vectors, three devices, neutral "
         "hotplug, allocation/open failures, profile/rumble/focus, fallback and wrap PASS");
}
