#include <stdint.h>
#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
typedef uint32_t u32;
typedef uint8_t u8;
typedef void* HANDLE;
#define WIN
#define __cdecl
#define COUNT(x) (sizeof(x) / sizeof(*(x)))
typedef int (*InputEnumCallback)(const void*, void*);
static int focused = 1;
static int input_has_focus(HANDLE w)
{
    return w && focused;
}
static u32 GetModuleFileNameW(HANDLE m, unsigned short* p, u32 n)
{
    return 0;
}
static HANDLE LoadLibraryW(const unsigned short* p)
{
    return 0;
}
static void* GetProcAddress(HANDLE h, const char* n)
{
    return 0;
}
static HANDLE GetModuleHandleA(const char* n)
{
    return 0;
}
static int FreeLibrary(HANDLE h)
{
    return 1;
}
static void* ca_allocate(u32 n)
{
    return malloc(n);
}
static void ca_release(void* p)
{
    free(p);
}
#include "../modules/modern_controller.inc"
#include "../core/controller_actions.h"
#include "../core/controller_profiles.h"
static CaConfig ca_config;
static CaProfiles ca_profiles;
static struct
{
    u32 before;
    CaState state[2];
    u32 after;
} native_mem;
static int init_calls, update_calls, shutdown_calls, updates, opens, closes;
static void native_init(void)
{
    init_calls++;
}
static void native_update(void)
{
    update_calls++;
}
static void native_shutdown(void)
{
    shutdown_calls++;
}
#define CA_NATIVE_STATE (native_mem.state)
#define CA_NATIVE_WINDOW ((HANDLE)1)
#define CA_NATIVE_INIT() native_init()
#define CA_NATIVE_UPDATE() native_update()
#define CA_NATIVE_SHUTDOWN() native_shutdown()
static int native_starts, native_stops;
static void native_start(u32 i, int m)
{
    HOST_CHECK(i == 1 && m == 5000);
    native_starts++;
}
static void native_stop(u32 i)
{
    HOST_CHECK(i == 1);
    native_stops++;
}
#define CA_NATIVE_RUMBLE_START(i, m) native_start(i, m)
#define CA_NATIVE_RUMBLE_STOP(i) native_stop(i)
#include "../modules/controller_direct.inc"
static u32 now, ids[2] = {11, 22};
static int count = 2, live[2] = {1, 1};
static u8 buttons[2][26];
static short axes[2][6];
static int index_of(void* p)
{
    return (uintptr_t)p == 22 ? 1 : 0;
}
static u32 clockfn(void)
{
    return now;
}
static void update(void)
{
    updates++;
}
static u32* list(int* n)
{
    *n = count;
    return ids;
}
static void nofree(void* p)
{
    (void)p;
}
static void* openpad(u32 id)
{
    opens++;
    return (void*)(uintptr_t)id;
}
static void closepad(void* p)
{
    (void)p;
    closes++;
}
static u8 connected(void* p)
{
    return live[index_of(p)] != 0;
}
static short axis(void* p, int i)
{
    return axes[index_of(p)][i];
}
static u8 button(void* p, int i)
{
    return buttons[index_of(p)][i];
}
static int rumble_calls, rumble_fail;
static unsigned short last_amplitude;
static u32 last_duration, last_id;
static u8 rumble(void* p, unsigned short lo, unsigned short hi, u32 duration)
{
    HOST_CHECK(lo == hi);
    rumble_calls++;
    last_id = (u32)(uintptr_t)p;
    last_amplitude = lo;
    last_duration = duration;
    return !rumble_fail;
}
static McGuid mock_guid(u32 id)
{
    McGuid g = {{0}};
    g.data[0] = id == 22 ? 2 : id == 44 ? 3 : 1;
    return g;
}
static void* alloc_profile(u32 n)
{
    return malloc(n);
}
static void free_profile(void* p)
{
    free(p);
}
static const char* mock_serial(void* p)
{
    return (uintptr_t)p == 22 ? "B" : "A";
}
int main(void)
{
    CaState* s = native_mem.state;
    CaDevice* d;
    ca_defaults_init(&ca_config);
    native_mem.before = 0x12345678;
    native_mem.after = 0x87654321;
    hook_input_pad_init();
    HOST_CHECK(ca_mode == 1 && init_calls == 1);
    hook_input_pad_rumble_start(1, 5000);
    hook_input_pad_rumble_stop(1);
    HOST_CHECK(native_starts == 1 && native_stops == 1);
    hook_input_pad_update();
    hook_input_pad_shutdown();
    HOST_CHECK(update_calls == 1 && shutdown_calls == 1 && !ca_mode);
    mc_sdl.tried = mc_sdl.ready = 1;
    mc_sdl.update = update;
    mc_sdl.list = list;
    mc_sdl.free_list = nofree;
    mc_sdl.open = openpad;
    mc_sdl.close = closepad;
    mc_sdl.connected = connected;
    mc_sdl.axis = axis;
    mc_sdl.button = button;
    mc_clock = clockfn;
    mc_sdl.rumble = rumble;
    const char* ini =
        "[Controller.01000000000000000000000000000000]\nCancel=2\nConfirm=1\nMoveDeadZone=5\nRumbleStrength=20\n["
        "Controller.01000000000000000000000000000000.serial.41]\nRumbleStrength=10\n";
    HOST_CHECK(ca_profiles_parse(ini, strlen(ini), &ca_config, &ca_profiles, alloc_profile, free_profile));
    mc_sdl.device_guid = mock_guid;
    mc_sdl.serial = mock_serial;
    hook_input_pad_init();
    hook_input_pad_update();
    HOST_CHECK(ca_devices && ca_devices->next && !ca_devices->next->next && opens == 2 && updates == 1 && s[0].flags &&
           !s[1].flags);
    HOST_CHECK(ca_devices->config.rumble_strength == 10 && ca_devices->next->config.rumble_strength == 100);
    buttons[0][0] = buttons[1][0] = 1;
    axes[0][0] = axes[1][0] = 4000;
    hook_input_pad_update();
    HOST_CHECK(s[0].held == 3 && s[0].move_x > 0 && !s[1].held);
    hook_input_pad_rumble_start(0, 10000);
    HOST_CHECK(last_amplitude == 6554 && last_id == 11);
    hook_input_pad_rumble_stop(0);
    buttons[1][0] = 0;
    hook_input_pad_update();
    buttons[1][1] = 1;
    hook_input_pad_update();
    HOST_CHECK(s[0].held == 2 && !s[0].pressed);
    hook_input_pad_rumble_start(0, 10000);
    HOST_CHECK(last_id == 22 && last_amplitude == 65535);
    hook_input_pad_rumble_stop(0);
    live[0] = 0;
    ids[0] = 22;
    count = 1;
    hook_input_pad_update();
    HOST_CHECK(ca_devices->id == 22 && !ca_devices->next && s[0].held == 2 && !s[0].released);
    live[0] = 1;
    ids[0] = 33;
    ids[1] = 22;
    count = 2;
    now += 250;
    buttons[0][0] = 0;
    axes[0][0] = 0;
    hook_input_pad_update();
    d = ca_devices->next;
    HOST_CHECK(d && d->id == 33 && d->config.rumble_strength == 10);
    live[0] = 0;
    ids[0] = 22;
    count = 1;
    hook_input_pad_update();
    mc_sdl.serial = 0;
    live[0] = 1;
    ids[0] = 11;
    ids[1] = 22;
    count = 2;
    now += 250;
    hook_input_pad_update();
    HOST_CHECK(ca_devices->next->config.rumble_strength == 20);
    live[0] = 0;
    ids[0] = 22;
    count = 1;
    hook_input_pad_update();
    live[0] = 1;
    ids[0] = 44;
    ids[1] = 22;
    count = 2;
    now += 250;
    hook_input_pad_update();
    HOST_CHECK(ca_devices->next->config.rumble_strength == 100);
    hook_input_pad_shutdown();
    ca_profiles_free(&ca_profiles, free_profile);
    HOST_CHECK(!ca_devices && !ca_motor && !s[0].flags && !s[1].flags && opens == closes &&
           native_mem.before == 0x12345678 && native_mem.after == 0x87654321);
    puts("Native fallback, real profile parser, fused action overlap, serial/GUID inheritance, new-ID reconnect and "
         "rumble routing PASS");
}
