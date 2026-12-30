static u32 menu_scope_depth, menu_scope_active, menu_scope_queue, menu_scope_start, menu_scope_logged,
    menu_scope_buffer;
#if OWNER_SCOPE
static OwnerTransform menu_owner_scope;
#endif
static __declspec(noinline) void __cdecl begin_menu_scope(const u32* obj)
{
    Project* q;
    u32* queue;
    if (menu_scope_depth++)
        return;
    menu_scope_active = 0;
    menu_scope_queue = 0;
    menu_scope_start = 0;
    menu_scope_buffer = 0;
#if OWNER_SCOPE
    menu_owner_scope.kind = 0;
#endif
    if (!obj || !anchor_offset_known || !anchor_offset_active ||
        !eligible(*(u32*)PSU_SCREEN_WIDTH, *(u32*)PSU_SCREEN_HEIGHT))
        return;
    q = find_project(obj[0x90 / 4]);
    if (!q)
        return;
#if OWNER_SCOPE
    if (q->update_site == PSU_JOB_STATUS_UPDATE_RETURN)
    {
        if (q->owner != (u32)obj || obj[0] != PSU_JOB_STATUS_VTABLE ||
            !owner_job_transform(q, *(u32*)PSU_SCREEN_WIDTH, *(u32*)PSU_SCREEN_HEIGHT, &menu_owner_scope))
            return;
    }
    else
#endif
    {
        if (!menu_family(PSU_LIST_WINDOW_DRAW_SITE, q->update_site, q->flags))
            return;
#if OWNER_SCOPE
        owner_list_scope(q, (u32)obj, obj[0], *(u32*)PSU_SCREEN_WIDTH, *(u32*)PSU_SCREEN_HEIGHT, &menu_owner_scope);
#endif
    }
    menu_scope_active = 1;
    queue = *(u32**)PSU_ICON_QUEUE_PTR;
    if (queue && queue[0x24 / 4] < 255 && queue[0x28 / 4])
    {
        menu_scope_queue = (u32)queue;
        menu_scope_start = queue[0x24 / 4];
        menu_scope_buffer = queue[0x28 / 4];
    }
}
static __declspec(noinline) void __cdecl end_menu_scope(void)
{
    u32 *queue = *(u32**)PSU_ICON_QUEUE_PTR, w = *(u32*)PSU_SCREEN_WIDTH, h = *(u32*)PSU_SCREEN_HEIGHT, i, n = 0;
    if (!menu_scope_depth || --menu_scope_depth)
        return;
    if (menu_scope_active && queue && (u32)queue == menu_scope_queue && queue[0x28 / 4] == menu_scope_buffer &&
        menu_scope_buffer && queue[0x24 / 4] <= 255 && queue[0x24 / 4] >= menu_scope_start)
    {
        for (i = menu_scope_start; i < queue[0x24 / 4]; i++)
        {
#if OWNER_SCOPE
            if (menu_owner_scope.kind)
            {
                u32* record = (u32*)queue[0x28 / 4] + i * 12;
                n += menu_owner_scope.kind == 30 ? map_job_high_icon(record, &menu_owner_scope, w, h)
                                                : map_owner_icon(record, &menu_owner_scope, w, h);
                continue;
            }
#endif
            n += map_menu_icon((u32*)queue[0x28 / 4] + i * 12, w, h, anchor_offset_active);
        }
        if (menu_scope_logged < 12)
        {
            char line[120], *p = line;
            menu_scope_logged++;
            p = put(p, line + sizeof(line) - 3, "menu icon scope queued=");
            p = dec(p, line + sizeof(line) - 3, queue[0x24 / 4] - menu_scope_start);
            p = put(p, line + sizeof(line) - 3, " scaled=");
            p = dec(p, line + sizeof(line) - 3, n);
            emit("ui", line, p, sizeof(line));
        }
    }
    menu_scope_active = 0;
    menu_scope_queue = 0;
#if OWNER_SCOPE
    menu_owner_scope.kind = 0;
#endif
}
/* 576d88 is the generic row icon enqueue; 576c30 has exactly one direct
   caller 57e094. At the enqueue call, saved parent ESI is +0xc and the
   original 576c30 return is +0x4c. Preserve x87 (live across this call). */
static u32 list_icon_target = PSU_ICON_ENQUEUE, list_icon_copy[12], list_icon_samples;
static __declspec(noinline) const u32* __cdecl prepare_list_icon(const u32* src, u32 owner, u32 parent)
{
    u32 i, w = *(u32*)PSU_SCREEN_WIDTH, h = *(u32*)PSU_SCREEN_HEIGHT;
    float dx, dy;
    union
    {
        u32 u;
        float f;
    } x, y;
    if (!src || parent != PSU_VA_57E099 || !selectable_owner(owner) || !anchor_offset_known)
        return src;
#if OWNER_SCOPE
    if (owner_scope.kind == 24)
    {
        const u32* obj = (const u32*)owner;
        Project* q;
        OwnerTransform t;
        if (!obj || obj[0] != PSU_LOBBY_ACTION_VTABLE)
            return src;
        q = find_project(obj[0x90 / 4]);
        if (!q || q->owner != owner || !owner_lobby_transform(q, PSU_GENERIC_WINDOW_DRAW_SITE, w, h, &t))
            return src;
        for (i = 0; i < 12; i++)
            list_icon_copy[i] = src[i];
        return map_owner_icon(list_icon_copy, &t, w, h) ? list_icon_copy : src;
    }
#endif
    if (!menu_delta(w, h, anchor_offset_active, &dx, &dy))
        return src;
    x.u = src[2];
    y.u = src[3];
    /* The row record is still native, not in the destination pivot domain. */
    dx = ui_display_native_rebase(dx, w, h, 1280.0f);
    dy = ui_display_native_rebase(dy, w, h, 720.0f);
    if (!(x.f >= dx - 8 && x.f <= dx + 640 && y.f >= dy - 8 && y.f <= dy + 480))
        return src;
    for (i = 0; i < 12; i++)
        list_icon_copy[i] = src[i];
    if (!map_menu_icon(list_icon_copy, w, h, anchor_offset_active))
        return src;
    if (list_icon_samples++ < 24)
    {
        char line[160], *p = line;
        p = put(p, line + sizeof(line) - 3, "list row icon owner=");
        p = hex(p, line + sizeof(line) - 3, owner);
        p = put(p, line + sizeof(line) - 3, " id=");
        p = dec(p, line + sizeof(line) - 3, src[0]);
        p = put(p, line + sizeof(line) - 3, " scaled=1");
        emit("ui", line, p, sizeof(line));
    }
    return list_icon_copy;
}
static __declspec(naked) void hook_list_icon(void)
{
    __asm {
    pushfd
    pushad
    mov ebp,esp
    sub esp,528
    and esp,-16
    fxsave [esp]
    push dword ptr [ebp+112]
    push dword ptr [ebp+48]
    push dword ptr [ebp+40]
    call prepare_list_icon
    add esp,12
    mov [ebp+40],eax
    fxrstor [esp]
    mov esp,ebp
    popad
    popfd
    jmp dword ptr [list_icon_target]
    }
}
/* The three inline appenders have the same 48-byte record, native stack
   frame and parent as 576D88. Replace only LEA ESI,[ESP+14h]; REP MOVSD.
   The native queue-full/null branches and INC [EAX+24h] remain in place.
   Low atlas records take the original copy path without a C call.
   At entry S is native ESP, after CALL/PUSHFD/PUSHAD EBP=S-40:
   parent=S+44h, saved parent ESI=S+4, source=S+14h. Restore ESI to
   the end of the ORIGINAL source even when the copy used our scratch. */
static __declspec(naked) void hook_list_icon_inline(void)
{
    __asm {
    pushfd
    cmp dword ptr [esp+1ch],1000
    jb list_inline_native
    cmp dword ptr [esp+1ch],2000
    jae list_inline_native
    pushad
    mov ebp,esp
    sub esp,528
    and esp,-16
    fxsave [esp]
    fninit
    push dword ptr [ebp+108]
    push dword ptr [ebp+44]
    lea eax,[ebp+60]
    push eax
    call prepare_list_icon
    add esp,12
    mov esi,eax
    mov edi,[ebp]
    mov ecx,12
    cld
    rep movsd
    mov [ebp],edi
    lea eax,[ebp+108]
    mov [ebp+4],eax
    mov dword ptr [ebp+24],0
    fxrstor [esp]
    mov esp,ebp
    popad
    popfd
    ret
list_inline_native:
    popfd
    lea esi,[esp+18h]
    rep movsd
    ret
    }
}
/* Replace tail jump to the window's +158 virtual draw with an equivalent
   call/return pair, preserving register, flags and floating-point state.
   The original method at 5aeb80 has no stack arguments. */
static __declspec(naked) void hook_menu_scope(void)
{
    __asm {
    pushfd
    pushad
    mov ebp,esp
    sub esp,528
    and esp,-16
    fxsave [esp]
    push dword ptr [ebp+24]
    call begin_menu_scope
    add esp,4
    fxrstor [esp]
    mov esp,ebp
    popad
    popfd
#if OWNER_SCOPE && ICON_QUEUE_SCOPE
    call hook_status_draw_dispatch
#else
    call dword ptr [edx+158h]
#endif
    pushfd
    pushad
    mov ebp,esp
    sub esp,528
    and esp,-16
    fxsave [esp]
    call end_menu_scope
    fxrstor [esp]
    mov esp,ebp
    popad
    popfd
    ret
    }
}
static float bubble_x, bubble_y;
static u32 bubble_valid;
#if WORLD_DIALOGUE
static u32 dialogue_anchor_seen[64][3], dialogue_anchor_samples;
static int read_dialogue_anchor(const u32* obj, float* x, float* y)
{
    union
    {
        u32 u;
        float f;
    } px, py, cx, cy, ax, ay;
    u32 w, h, mode, i;
    if (!obj || !bubble_vtable(obj[0]))
        return 0;
    w = *(u32*)PSU_SCREEN_WIDTH;
    h = *(u32*)PSU_SCREEN_HEIGHT;
    px.u = obj[PSU_BUBBLE_PROJECTED_X_OFFSET / 4];
    py.u = obj[PSU_BUBBLE_PROJECTED_Y_OFFSET / 4];
    cx.u = obj[PSU_BUBBLE_LAYOUT_X_OFFSET / 4];
    cy.u = obj[PSU_BUBBLE_LAYOUT_Y_OFFSET / 4];
    ax.u = obj[PSU_BUBBLE_SMOOTH_X_OFFSET / 4];
    ay.u = obj[PSU_BUBBLE_SMOOTH_Y_OFFSET / 4];
    mode = choose_dialogue_anchor(w, h, obj[PSU_BUBBLE_KIND_OFFSET / 4], obj[PSU_BUBBLE_FLAGS_OFFSET / 4], px.f, py.f,
                                  cx.f, cy.f, ax.f, ay.f, x, y);
    for (i = 0; i < dialogue_anchor_samples; i++)
        if (dialogue_anchor_seen[i][0] == (u32)obj && dialogue_anchor_seen[i][1] == mode)
            break;
    if (mode && i == dialogue_anchor_samples && i < COUNT(dialogue_anchor_seen))
    {
        dialogue_anchor_seen[i][0] = (u32)obj;
        dialogue_anchor_seen[i][1] = mode;
        dialogue_anchor_seen[i][2] = 0;
        dialogue_anchor_samples++;
    }
    if (mode && i < dialogue_anchor_samples && dialogue_anchor_seen[i][2]++ < 4)
    {
        char line[400], *p = line;
        p = put(p, line + sizeof(line) - 3, "dialogue anchor owner=");
        p = hex(p, line + sizeof(line) - 3, (u32)obj);
        p = put(p, line + sizeof(line) - 3, " mode=");
        p = dec(p, line + sizeof(line) - 3, mode);
        p = put(p, line + sizeof(line) - 3, " kind=");
        p = dec(p, line + sizeof(line) - 3, obj[PSU_BUBBLE_KIND_OFFSET / 4]);
        p = put(p, line + sizeof(line) - 3, " flags=");
        p = hex(p, line + sizeof(line) - 3, obj[PSU_BUBBLE_FLAGS_OFFSET / 4]);
        p = put(p, line + sizeof(line) - 3, " projected_bits=");
        p = hex(p, line + sizeof(line) - 3, px.u);
        p = put_char(p, line + sizeof(line) - 3, ',');
        p = hex(p, line + sizeof(line) - 3, py.u);
        p = put(p, line + sizeof(line) - 3, " layout_bits=");
        p = hex(p, line + sizeof(line) - 3, cx.u);
        p = put_char(p, line + sizeof(line) - 3, ',');
        p = hex(p, line + sizeof(line) - 3, cy.u);
        p = put(p, line + sizeof(line) - 3, " smooth_bits=");
        p = hex(p, line + sizeof(line) - 3, ax.u);
        p = put_char(p, line + sizeof(line) - 3, ',');
        p = hex(p, line + sizeof(line) - 3, ay.u);
        p = put(p, line + sizeof(line) - 3, " chosen_bits=");
        p = hex(p, line + sizeof(line) - 3, floatbits(*x));
        p = put_char(p, line + sizeof(line) - 3, ',');
        p = hex(p, line + sizeof(line) - 3, floatbits(*y));
        emit("ui", line, p, sizeof(line));
    }
    return mode;
}
#endif
static __declspec(noinline) void __cdecl capture_bubble(const u32* obj)
{
    union
    {
        u32 u;
        float f;
    } x, y;
    bubble_valid = 0;
    if (!obj || !bubble_vtable(obj[0]))
        return;
#if WORLD_DIALOGUE
    bubble_valid = read_dialogue_anchor(obj, &bubble_x, &bubble_y) != 0;
    return;
#endif
    x.u = obj[0x11c / 4];
    y.u = obj[0x120 / 4];
    if (WORLD_REFINEMENT)
    {
        union
        {
            u32 u;
            float f;
        } cx, cy;
        cx.u = obj[0xfc / 4];
        cy.u = obj[0x100 / 4];
        if (!bubble_anchor_current(x.f, y.f, cx.f, cy.f))
        {
            x.u = cx.u;
            y.u = cy.u;
        }
    }
    bubble_x = x.f;
    bubble_y = y.f;
    bubble_valid = 1;
}
static u32 bubble_text_target = PSU_TEXT_WRAPPER;
static __declspec(naked) void hook_bubble_text(void)
{
    __asm {
    pushfd
    pushad
    mov ebp,esp
    sub esp,528
    and esp,-16
    fxsave [esp]
    push dword ptr [ebp+16]
    call capture_bubble
    add esp,4
    fxrstor [esp]
    mov esp,ebp
    popad
    popfd
    jmp dword ptr [bubble_text_target]
    }
}
#if WORLD_REFINEMENT
static float move_x, move_y;
static u32 move_valid;
static __declspec(noinline) void __cdecl capture_move(const u32* stack)
{
    union
    {
        u32 u;
        float f;
    } x, y;
    x.u = stack[0x18 / 4];
    y.u = stack[0x1c / 4];
    move_x = x.f;
    move_y = y.f;
    move_valid = 1;
}
static u32 move_target = PSU_MOVE_FONT_CHECK;
static __declspec(naked) void hook_move(void)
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
    call capture_move
    add esp,4
    fxrstor [esp]
    mov esp,ebp
    popad
    popfd
    jmp dword ptr [move_target]
    }
}
#endif
