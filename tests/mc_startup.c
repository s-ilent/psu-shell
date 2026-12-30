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
static int scenario, loads, reports, frees, events, init_calls;
static const char *backend, *reason;
static u32 error_code;
static void report(const char* b, const char* r, u32 e)
{
    reports++;
    backend = b;
    reason = r;
    error_code = e;
}
#define MC_START_REPORT(b, r, e) report(b, r, e)
#define MC_WIN32_ERROR() 126u
static int input_has_focus(HANDLE w)
{
    return 1;
}
static u32 GetModuleFileNameW(HANDLE m, unsigned short* p, u32 n)
{
    static const unsigned short path[] = {'C', ':', '\\', 0x65e5, '\\', 'd', 'i', 'n', 'p',
                                          'u', 't', '8',  '.',    'd',  'l', 'l', 0};
    if (scenario == 1)
        return 0;
    HOST_CHECK(n >= COUNT(path));
    memcpy(p, path, sizeof(path));
    return COUNT(path) - 1;
}
static HANDLE LoadLibraryW(const unsigned short* p)
{
    static const unsigned short path[] = {'C', ':', '\\', 0x65e5, '\\', 'S', 'D', 'L', '3', '.', 'd', 'l', 'l', 0};
    HOST_CHECK(!memcmp(p, path, sizeof(path)));
    loads++;
    return scenario == 2 ? 0 : (HANDLE)2;
}
static HANDLE GetModuleHandleA(const char* n)
{
    return (HANDLE)3;
}
static int FreeLibrary(HANDLE h)
{
    HOST_CHECK(h == (HANDLE)2);
    frees++;
    return 1;
}
static u8 init(u32 flags)
{
    HOST_CHECK(flags == 0x2000);
    init_calls++;
    return scenario != 5;
}
static u8 hint(const char* k, const char* v)
{
    HOST_CHECK(!strcmp(k, "SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS") && !strcmp(v, "1"));
    return 1;
}
static void event(u8 enabled)
{
    HOST_CHECK(!enabled);
    events++;
}
static u32 clock_mock(void)
{
    return 0;
}
static void unused(void)
{
}
static void* GetProcAddress(HANDLE h, const char* n)
{
    if (!strcmp(n, "GetTickCount"))
        return scenario == 4 ? 0 : clock_mock;
    if (!strcmp(n, "SDL_InitSubSystem"))
        return init;
    if (!strcmp(n, "SDL_SetHint"))
        return hint;
    if (!strcmp(n, "SDL_SetGamepadEventsEnabled") || !strcmp(n, "SDL_SetJoystickEventsEnabled"))
        return event;
    if (!strcmp(n, "SDL_GetGamepadButton") && scenario == 3)
        return 0;
    /* Optional mapping APIs are absent; unrelated required exports not called here. */
    if (!strcmp(n, "GetFileAttributesW") || !strcmp(n, "WideCharToMultiByte") ||
        !strcmp(n, "SDL_AddGamepadMappingsFromFile"))
        return 0;
    return unused;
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
int main(void)
{
    static const char* reasons[] = {"ready",
                                    "proxy path unavailable",
                                    "SDL3.dll load failed",
                                    "missing export SDL_GetGamepadButton",
                                    "GetTickCount unavailable",
                                    "SDL_InitSubSystem failed",
                                    "missing proxy handle"};
    for (scenario = 0; scenario < 7; scenario++)
    {
        memset(&mc_sdl, 0, sizeof(mc_sdl));
        mc_clock = 0;
        mc_module = scenario == 6 ? 0 : (HANDLE)1;
        loads = reports = frees = events = init_calls = 0;
        HOST_CHECK(mc_start() == (scenario == 0));
        HOST_CHECK(reports == 1 && !strcmp(reason, reasons[scenario]));
        HOST_CHECK(!strcmp(backend, scenario ? "native DirectInput" : "SDL3 direct"));
        HOST_CHECK(error_code == (scenario >= 1 && scenario <= 4 ? 126u : 0u));
        HOST_CHECK(loads == (scenario >= 2 && scenario <= 5 || scenario == 0));
        HOST_CHECK(frees == (scenario >= 3 && scenario <= 5));
        HOST_CHECK(init_calls == (scenario == 0 || scenario == 5));
        HOST_CHECK(events == (scenario == 0 ? 2 : 0));
        HOST_CHECK(mc_start() == (scenario == 0) && reports == 1);
    }
    puts("Root SDL3 path (Unicode), success, six failures, cleanup and one diagnostic per init PASS");
}
