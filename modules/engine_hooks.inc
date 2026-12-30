/* Restore all integer registers, flags and FP/SSE state across logging.
   The screen, secondary and lookup wrappers tail-jump to the original callee. The
   offset routine uses EDI for its output and takes no stack arguments. */
static __declspec(naked) void hook_screen(void)
{
    __asm {
    pushfd
    pushad
    mov ebp,esp
    sub esp,528
    and esp,-16
    fxsave [esp]
    push dword ptr [ebp+36]
    call log_screen
    add esp,4
    fxrstor [esp]
    mov esp,ebp
    popad
    popfd
    jmp dword ptr [g_getter]
    }
}
static __declspec(naked) void hook_secondary(void)
{
    __asm {
    pushfd
    pushad
    mov ebp,esp
    sub esp,528
    and esp,-16
    fxsave [esp]
    push dword ptr [ebp+36]
    call log_secondary
    add esp,4
    fxrstor [esp]
    mov esp,ebp
    popad
    popfd
    jmp dword ptr [g_secondary]
    }
}
static __declspec(naked) void hook_lookup(void)
{
    __asm {
    pushfd
    pushad
    mov ebp,esp
    sub esp,528
    and esp,-16
    fxsave [esp]
    push dword ptr [ebp+36]
    call log_lookup
    add esp,4
    fxrstor [esp]
    mov esp,ebp
    popad
    popfd
    jmp dword ptr [g_lookup]
    }
}
static __declspec(naked) void hook_canvas(void)
{
    __asm {
    pushfd
    pushad
    mov ebp,esp
    sub esp,528
    and esp,-16
    fxsave [esp]
    mov eax,dword ptr [ebp+4] /* saved ESI, root object */
    push eax
    push dword ptr [eax+8]
    push dword ptr [eax+4]
    push dword ptr [ebp+56] /* root return: wrapper ret + 2 args + 2 locals */
    lea eax,[ebp+40]
    push eax
    call log_canvas
    add esp,20
    fxrstor [esp]
    mov esp,ebp
    popad
    popfd
    jmp dword ptr [g_canvas]
    }
}
static __declspec(naked) void hook_mode(void)
{
    __asm {
    pushfd
    pushad
    mov ebp,esp
    sub esp,528
    and esp,-16
    fxsave [esp]
    push dword ptr [ebp+40]
    call log_mode
    mov dword ptr [ebp+40],eax
    add esp,4
    fxrstor [esp]
    mov esp,ebp
    popad
    popfd
    jmp dword ptr [g_mode]
    }
}
static __declspec(naked) void hook_offset(void)
{
    __asm {
    call dword ptr [g_offset]
    pushfd
    pushad
    mov ebp,esp
    sub esp,528
    and esp,-16
    fxsave [esp]
    push dword ptr [ebp+28]
    push dword ptr [ebp+36]
    call log_offset
    add esp,8
    fxrstor [esp]
    mov esp,ebp
    popad
    popfd
    ret
    }
}
