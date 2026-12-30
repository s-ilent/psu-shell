/* Independently compiled caller of the production controller boundary.
   No private SDL/device state and no copied native address constants. */
#include "../modules/win32_abi.inc"
#include "../core/controller_actions.h"
#include "../core/controller_profiles.h"
#include "../modules/controller_direct.h"

static CaConfig config;
static CaProfiles profiles;
static int focus(void* window)
{
    return window != 0;
}
static void report(const char* backend, const char* reason, u32 code)
{
    (void)backend;
    (void)reason;
    (void)code;
}

/* Match the existing lean proxy's freestanding floating-point marker. */
int _fltused = 0;
void test_init(HANDLE h)
{
    ca_defaults_init(&config);
    controller_bind(h, &config, &profiles, focus, report);
    hook_input_pad_init();
}
void test_update(void)
{
    hook_input_pad_update();
}
void test_shutdown(void)
{
    hook_input_pad_shutdown();
}
void test_rumble(u32 i, int m)
{
    hook_input_pad_rumble_start(i, m);
    hook_input_pad_rumble_stop(i);
}
