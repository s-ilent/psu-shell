/* Synchronous provenance from the two native glyph submission sites. */
#ifndef HOST_TEST
static u32 fs_native_draw_scope;
#endif
static u8 raw_samples[COUNT(raw_sites)];
static u8 raw_scaled_samples[COUNT(raw_sites)];
/* The row decorations use the shared untextured raw sink, not icon records.
   At the two one-shot calls the caller still has three setup arguments on
   its stack. The five-part loop has already popped them. Check the exact
   native source pointer and outer return before reading the saved owner. */
static int prepare_row_direct(const u32* stack, u32 primitive, const u32* src, u32 count, u32 format,
                              u32 w, u32 h, u32* dst)
{
    u32 site = stack[0] - 5, extra, i;
    const u32* obj;
    OwnerTransform previous, t;
    float dx, dy;
    if (site == PSU_VA_576FF3 || site == PSU_VA_577170)
        extra = 3;
    else if (site == PSU_VA_577249)
        extra = 0;
    else
        return 0;
    if (primitive != 1 || count != 4 || format != 1 || !psu_ui_scaled_display(w, h) ||
        src != stack + 10 + extra || stack[22 + extra] != PSU_VA_57E099 || !stack[6 + extra])
        return 0;
    /* Preserve native clipping and colour; reject malformed coordinate data. */
    for (i = 0; i < 4; ++i)
    {
        union
        {
            u32 u;
            float f;
        } x, y;
        x.u = src[i * 3];
        y.u = src[i * 3 + 1];
        if (!(x.f >= -2.0f * w && x.f <= 2.0f * w && y.f >= -2.0f * h && y.f <= 2.0f * h))
            return 0;
    }
    obj = (const u32*)stack[6 + extra];
    /* Use the identical ordinary, lobby and script-choice policies as the
       text pass, but never leave a new global scope around the native draw. */
    previous = owner_scope;
    begin_selectable_text(obj, w, h);
    t = owner_scope;
    owner_scope = previous;
    if (!owner_transform_delta(&t, w, h, &dx, &dy))
        return 0;
    ui_copy_submission(dst, src, 4, 3, t.kind, dx, dy, w, h);
    return t.kind;
}
/* Preserve the same raw coverage ledger and bounded sample budget. */
static int row_direct_bounds(const u32* src, u32* bounds)
{
    union
    {
        u32 u;
        float f;
    } v, lo, hi;
    u32 axis, i;
    for (axis = 0; axis < 2; ++axis)
    {
        lo.u = hi.u = src[axis];
        for (i = 0; i < 4; ++i)
        {
            v.u = src[i * 3 + axis];
            if ((v.u & 0x7f800000) == 0x7f800000)
                return 0;
            if (v.f < lo.f)
                lo.u = v.u;
            if (v.f > hi.f)
                hi.u = v.u;
        }
        bounds[axis] = lo.u;
        bounds[axis + 2] = hi.u;
    }
    return 1;
}
static __declspec(noinline) void __cdecl hook_row_direct(u32 primitive, const void* vertices, u32 count, float depth)
{
    const u32* stack = (const u32*)_AddressOfReturnAddress();
    u32 copy[12], w = *(volatile u32*)PSU_SCREEN_WIDTH, h = *(volatile u32*)PSU_SCREEN_HEIGHT;
    u32 format = *(volatile u32*)PSU_VERTEX_FORMAT;
    u32 kind = prepare_row_direct(stack, primitive, (const u32*)vertices, count, format, w, h, copy);
    u32 i = ui_site_index(raw_sites, COUNT(raw_sites), stack[0] - 5);
    if (i < COUNT(raw_sites) && (raw_samples[i] < 3 || (kind && raw_scaled_samples[i] < 3)))
    {
        char line[420], *p = line;
        u32 j, bounds[4] = {0}, finite = vertices && count == 4 && format == 1 &&
            row_direct_bounds((const u32*)vertices, bounds);
        if (raw_samples[i] < 3)
            raw_samples[i]++;
        if (kind && raw_scaled_samples[i] < 3)
            raw_scaled_samples[i]++;
        p = put(p, line + sizeof(line) - 3, "raw vertices site=");
        p = hex(p, line + sizeof(line) - 3, stack[0] - 5);
        p = put(p, line + sizeof(line) - 3, " primitive=");
        p = dec(p, line + sizeof(line) - 3, primitive);
        p = put(p, line + sizeof(line) - 3, " format=");
        p = dec(p, line + sizeof(line) - 3, format);
        p = put(p, line + sizeof(line) - 3, " count=");
        p = dec(p, line + sizeof(line) - 3, count);
        p = put(p, line + sizeof(line) - 3, " bounds_bits=");
        for (j = 0; j < 4; ++j)
        {
            if (j)
                p = put_char(p, line + sizeof(line) - 3, ',');
            p = hex(p, line + sizeof(line) - 3, bounds[j]);
        }
        p = put(p, line + sizeof(line) - 3, " finite=");
        p = dec(p, line + sizeof(line) - 3, finite);
        p = put(p, line + sizeof(line) - 3, " scaled=");
        p = dec(p, line + sizeof(line) - 3, kind != 0);
        p = put(p, line + sizeof(line) - 3, " transform=");
        p = dec(p, line + sizeof(line) - 3, kind);
        if (kind && row_direct_bounds(copy, bounds))
        {
            p = put(p, line + sizeof(line) - 3, " output_bits=");
            for (j = 0; j < 4; ++j)
            {
                if (j)
                    p = put_char(p, line + sizeof(line) - 3, ',');
                p = hex(p, line + sizeof(line) - 3, bounds[j]);
            }
        }
        emit("ui", line, p, sizeof(line));
    }
    real_draw(primitive, kind ? copy : vertices, count, depth);
}
static __declspec(noinline) void __cdecl hook_raw(u32 primitive, const void* vertices, u32 count, float depth)
{
    u32 site = (u32)_ReturnAddress() - 5, i, j, format = *(volatile u32*)PSU_VERTEX_FORMAT;
    u32 w = *(volatile u32*)PSU_SCREEN_WIDTH, h = *(volatile u32*)PSU_SCREEN_HEIGHT, stride = format == 1 ? 3 : 5;
    float dx = 0, dy = 0, minx = 0, miny = 0, maxx = 0, maxy = 0;
    u32 good = 0, transform = 0, *copy = 0, isfont = (site == PSU_FONT_DRAW_SITE_A || site == PSU_FONT_DRAW_SITE_B);
    HANDLE heap = 0;
    u32 local_copy[8 * 5];
    union
    {
        u32 u;
        float f;
    } x, y;
    i = ui_site_index(raw_sites, COUNT(raw_sites), site);
    if ((EXPERIMENT == 7 || EXPERIMENT == 8 || EXPERIMENT == 9 || EXPERIMENT == 10 || EXPERIMENT == 11 ||
         (EXPERIMENT == 12 || EXPERIMENT == 13)) &&
        anchor_offset_known)
        transform = reference_delta(site, 0, 0, w, h, anchor_offset_active, &dx, &dy);
#if ICON_QUEUE_SCOPE
    if ((site == PSU_VA_5C19C5 || site == PSU_VA_5C1855 || site == PSU_VA_5C190B) && take_low_icon_owned())
        transform = 0;
#endif
#if OWNER_SCOPE
    if (!transform)
        transform = job_bar_delta(site, primitive, count, format, w, h, &dx, &dy);
    if (!transform)
        transform = detail_item_delta(site, primitive, count, format, w, h, &dx, &dy);
    if (!transform && owner_scope.kind==34 && message_scope_project && !isfont &&
        (site==PSU_VA_57F0C8 || site==PSU_VA_580B66 || site==PSU_VA_5A2121 || site==PSU_VA_5738E8))
        transform=owner_transform_delta(&owner_scope,w,h,&dx,&dy);
    if (!transform && owner_scope.kind==35 && !isfont && task_raw_matches(task_scope_vt,site))
        transform=owner_transform_delta(&owner_scope,w,h,&dx,&dy);
    if (!transform && site == PSU_VA_58A5D1 && primitive == 1 && count == 4 && format == 1 &&
        owner_scope.kind == 26 && message_scope_project)
        transform = owner_transform_delta(&owner_scope, w, h, &dx, &dy);
#endif
    if (WORLD_LABELS && site == PSU_VA_64866E && eligible(w, h))
        transform = 13;
    if (WORLD_LABELS && bubble_site(site) && bubble_valid)
        transform = bubble_delta(w, h, bubble_x, bubble_y, &dx, &dy);
#if WORLD_REFINEMENT
    if (move_site(site) && move_valid && bubble_delta(w, h, move_x, move_y, &dx, &dy))
        transform = 15;
#endif
    /* All callers of this solid-rectangle helper belong to text input.
       Scope by live creator callbacks, not by global text-input activity. */
    if (WORLD_DIALOGUE && site == PSU_VA_4B60EA)
    {
        float ax, ay;
        if (creation_input_anchor(&ax, &ay) && bubble_delta(w, h, ax, ay, &dx, &dy))
            transform = 21;
    }
    if (i < COUNT(raw_sites) && (raw_samples[i] < 3 || transform || isfont || site == PSU_VA_5D3D51 ||
                                 site == PSU_VA_586ACD || (WORLD_REFINEMENT && site == PSU_VA_5738E8)))
    {
        if (vertices && count && count <= 16384 && (format == 1 || format == 2))
        {
            const u32* src = (const u32*)vertices;
            good = 1;
            for (j = 0; j < count; j++)
            {
                x.u = src[j * stride];
                y.u = src[j * stride + 1];
                if ((x.u & 0x7f800000) == 0x7f800000 || (y.u & 0x7f800000) == 0x7f800000)
                {
                    good = 0;
                    break;
                }
                if (!j || x.f < minx)
                    minx = x.f;
                if (!j || x.f > maxx)
                    maxx = x.f;
                if (!j || y.f < miny)
                    miny = y.f;
                if (!j || y.f > maxy)
                    maxy = y.f;
            }
            if (good && anchor_offset_known && (site == PSU_VA_5D3D51 || site == PSU_VA_586ACD) &&
                large_map_rect(w, h, anchor_offset_active, minx, miny, maxx - minx, maxy - miny, &dx, &dy))
                transform = 29;
            if (WORLD_REFINEMENT && site == PSU_VA_5738E8 &&
                ((const u32*)_AddressOfReturnAddress())[0x50 / 4] == PSU_VA_5B8DA7 && good && anchor_offset_known)
                transform = mission_delta(w, h, anchor_offset_active, minx, miny, maxx, maxy, &dx, &dy);
            if (EXPERIMENT == 8 && isfont && good && anchor_offset_known)
            {
                transform = menu_font_delta(glyph_origin, w, h, anchor_offset_active, minx, miny, maxx, maxy, &dx, &dy);
                if (!transform)
                    transform =
                        hud_font_delta(glyph_outer, w, h, anchor_offset_active, minx, miny, maxx, maxy, &dx, &dy);
            }
            if ((EXPERIMENT == 10 || EXPERIMENT == 11 || (EXPERIMENT == 12 || EXPERIMENT == 13)) && isfont && good &&
                anchor_offset_known)
                transform = coherent_font_delta(glyph_origin, glyph_outer, glyph_menu, w, h, anchor_offset_active, minx,
                                                miny, maxx, maxy, &dx, &dy);
            if ((EXPERIMENT == 12 || EXPERIMENT == 13) && isfont && good && glyph_menu == 2)
            {
                transform = anchor_offset_known
                                ? expanded_top_left(w, h, anchor_offset_active, minx, miny, maxx, maxy, &dx, &dy)
                                : 0;
                if (EXPERIMENT == 13 && !transform && centered_bounds(w, h, minx, miny, maxx, maxy))
                    transform = center_delta(w, h, &dx, &dy);
            }
            if ((EXPERIMENT == 12 || EXPERIMENT == 13) && isfont && good && !transform && glyph_menu != 2)
            {
                /* Message text is classified by its whole owner, not per glyph. */
#if !OWNER_SCOPE
                if (glyph_origin == PSU_TEXT_WRAPPER_INNER_RETURN && glyph_outer == PSU_VA_57BDA5 &&
                    minx > (float)w * .4f && maxx < (float)w * .6f && miny > (float)h * .4f && maxy < (float)h * .6f)
                    transform = center_delta(w, h, &dx, &dy);
                else
#endif
                    if ((expanded_font(glyph_origin, glyph_outer) ||
                         (EXPERIMENT == 13 && glyph_origin == PSU_TEXT_WRAPPER_INNER_RETURN &&
                          (glyph_outer == PSU_VA_5C9014 || glyph_outer == PSU_VA_5C908E ||
                           glyph_outer == PSU_VA_5C90F7 || glyph_outer == PSU_VA_5820E7 ||
                           glyph_outer == PSU_VA_5821E1))) &&
                        anchor_offset_known)
                    transform = expanded_top_left(w, h, anchor_offset_active, minx, miny, maxx, maxy, &dx, &dy);
            }
#if WORLD_LABELS
            if (isfont && good && eligible(w, h))
            {
                if (glyph_origin == PSU_VA_4B7AE1 && glyph_outer == PSU_VA_6485D8)
                {
                    dx = dy = 0;
                    transform = 13;
                }
                else if (glyph_bubble)
                {
                    if (glyph_bubble != 3 ||
                        (glyph_ax <= (float)w && glyph_ay <= (float)h && minx >= glyph_ax - 640 &&
                         maxx <= glyph_ax + 640 && miny >= glyph_ay - 480 && maxy <= glyph_ay + 480))
                    {
                        transform = bubble_delta(w, h, glyph_ax, glyph_ay, &dx, &dy);
                        if (transform && glyph_bubble == 2)
                            transform = 15;
                        if (transform && glyph_bubble == 3)
                            transform = 17;
                        if (transform && glyph_bubble == 4)
                            transform = 19;
                        if (transform && glyph_bubble == 5)
                            transform = 21;
                    }
                }
                else if (WORLD_REFINEMENT && glyph_origin == PSU_TEXT_WRAPPER_INNER_RETURN &&
                         mission_font(glyph_outer) && anchor_offset_known)
                    transform = mission_delta(w, h, anchor_offset_active, minx, miny, maxx, maxy, &dx, &dy);
                else if (!transform && glyph_origin == PSU_TEXT_WRAPPER_INNER_RETURN &&
                         (glyph_outer == PSU_VA_58209E || glyph_outer == PSU_VA_5820E7 ||
                          glyph_outer == PSU_VA_5821E1) &&
                         anchor_offset_known)
                    transform = title_delta(w, h, anchor_offset_active, minx, miny, maxx, maxy, &dx, &dy);
                else if (WORLD_DIALOGUE && !transform && anchor_offset_known)
                    transform = shop_header_delta(shop_header_font(glyph_origin, glyph_outer), w, h,
                                                  anchor_offset_active, minx, miny, maxx, maxy, &dx, &dy);
            }
#endif
#if OWNER_SCOPE
            if (isfont && good && large_map_font(glyph_origin, glyph_outer) && anchor_offset_known &&
                menu_delta(w, h, anchor_offset_active, &dx, &dy))
                transform = 29;
            if (isfont && good && glyph_owner_transform.kind)
            {
                if (glyph_owner_transform.kind == 25)
                    transform = resolve_selectable_glyph(&glyph_owner_transform, transform, w, h, minx, miny, maxx,
                                                         maxy, &dx, &dy);
                else
                    transform = resolve_owner_glyph(&glyph_owner_transform, transform, w, h, &dx, &dy);
            }
#endif
            if (transform && good && (primitive == 1 || (primitive == 0 && WORLD_LABELS &&
                                                       transform == 11 && bubble_site(site) && bubble_valid)))
            {
                if (count * stride <= (sizeof(local_copy) / sizeof(local_copy[0])))
                    copy = local_copy;
                else
                {
                    heap = GetProcessHeap();
                    if (heap)
                        copy = (u32*)HeapAlloc(heap, 0, count * stride * 4);
                }
                if (copy)
                {
                    ui_copy_submission(copy, src, count, stride, transform, dx, dy, w, h);
                }
            }
        }
        if (isfont && good)
            log_font(site, glyph_origin, glyph_enqueue, minx, miny, maxx, maxy, w, h, transform, copy != 0, dx, dy);
        if (raw_samples[i] < 3 || (copy && raw_scaled_samples[i] < 3))
        {
            char line[520], *p = line;
            if (raw_samples[i] < 3)
                raw_samples[i]++;
            if (copy && raw_scaled_samples[i] < 3)
                raw_scaled_samples[i]++;
            p = put(p, line + sizeof(line) - 3, "raw vertices site=");
            p = hex(p, line + sizeof(line) - 3, site);
            p = put(p, line + sizeof(line) - 3, " primitive=");
            p = dec(p, line + sizeof(line) - 3, primitive);
            p = put(p, line + sizeof(line) - 3, " format=");
            p = dec(p, line + sizeof(line) - 3, format);
            p = put(p, line + sizeof(line) - 3, " count=");
            p = dec(p, line + sizeof(line) - 3, count);
            p = put(p, line + sizeof(line) - 3, " bounds_bits=");
            p = hex(p, line + sizeof(line) - 3, floatbits(minx));
            p = put_char(p, line + sizeof(line) - 3, ',');
            p = hex(p, line + sizeof(line) - 3, floatbits(miny));
            p = put_char(p, line + sizeof(line) - 3, ',');
            p = hex(p, line + sizeof(line) - 3, floatbits(maxx));
            p = put_char(p, line + sizeof(line) - 3, ',');
            p = hex(p, line + sizeof(line) - 3, floatbits(maxy));
            p = put(p, line + sizeof(line) - 3, " finite=");
            p = dec(p, line + sizeof(line) - 3, good);
            p = put(p, line + sizeof(line) - 3, " scaled=");
            p = dec(p, line + sizeof(line) - 3, copy != 0);
            p = put(p, line + sizeof(line) - 3, " transform=");
            p = dec(p, line + sizeof(line) - 3, transform);
            if (copy)
            {
                p = put(p, line + sizeof(line) - 3, " output_bits=");
                p = hex(p, line + sizeof(line) - 3,
                        floatbits(ui_display_submission_axis(transform, minx, dx, w, h, 1280.0f)));
                p = put_char(p, line + sizeof(line) - 3, ',');
                p = hex(p, line + sizeof(line) - 3,
                        floatbits(ui_display_submission_axis(transform, miny, dy, w, h, 720.0f)));
                p = put_char(p, line + sizeof(line) - 3, ',');
                p = hex(p, line + sizeof(line) - 3,
                        floatbits(ui_display_submission_axis(transform, maxx, dx, w, h, 1280.0f)));
                p = put_char(p, line + sizeof(line) - 3, ',');
                p = hex(p, line + sizeof(line) - 3,
                        floatbits(ui_display_submission_axis(transform, maxy, dy, w, h, 720.0f)));
            }
            emit("ui", line, p, sizeof(line));
        }
    }
#ifndef HOST_TEST
    if (bcs_runtime && isfont && glyph_outer == PSU_VA_557209 && good)
        bcs_glyph_observe(glyph_current_ptr, (const u32*)(copy ? copy : vertices), count, stride, primitive, transform);
#endif
#ifndef HOST_TEST
    u32 previous_font_scope = fs_native_draw_scope;
    fs_native_draw_scope = isfont && primitive == 1 && count == 4 && format == 2;
#endif
    real_draw(primitive, copy ? copy : vertices, count, depth);
#ifndef HOST_TEST
    fs_native_draw_scope = previous_font_scope;
#endif
    if (copy && copy != local_copy)
        HeapFree(heap, 0, copy);
}
static __declspec(naked) void hook_bubble_raw(void)
{
    __asm {
    pushfd
    pushad
    mov ebp,esp
    sub esp,528
    and esp,-16
    fxsave [esp]
    push dword ptr [ebp+4]
    call capture_bubble
    add esp,4
    fxrstor [esp]
    mov esp,ebp
    popad
    popfd
    jmp hook_raw
    }
}
/* Only TQuestUnitTelop's dimension query uses the reference canvas. Its
   geometry and text are then scaled once at submission. */
static u32 __cdecl hook_telop_size(u32* w, u32* h)
{
    u32 result = ((u32(__cdecl*)(u32*, u32*))PSU_SCREEN_SIZE_WRAPPER)(w, h);
    log_secondary(PSU_QUEST_TITLE_SIZE_RETURN);
    if (eligible(*w, *h))
    {
        *w = 1280;
        *h = 720;
    }
    return result;
}
static __declspec(naked) void hook_font_raw(void)
{
    __asm {
    pushfd
    pushad
    mov ebp,esp
    sub esp,528
    and esp,-16
    fxsave [esp]
    push dword ptr [ebp+4]
    call identify_glyph
    add esp,4
    fxrstor [esp]
    mov esp,ebp
    popad
    popfd
    jmp hook_raw
    }
}
static void __cdecl hook_vertices(u32 primitive, const void* vertices, u32 count, float depth)
{
    u32 format = *(volatile u32*)PSU_VERTEX_FORMAT, w = *(volatile u32*)PSU_SCREEN_WIDTH,
        h = *(volatile u32*)PSU_SCREEN_HEIGHT;
    u32 stride = format == 1 ? 3 : 5, flags = g_draw_flags,
        cat = g_draw_logical   ? 2
              : g_draw_project ? 1
                               : 0,
        i, changed = 0;
    const u32* src = (const u32*)vertices;
    u32* copy = 0;
    HANDLE heap = 0;
    u32 local_copy[8 * 5];
    float minx = 0, miny = 0, maxx = 0, maxy = 0, dx = 0, dy = 0;
    int good = 1, transform = 0;
    Project* q = find_project(g_draw_project);
    int sample;
    if (eligible(w, h))
    {
        if ((EXPERIMENT == 4 || EXPERIMENT == 6) && g_draw_logical)
            transform = 1;
        else if (EXPERIMENT == 6 && q && anchor_delta(q->flags, q->update_site, w, h, &dx, &dy))
            transform = 2;
        else if ((EXPERIMENT == 7 || EXPERIMENT == 8 || EXPERIMENT == 9 || EXPERIMENT == 10 || EXPERIMENT == 11 ||
                  (EXPERIMENT == 12 || EXPERIMENT == 13)) &&
                 q && anchor_offset_known)
            transform = reference_delta(g_draw_site, q->update_site, q->flags, w, h, anchor_offset_active, &dx, &dy);
    }
    if ((EXPERIMENT == 10 || EXPERIMENT == 11 || (EXPERIMENT == 12 || EXPERIMENT == 13)) && q && anchor_offset_known &&
        menu_family(g_draw_site, q->update_site, q->flags))
    {
#if OWNER_SCOPE
        OwnerTransform t;
        if (owner_list_transform(q, w, h, &t))
            transform = owner_transform_delta(&t, w, h, &dx, &dy);
        else
#endif
            transform = menu_delta(w, h, anchor_offset_active, &dx, &dy);
    }
#if RADAR_REFINEMENT
    {
        u32 r[4];
        if (!transform && q && radar_project(g_draw_site, q->update_site, flags) && anchor_offset_known &&
            radar_small() && radar_current_rect(w, h, r))
            transform = radar_delta(w, h, anchor_offset_active, &dx, &dy);
        if (!transform && q && g_draw_site == PSU_VA_493707 && flags == 0x10000004 &&
            q->update_site == PSU_LARGE_MAP_COMPASS_RETURN && anchor_offset_known &&
            menu_delta(w, h, anchor_offset_active, &dx, &dy))
            transform = 29;
    }
#endif
#if WORLD_DIALOGUE
    /* Render policy must not depend on whether the diagnostic budget remains.
       Evaluate the parent-scoped arrow transform before sample gating. */
    if (!transform && q)
        transform = levelup_delta(g_draw_site, q->update_site, flags, q->levelup_valid, w, h, q->levelup_w,
                                  q->levelup_h, q->levelup_x, q->levelup_y, &dx, &dy);
    if (!transform && q)
        transform = next_page_delta(g_draw_site, q->update_site, flags, q->dialogue_arrow, w, h, q->dialogue_x,
                                    q->dialogue_y, &dx, &dy);
#endif
    if (!transform && q && g_draw_site == PSU_CREATE_DRAW_SITE)
    {
#if OWNER_SCOPE
        OwnerTransform t;
        if (creation_project_matches(g_draw_site, q->update_site, flags) &&
            owner_creation_transform(g_draw_project, 20, w, h, &t))
            transform = owner_transform_delta(&t, w, h, &dx, &dy);
#else
        float ax, ay;
        if (creation_current_anchor(g_draw_project, &ax, &ay))
            transform = creation_project_delta(g_draw_site, q->update_site, flags, w, h, ax, ay, &dx, &dy);
#endif
    }
#if OWNER_SCOPE
    if (!transform)
        transform = aux_status_panel_delta(q, g_draw_site, flags, w, h, &dx, &dy);
    if (!transform && q && !flags && g_draw_site == PSU_LIST_WINDOW_DRAW_SITE)
    {
        OwnerTransform t;
        if (owner_job_transform(q, w, h, &t))
            transform = owner_transform_delta(&t, w, h, &dx, &dy);
    }
    if (!transform && q && !flags && g_draw_site == PSU_GENERIC_WINDOW_DRAW_SITE)
    {
        OwnerTransform t;
        if (owner_compare_transform(q, w, h, &t))
            transform = owner_transform_delta(&t, w, h, &dx, &dy);
    }
    if (!transform && q)
        transform = choice_cursor_delta(q, g_draw_site, flags, w, h, &dx, &dy);
    if (!transform && owner_scope.kind == 28 && !flags && g_draw_site == PSU_GENERIC_WINDOW_DRAW_SITE &&
        g_draw_project == message_scope_project)
        transform = owner_transform_delta(&owner_scope, w, h, &dx, &dy);
    if (!transform && (owner_scope.kind == 26 || owner_scope.kind == 33) &&
        g_draw_site == PSU_GENERIC_WINDOW_DRAW_SITE && g_draw_project == message_scope_project && !flags)
        transform = owner_transform_delta(&owner_scope, w, h, &dx, &dy);
    if (!transform && owner_scope.kind==35 && task_project_matches(task_scope_vt,g_draw_project,g_draw_site,flags,g_draw_logical))
        transform=owner_transform_delta(&owner_scope,w,h,&dx,&dy);
    if (owner_scope.kind==34 && message_scope_project && g_draw_project==message_scope_project && !flags && !g_draw_logical)
        transform=owner_transform_delta(&owner_scope,w,h,&dx,&dy);
    if (!transform && q)
    {
        OwnerTransform t;
        if (owner_lobby_transform(q, g_draw_site, w, h, &t))
            transform = owner_transform_delta(&t, w, h, &dx, &dy);
    }
    if (!transform && g_draw_site == PSU_RANK_DRAW_SITE)
    {
        OwnerTransform t;
        if (owner_project_transform(q, w, h, &t))
            transform = owner_transform_delta(&t, w, h, &dx, &dy);
    }
#endif
    /* Expanded profile applies the same bounded domain to all verified generic owner update paths below. */
    union
    {
        u32 u;
        float f;
    } x, y;
    if (!vertices || !count || count > 16384 || (format != 1 && format != 2) || primitive != 1)
    {
        real_draw(primitive, vertices, count, depth);
        return;
    }
    sample = csd_sample_take(g_draw_site, q ? q->update_site : 0, flags, cat, g_draw_project);
    if (sample || transform || (WORLD_DIALOGUE && q && shop_header_side(g_draw_site, q->update_site, flags)) ||
        (WORLD_REFINEMENT && q && flags == 0 && mission_project(g_draw_site, q->update_site)) ||
        (WORLD_LABELS && g_draw_site == PSU_VA_581F65 && q && q->update_site == PSU_VA_581F09 && flags == 0x80000004) ||
        ((EXPERIMENT == 12 || EXPERIMENT == 13) && q && flags == 0 &&
         (expanded_panel(g_draw_site, q->update_site, q->vtable, q->selectable) ||
          (g_draw_site == PSU_GENERIC_WINDOW_DRAW_SITE && q->update_site == PSU_VA_5736B6) ||
          (EXPERIMENT == 13 && centered_family(g_draw_site, q->update_site, q->vtable, q->selectable)))))
    {
        for (i = 0; i < count; i++)
        {
            x.u = src[i * stride];
            y.u = src[i * stride + 1];
            if ((x.u & 0x7f800000) == 0x7f800000 || (y.u & 0x7f800000) == 0x7f800000)
            {
                good = 0;
                break;
            }
            if (i == 0 || x.f < minx)
                minx = x.f;
            if (i == 0 || x.f > maxx)
                maxx = x.f;
            if (i == 0 || y.f < miny)
                miny = y.f;
            if (i == 0 || y.f > maxy)
                maxy = y.f;
        }
        if ((EXPERIMENT == 12 || EXPERIMENT == 13) && good && !transform && q && flags == 0
#if OWNER_SCOPE
            && !message_class(q->vtable)
#endif
        )
        {
            if (g_draw_site == PSU_GENERIC_WINDOW_DRAW_SITE && q->update_site == PSU_VA_5736B6 &&
                minx > (float)w * .4f && maxx < (float)w * .6f && miny > (float)h * .4f && maxy < (float)h * .6f)
                transform = center_delta(w, h, &dx, &dy);
            else if (EXPERIMENT == 13 && centered_family(g_draw_site, q->update_site, q->vtable, q->selectable) &&
                     centered_bounds(w, h, minx, miny, maxx, maxy))
                transform = center_delta(w, h, &dx, &dy);
            else if ((expanded_panel(g_draw_site, q->update_site, q->vtable, q->selectable) ||
                      (EXPERIMENT == 13 && g_draw_site == PSU_CURSOR_DRAW_SITE &&
                       q->update_site == PSU_CURSOR_UPDATE_RETURN && q->selectable)) &&
                     anchor_offset_known)
                transform = expanded_top_left(w, h, anchor_offset_active, minx, miny, maxx, maxy, &dx, &dy);
        }
        if (WORLD_REFINEMENT && good && !transform && q && flags == 0 && mission_project(g_draw_site, q->update_site) &&
            anchor_offset_known)
            transform = mission_delta(w, h, anchor_offset_active, minx, miny, maxx, maxy, &dx, &dy);
        if (WORLD_LABELS && good && !transform && q && g_draw_site == PSU_VA_581F65 &&
            q->update_site == PSU_VA_581F09 && flags == 0x80000004 && anchor_offset_known)
        {
            transform = expanded_top_left(w, h, anchor_offset_active, minx, miny, maxx, maxy, &dx, &dy);
            if (!transform)
                transform = title_delta(w, h, anchor_offset_active, minx, miny, maxx, maxy, &dx, &dy);
        }
#if WORLD_DIALOGUE
        if (good && !transform && q && anchor_offset_known)
            transform = shop_header_delta(shop_header_side(g_draw_site, q->update_site, flags), w, h,
                                          anchor_offset_active, minx, miny, maxx, maxy, &dx, &dy);
#endif
        if (transform && good)
        {
            if (count * stride <= (sizeof(local_copy) / sizeof(local_copy[0])))
                copy = local_copy;
            else
            {
                heap = GetProcessHeap();
                if (heap)
                    copy = (u32*)HeapAlloc(heap, 0, count * stride * 4);
            }
            if (copy)
            {
                ui_copy_submission(copy, src, count, stride, transform, dx, dy, w, h);
                if(transform==33) wide_message_map_panel(copy,src,count,stride,w,h);
                changed = 1;
            }
        }
        if (sample)
        {
            char line[520], *p = line;
            announce();
            p = put(p, line + sizeof(line) - 3, "CSD vertices site=");
            p = hex(p, line + sizeof(line) - 3, g_draw_site);
            p = put(p, line + sizeof(line) - 3, " project=");
            p = hex(p, line + sizeof(line) - 3, g_draw_project);
            p = put(p, line + sizeof(line) - 3, " flags=");
            p = hex(p, line + sizeof(line) - 3, flags);
            p = put(p, line + sizeof(line) - 3, " update_return=");
            p = hex(p, line + sizeof(line) - 3, q ? q->update_site : 0);
            p = put(p, line + sizeof(line) - 3, " format=");
            p = dec(p, line + sizeof(line) - 3, format);
            p = put(p, line + sizeof(line) - 3, " count=");
            p = dec(p, line + sizeof(line) - 3, count);
            p = put(p, line + sizeof(line) - 3, " bounds_bits=");
            p = hex(p, line + sizeof(line) - 3, floatbits(minx));
            p = put_char(p, line + sizeof(line) - 3, ',');
            p = hex(p, line + sizeof(line) - 3, floatbits(miny));
            p = put_char(p, line + sizeof(line) - 3, ',');
            p = hex(p, line + sizeof(line) - 3, floatbits(maxx));
            p = put_char(p, line + sizeof(line) - 3, ',');
            p = hex(p, line + sizeof(line) - 3, floatbits(maxy));
            p = put(p, line + sizeof(line) - 3, " finite=");
            p = dec(p, line + sizeof(line) - 3, good);
            p = put(p, line + sizeof(line) - 3, " scaled=");
            p = dec(p, line + sizeof(line) - 3, changed);
            p = put(p, line + sizeof(line) - 3, " transform=");
            p = dec(p, line + sizeof(line) - 3, transform);
            p = put(p, line + sizeof(line) - 3, " rebase_bits=");
            p = hex(p, line + sizeof(line) - 3, floatbits(dx));
            p = put_char(p, line + sizeof(line) - 3, ',');
            p = hex(p, line + sizeof(line) - 3, floatbits(dy));
            if (changed)
            {
                p = put(p, line + sizeof(line) - 3, " output_bits=");
                p = hex(p, line + sizeof(line) - 3,
                        floatbits(ui_display_submission_axis(transform, minx, dx, w, h, 1280.0f)));
                p = put_char(p, line + sizeof(line) - 3, ',');
                p = hex(p, line + sizeof(line) - 3,
                        floatbits(ui_display_submission_axis(transform, miny, dy, w, h, 720.0f)));
                p = put_char(p, line + sizeof(line) - 3, ',');
                p = hex(p, line + sizeof(line) - 3,
                        floatbits(ui_display_submission_axis(transform, maxx, dx, w, h, 1280.0f)));
                p = put_char(p, line + sizeof(line) - 3, ',');
                p = hex(p, line + sizeof(line) - 3,
                        floatbits(ui_display_submission_axis(transform, maxy, dy, w, h, 720.0f)));
            }
            emit("ui", line, p, sizeof(line));
        }
    }
    real_draw(primitive, copy ? copy : vertices, count, depth);
    if (copy && copy != local_copy)
        HeapFree(heap, 0, copy);
}
static __declspec(noinline) u32 __cdecl log_mode(u32 mode)
{
    u32 w = *(volatile u32*)PSU_SCREEN_WIDTH, h = *(volatile u32*)PSU_SCREEN_HEIGHT, effective = mode;
    char line[180], *p = line;
    /* Only unsupported, larger, rounded 16:9 resolutions. No global size changes. */
    if (EXPERIMENT != 5 && EXPERIMENT != 7 && EXPERIMENT != 8 && EXPERIMENT != 9 && EXPERIMENT != 10 &&
        EXPERIMENT != 11 && EXPERIMENT != 12 && EXPERIMENT != 13 && FORCE_WIDE && mode == 23 && eligible(w, h))
        effective = 28;
    if (EXPERIMENT == 1)
    {
        if (effective == 28 && eligible(w, h))
            patch_tables(w, h);
        else if (table_last_w)
            patch_tables(1280, 720);
    }
    if (mode_last != effective)
    {
        mode_last = effective;
        announce();
        p = put(p, line + sizeof(line) - 3, "mode requested=");
        p = dec(p, line + sizeof(line) - 3, mode);
        p = put(p, line + sizeof(line) - 3, " effective=");
        p = dec(p, line + sizeof(line) - 3, effective);
        p = put(p, line + sizeof(line) - 3, " size=");
        p = dec(p, line + sizeof(line) - 3, w);
        p = put_char(p, line + sizeof(line) - 3, 'x');
        p = dec(p, line + sizeof(line) - 3, h);
        emit("ui", line, p, sizeof(line));
    }
    return effective;
}
