/* Seven callers of the projected marker quad builder. The first two float
   arguments are physical projection x/y; the next two control extent. The
   final float controls the texture-relative offset from that position.
   Enlarge extent and offset together BEFORE the engine's clip tests. */
static const u32 world_marker_calls[] = PSU_WORLD_MARKER_CALLS;
static u32 world_marker_target = PSU_WORLD_MARKER_METHOD;
static int map_world_marker(u32* args, u32 w, u32 h)
{
    union
    {
        u32 u;
        float f;
    } x, y, a, b, c;
    float s;
    if (!eligible(w, h))
        return 0;
    x.u = args[0];
    y.u = args[1];
    a.u = args[2];
    b.u = args[3];
    c.u = args[8];
    if (!(x.f >= -(float)w && x.f <= 2.0f * w && y.f >= -(float)h && y.f <= 2.0f * h && a.f >= 0 && a.f <= 128 &&
          b.f >= 0 && b.f <= 128 && c.f >= 0 && c.f <= 1))
        return 0;
    s = ui_display_axis_scale(w, h, 720.0f);
    a.f *= s;
    b.f *= s;
    c.f *= s;
    args[2] = a.u;
    args[3] = b.u;
    args[8] = c.u;
    return 1;
}
static u8 world_marker_seen[COUNT(world_marker_calls)];
static __declspec(noinline) void __cdecl prepare_world_marker(u32* stack)
{
    u32 i, w = *(u32*)PSU_SCREEN_WIDTH, h = *(u32*)PSU_SCREEN_HEIGHT, site = stack[0] - 5;
    for (i = 0; i < COUNT(world_marker_calls); i++)
        if (world_marker_calls[i] == site)
            break;
    if (i == COUNT(world_marker_calls))
        return;
    if (map_world_marker(stack + 1, w, h) && !world_marker_seen[i])
    {
        char line[240], *p = line;
        world_marker_seen[i] = 1;
        p = put(p, line + sizeof(line) - 3, "world marker site=");
        p = hex(p, line + sizeof(line) - 3, site);
        p = put(p, line + sizeof(line) - 3, " anchor_bits=");
        p = hex(p, line + sizeof(line) - 3, stack[1]);
        p = put_char(p, line + sizeof(line) - 3, ',');
        p = hex(p, line + sizeof(line) - 3, stack[2]);
        p = put(p, line + sizeof(line) - 3, " extent_bits=");
        p = hex(p, line + sizeof(line) - 3, stack[3]);
        p = put_char(p, line + sizeof(line) - 3, ',');
        p = hex(p, line + sizeof(line) - 3, stack[4]);
        p = put(p, line + sizeof(line) - 3, " offset_bits=");
        p = hex(p, line + sizeof(line) - 3, stack[9]);
        emit("ui", line, p, sizeof(line));
    }
}
static __declspec(naked) void hook_world_marker(void)
{
    __asm {
    pushfd
    pushad
    mov ebp,esp
    sub esp,528
    and esp,-16
    fxsave [esp]
    lea eax,[ebp+36]
    push eax
    call prepare_world_marker
    add esp,4
    fxrstor [esp]
    mov esp,ebp
    popad
    popfd
    jmp dword ptr [world_marker_target]
    }
}
