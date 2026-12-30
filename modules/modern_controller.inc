/* SDL3 controller backend for the existing AOTI joystick enum/create adapters.
   Native keyboard, mouse, factory and action mappings remain owned by PSU.
   Main input thread only. Two persistent logical slots permit late attach. */
#define MC_CDECL __cdecl
typedef struct
{
    u8 data[16];
} McGuid;
static HANDLE mc_module;
static struct
{
    HANDLE dll;
    int tried, ready, mapping_status;
    u8(MC_CDECL* init)(u32);
    void(MC_CDECL* update)(void);
    void(MC_CDECL* events)(u8), (MC_CDECL * joystick_events)(u8);
    u32*(MC_CDECL* list)(int*);
    void(MC_CDECL* free_list)(void*);
    void*(MC_CDECL* open)(u32);
    void(MC_CDECL* close)(void*);
    u8(MC_CDECL* connected)(void*);
    short(MC_CDECL* axis)(void*, int);
    u8(MC_CDECL* button)(void*, int);
    u8(MC_CDECL* hint)(const char*, const char*);
    u8(MC_CDECL* rumble)(void*, unsigned short, unsigned short, u32);
    McGuid(MC_CDECL* device_guid)(u32);
    const char*(MC_CDECL* serial)(void*);
} mc_sdl;
static u32(WIN* mc_clock)(void);
/* User-created SDL mapping database, next to the plugin and settings app.
   Optional APIs are resolved only at initialization; absence does not disable built-ins. */
static int mc_load_mappings(HANDLE kernel, unsigned short* path, u32 prefix, u32 capacity)
{
    static const unsigned short suffix[] = {'p', 's', 'u', '-', 'c', 'o', 'n', 't', 'r', 'o', 'l', 'l', 'e', 'r',
                                            '-', 'm', 'a', 'p', 'p', 'i', 'n', 'g', 's', '.', 't', 'x', 't', 0};
    typedef u32(WIN * Attr)(const unsigned short*);
    typedef int(WIN * Utf8)(u32, u32, const unsigned short*, int, char*, int, const char*, int*);
    Attr attr = (Attr)GetProcAddress(kernel, "GetFileAttributesW");
    Utf8 convert = (Utf8)GetProcAddress(kernel, "WideCharToMultiByte");
    int(MC_CDECL * add)(const char*) = (void*)GetProcAddress(mc_sdl.dll, "SDL_AddGamepadMappingsFromFile");
    char* utf8;
    u32 i;
    int result;
    if (!attr || prefix + COUNT(suffix) > capacity)
        return -1;
    for (i = 0; i < COUNT(suffix); i++)
        path[prefix + i] = suffix[i];
    if (attr(path) == 0xffffffffu)
        return 0; /* missing/unreadable: leave SDL built-ins intact */
    if (!convert || !add)
        return -1;
    utf8 = (char*)ca_allocate(4096);
    if (!utf8)
        return -1;
    if (!convert(65001u, 0x80u, path, -1, utf8, 4096, 0, 0))
    {
        ca_release(utf8);
        return -1;
    }
    result = add(utf8);
    ca_release(utf8);
    return result < 0 ? -1 : result;
}
/* One startup record, never a per-poll log. Standalone host/ABI tests can
   supply a mock reporter and Win32 error accessor. */
#ifndef MC_START_REPORT
#define MC_START_REPORT(backend, reason, code) ((void)0)
#endif
#ifndef MC_WIN32_ERROR
#define MC_WIN32_ERROR() 0u
#endif
static int mc_start_failure(const char* reason, u32 code)
{
    MC_START_REPORT("native DirectInput", reason, code);
    if (mc_sdl.dll)
    {
        FreeLibrary(mc_sdl.dll);
        mc_sdl.dll = 0;
    }
    return 0;
}
static int mc_start(void)
{
    static const unsigned short suffix[] = {'S', 'D', 'L', '3', '.', 'd', 'l', 'l', 0};
    unsigned short path[1024];
    u32 n, i;
    HANDLE kernel;
    if (mc_sdl.tried)
        return mc_sdl.ready;
    mc_sdl.tried = 1;
    if (!mc_module)
        return mc_start_failure("missing proxy handle", 0);
    n = GetModuleFileNameW(mc_module, path, COUNT(path));
    if (!n || n >= COUNT(path))
        return mc_start_failure("proxy path unavailable", MC_WIN32_ERROR());
    while (n && path[n - 1] != '\\' && path[n - 1] != '/')
        n--;
    if (!n || n + COUNT(suffix) > COUNT(path))
        return mc_start_failure("invalid proxy directory", 0);
    for (i = 0; i < COUNT(suffix); i++)
        path[n + i] = suffix[i];
    mc_sdl.dll = LoadLibraryW(path);
    if (!mc_sdl.dll)
        return mc_start_failure("SDL3.dll load failed", MC_WIN32_ERROR());
#define MC_SYM(field, name)                                                                                            \
    mc_sdl.field = (void*)GetProcAddress(mc_sdl.dll, name);                                                            \
    if (!mc_sdl.field)                                                                                                 \
    return mc_start_failure("missing export " name, MC_WIN32_ERROR())
    MC_SYM(init, "SDL_InitSubSystem");
    MC_SYM(update, "SDL_UpdateGamepads");
    MC_SYM(events, "SDL_SetGamepadEventsEnabled");
    MC_SYM(joystick_events, "SDL_SetJoystickEventsEnabled");
    MC_SYM(list, "SDL_GetGamepads");
    MC_SYM(free_list, "SDL_free");
    MC_SYM(open, "SDL_OpenGamepad");
    MC_SYM(close, "SDL_CloseGamepad");
    MC_SYM(connected, "SDL_GamepadConnected");
    MC_SYM(axis, "SDL_GetGamepadAxis");
    MC_SYM(button, "SDL_GetGamepadButton");
    MC_SYM(hint, "SDL_SetHint");
#undef MC_SYM
    mc_sdl.rumble = (void*)GetProcAddress(mc_sdl.dll, "SDL_RumbleGamepad");             /* optional */
    mc_sdl.device_guid = (void*)GetProcAddress(mc_sdl.dll, "SDL_GetJoystickGUIDForID"); /* optional */
    mc_sdl.serial = (void*)GetProcAddress(mc_sdl.dll, "SDL_GetGamepadSerial");          /* optional */
    kernel = GetModuleHandleA("kernel32.dll");
    if (kernel)
        mc_clock = (void*)GetProcAddress(kernel, "GetTickCount");
    if (!mc_clock)
        return mc_start_failure("GetTickCount unavailable", MC_WIN32_ERROR());
    /* SDL need not track a video window: gate foreground ourselves. */
    mc_sdl.hint("SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS", "1");
    if (!mc_sdl.init(0x2000u))
        return mc_start_failure("SDL_InitSubSystem failed", 0);
    mc_sdl.events(0);
    mc_sdl.joystick_events(0);
    mc_sdl.mapping_status = mc_load_mappings(kernel, path, n, COUNT(path));
    mc_sdl.ready = 1;
    MC_START_REPORT("SDL3 direct", "ready", 0);
    return 1;
}
static void mc_zero(void* p, u32 n)
{
    volatile u8* b = p;
    while (n--)
        *b++ = 0;
}
static void mc_copy(void* d, const void* s, u32 n)
{
    volatile u8* b = d;
    const u8* a = s;
    while (n--)
        *b++ = *a++;
}
