/* Independent x86 controller owner. Only this production translation unit
   owns SDL transport, physical devices, fused actions and vibration leases. */
#include "../profiles/selected.h"
#include "win32_abi.inc"
#include "controller_direct.h"
#include "../core/controller_actions.h"
#include "../core/controller_profiles.h"

#define COUNT(x) (sizeof(x) / sizeof((x)[0]))
static const CaConfig* controller_config;
static const CaProfiles* controller_profiles;
static int (*input_has_focus)(HANDLE);
static void (*controller_report)(const char*, const char*, u32);

static void* ca_allocate(u32 n)
{
    return HeapAlloc(GetProcessHeap(), 0, n);
}
static void ca_release(void* p)
{
    HeapFree(GetProcessHeap(), 0, p);
}

#define MC_START_REPORT(b, r, e) controller_report(b, r, e)
#define MC_WIN32_ERROR() GetLastError()
#include "modern_controller.inc"
#undef MC_WIN32_ERROR
#undef MC_START_REPORT

void controller_bind(void* module, const CaConfig* config, const CaProfiles* profiles,
                     int (*focus)(void*), void (*report)(const char*, const char*, unsigned long))
{
    mc_module = module;
    controller_config = config;
    controller_profiles = profiles;
    input_has_focus = focus;
    controller_report = report;
}

/* Reuse the same implementation in existing focused mock fixtures without
   giving production callers access to any private controller state. */
#define CA_DIRECT_LINKAGE
#define CA_DIRECT_CONFIG (*controller_config)
#define CA_DIRECT_PROFILES (*controller_profiles)
#include "controller_direct.inc"
