#ifndef PSU_INPUT_LIFECYCLE_H
#define PSU_INPUT_LIFECYCLE_H

/* Internal input service contract; caller supplies the shared Win32 ABI types. */
enum
{
    INPUT_FACTORY = 1,
    INPUT_FACTORY_RELEASE,
    INPUT_DEVICE_CREATED,
    INPUT_BEFORE_DEVICE_RELEASE,
    INPUT_BEFORE_ENUM,
    INPUT_AFTER_ENUM,
    INPUT_STATE
};
enum
{
    INPUT_UNKNOWN = 0,
    INPUT_MOUSE,
    INPUT_KEYBOARD,
    INPUT_JOYSTICK
};
typedef struct
{
    u32 event, kind, size;
    void* object;
    const void* data;
    int result;
} InputEvent;
typedef void (*InputObserver)(const InputEvent*, void*);

#ifndef HOST_TEST
typedef int(WIN* InputEnumCallback)(const void*, void*);
int input_has_focus(HANDLE window);
int input_foreground_key(HANDLE window, int virtual_key);
/* Observe held keys even while unfocused; the overlay owns its focus gate. */
int input_key_down(int virtual_key);
int input_subscribe(InputObserver cb, void* context);
int WIN hook_input_factory(HANDLE instance, u32 version, const void* iid, void** out, void* outer);
int WIN hook_input_mouse_create(void* f, const void* g, void** o, void* u);
int WIN hook_input_keyboard_create(void* f, const void* g, void** o, void* u);
int WIN hook_input_joystick_create(void* f, const void* g, void** o, void* u);
int WIN hook_input_enum(void* f, u32 type, InputEnumCallback cb, void* ctx, u32 flags);
int WIN hook_input_mouse_state(void* d, u32 n, void* b);
int WIN hook_input_joystick_state(void* d, u32 n, void* b);
u32 WIN hook_input_factory_release(void* d);
u32 WIN hook_input_mouse_release(void* d);
u32 WIN hook_input_keyboard_release(void* d);
u32 WIN hook_input_joystick_release(void* d);
#endif
#endif
