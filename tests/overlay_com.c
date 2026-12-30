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
#include <stdio.h>
#include <string.h>
typedef uint32_t u32;
typedef void* HANDLE;
#define WIN
#define HOST_TEST
static int capture;
#define INPUT_CAPTURE_REQUESTED() capture
#define COUNT(a) (sizeof(a) / sizeof(*(a)))
static char* put(char* p, const char* e, const char* s)
{
    return p;
}
static char* dec(char* p, const char* e, u32 v)
{
    return p;
}
static char* hex(char* p, const char* e, u32 v)
{
    return p;
}
static void emit(const char* area, char* a, char* b, u32 n)
{
}
static int native_factory(HANDLE h, u32 v, const void* g, void** out, void* outer)
{
    return -1;
}
#define INPUT_NATIVE_FACTORY native_factory
#include "../core/input_lifecycle.inc"
#include "../modules/input_lifecycle.inc"
static void* dt[10];
static void **mouse = dt, **joystick = dt;
static unsigned calls, events;
static int result, held;
static unsigned char buf[272];
static int state(void* d, u32 size, void* b)
{
    calls++;
    if (!result)
    {
        memset(b, 0x5a, size);
        if (d == &mouse)
            memset((unsigned char*)b + 12, held ? 0x80 : 0, 8);
    }
    return result;
}
static void observer(const InputEvent* e, void* ctx)
{
    events++;
    HOST_CHECK(e->event == INPUT_STATE);
    HOST_CHECK(e->result == result);
    HOST_CHECK(e->data == (result ? 0 : buf));
    if (!result && e->kind == INPUT_MOUSE && capture)
        for (unsigned i = 0; i < 20; i++)
            HOST_CHECK(!((const unsigned char*)e->data)[i]);
}
int main(void)
{
    dt[9] = state;
    HOST_CHECK(input_subscribe(observer, 0));
    for (unsigned i = 0; i < 1000; i++)
    {
        capture = 1;
        held = 1;
        result = 0;
        HOST_CHECK(!hook_input_mouse_state(&mouse, 20, buf));
        for (unsigned j = 0; j < 20; j++)
            HOST_CHECK(!buf[j]);
        HOST_CHECK(!hook_input_joystick_state(&joystick, 272, buf) && buf[271] == 0x5a);
        capture = 0;
        HOST_CHECK(!hook_input_mouse_state(&mouse, 20, buf) && buf[0] == 0x5a && !buf[12] &&
               input_mouse_capture.wait_neutral);
        result = -1;
        HOST_CHECK(hook_input_mouse_state(&mouse, 20, buf) == -1 && input_mouse_capture.wait_neutral);
        held = 0;
        result = 0;
        HOST_CHECK(!hook_input_mouse_state(&mouse, 20, buf) && !input_mouse_capture.wait_neutral);
        held = 1;
        HOST_CHECK(!hook_input_mouse_state(&mouse, 20, buf) && buf[12] == 0x80);
    }
    HOST_CHECK(calls == 6000 && events == 6000);
    puts("Actual COM observer/adapter: 6000 calls, native fallback untouched, mouse capture + neutral/failure handoff "
         "PASS");
}
