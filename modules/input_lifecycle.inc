/* Native DirectInput observer and bounded overlay mouse capture. Modern action backend owns joystick lifecycle above this layer. */
#include "../core/input_capture.h"
#include "../core/input_lifecycle.h"
#ifndef PSU_INPUT_LINKAGE
#define PSU_INPUT_LINKAGE static
#endif
static PsuMouseCapture input_mouse_capture;
#ifndef INPUT_CAPTURE_REQUESTED
#if defined(PSU_WITH_IMGUI) && !defined(HOST_TEST)
extern int __cdecl psu_debug_capture_requested(void* window);
#define INPUT_CAPTURE_REQUESTED() psu_debug_capture_requested(*(HANDLE volatile*)PSU_GAME_HWND)
#else
#define INPUT_CAPTURE_REQUESTED() 0
#endif
#endif
#ifdef HOST_TEST
typedef int(WIN* InputEnumCallback)(const void*, void*);
#endif
typedef int(WIN* InputFactory)(HANDLE, u32, const void*, void**, void*);
typedef int(WIN* InputCreate)(void*, const void*, void**, void*);
typedef int(WIN* InputEnum)(void*, u32, InputEnumCallback, void*, u32);
typedef int(WIN* InputState)(void*, u32, void*);
typedef u32(WIN* InputRelease)(void*);
#ifndef HOST_TEST
#define INPUT_NATIVE_FACTORY ((InputFactory)PSU_INPUT_FACTORY_THUNK)
#endif
static void** input_vtable(void* o)
{
    return *(void***)o;
}
PSU_INPUT_LINKAGE int WIN hook_input_factory(HANDLE instance, u32 version, const void* iid, void** out, void* outer)
{
    int result;
    input_frozen = 1;
    result = INPUT_NATIVE_FACTORY(instance, version, iid, out, outer);
    input_notify(INPUT_FACTORY, INPUT_UNKNOWN, result >= 0 && out ? *out : 0, iid, 16, result);
    return result;
}
static int input_create(u32 kind, void* factory, const void* guid, void** out, void* outer)
{
    int result;
    result = ((InputCreate)input_vtable(factory)[3])(factory, guid, out, outer);
    if (kind == INPUT_MOUSE && result >= 0)
        input_mouse_capture.wait_neutral = 0;
    input_notify(INPUT_DEVICE_CREATED, kind, result >= 0 && out ? *out : 0, guid, 16, result);
    return result;
}
PSU_INPUT_LINKAGE int WIN hook_input_mouse_create(void* f, const void* g, void** o, void* u)
{
    return input_create(INPUT_MOUSE, f, g, o, u);
}
PSU_INPUT_LINKAGE int WIN hook_input_keyboard_create(void* f, const void* g, void** o, void* u)
{
    return input_create(INPUT_KEYBOARD, f, g, o, u);
}
PSU_INPUT_LINKAGE int WIN hook_input_joystick_create(void* f, const void* g, void** o, void* u)
{
    return input_create(INPUT_JOYSTICK, f, g, o, u);
}
PSU_INPUT_LINKAGE int WIN hook_input_enum(void* f, u32 type, InputEnumCallback cb, void* ctx, u32 flags)
{
    int result;
    input_notify(INPUT_BEFORE_ENUM, INPUT_JOYSTICK, f, 0, 0, 0);
    result = ((InputEnum)input_vtable(f)[4])(f, type, cb, ctx, flags);
    input_notify(INPUT_AFTER_ENUM, INPUT_JOYSTICK, f, 0, 0, result);
    return result;
}
static volatile long input_wheel_accum;
long psu_debug_take_wheel(void)
{
    long value = input_wheel_accum;
    input_wheel_accum = 0;
    return value;
}
static int input_state(u32 kind, void* d, u32 size, void* buf)
{
    int result = ((InputState)input_vtable(d)[9])(d, size, buf);
    if (kind == INPUT_MOUSE)
    {
        /* Do not name this local `capture`: host fixtures define the macro as
           a variable named `capture`, which the declaration would shadow. */
        int requested = INPUT_CAPTURE_REQUESTED();
        if (requested && result == 0 && size == 20 && buf)
        {
            /* DIMOUSESTATE2.lZ is the signed 32-bit LONG at byte offset 8.
               Assemble it from bytes so the LP64 host fixture reads the same
               field as the native x86 layout. */
            const unsigned char* b = (const unsigned char*)buf;
            int wheel = (int)((u32)b[8] | ((u32)b[9] << 8) | ((u32)b[10] << 16) | ((u32)b[11] << 24));
            if (wheel)
                input_wheel_accum += wheel;
        }
        psu_mouse_capture(&input_mouse_capture, requested, result, size, buf);
    }
    /* Failed calls can leave stale or partial bytes. Never expose them. */
    input_notify(INPUT_STATE, kind, d, result == 0 ? buf : 0, result == 0 && buf ? size : 0, result);
    return result;
}
PSU_INPUT_LINKAGE int WIN hook_input_mouse_state(void* d, u32 n, void* b)
{
    return input_state(INPUT_MOUSE, d, n, b);
}
PSU_INPUT_LINKAGE int WIN hook_input_joystick_state(void* d, u32 n, void* b)
{
    return input_state(INPUT_JOYSTICK, d, n, b);
}
static u32 input_release(u32 event, u32 kind, void* d)
{
    input_notify(event, kind, d, 0, 0, 0);
    return ((InputRelease)input_vtable(d)[2])(d);
}
PSU_INPUT_LINKAGE u32 WIN hook_input_factory_release(void* d)
{
    return input_release(INPUT_FACTORY_RELEASE, INPUT_UNKNOWN, d);
}
PSU_INPUT_LINKAGE u32 WIN hook_input_mouse_release(void* d)
{
    input_mouse_capture.wait_neutral = 0;
    return input_release(INPUT_BEFORE_DEVICE_RELEASE, INPUT_MOUSE, d);
}
PSU_INPUT_LINKAGE u32 WIN hook_input_keyboard_release(void* d)
{
    return input_release(INPUT_BEFORE_DEVICE_RELEASE, INPUT_KEYBOARD, d);
}
PSU_INPUT_LINKAGE u32 WIN hook_input_joystick_release(void* d)
{
    return input_release(INPUT_BEFORE_DEVICE_RELEASE, INPUT_JOYSTICK, d);
}
