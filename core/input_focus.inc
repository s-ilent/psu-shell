/* Shared foreground/key service. Main game thread only. Borrow user32's
   existing module reference; retry absent APIs on later calls, never load
   a library from a pacing hook or use the low-order GetAsyncKeyState bit. */
#ifndef HOST_TEST
#ifndef PSU_INPUT_LINKAGE
#define PSU_INPUT_LINKAGE static
#endif
typedef short(WIN* InputKeyState)(int);
typedef HANDLE(WIN* InputForeground)(void);
static InputKeyState input_key_state;
static InputForeground input_foreground_window;
static void input_resolve(void)
{
    HANDLE user;
    if (input_key_state && input_foreground_window)
        return;
    user = GetModuleHandleA("user32.dll");
    if (!user)
        return;
    if (!input_key_state)
        input_key_state = (InputKeyState)GetProcAddress(user, "GetAsyncKeyState");
    if (!input_foreground_window)
        input_foreground_window = (InputForeground)GetProcAddress(user, "GetForegroundWindow");
}
PSU_INPUT_LINKAGE int input_has_focus(HANDLE window)
{
    if (!window)
        return 0;
    input_resolve();
    return input_foreground_window && input_foreground_window() == window;
}
PSU_INPUT_LINKAGE int input_key_down(int virtual_key)
{
    input_resolve();
    return input_key_state && ((input_key_state(virtual_key) & 0x8000) != 0);
}
PSU_INPUT_LINKAGE int input_foreground_key(HANDLE window, int virtual_key)
{
    return input_has_focus(window) && input_key_state && ((input_key_state(virtual_key) & 0x8000) != 0);
}
#endif
