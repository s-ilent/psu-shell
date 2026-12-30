static int patch_menu_tail(void)
{
    static const u8 sig[] = PSU_SIGNATURE_MENU_TAIL;
    u8 bytes[6];
    u32 site = PSU_MENU_VIRTUAL_TAIL_SITE, i, delta = (u32)hook_menu_scope - site - 5;
    if (!match(site, sig, 6))
        return 0;
    bytes[0] = 0xe9;
    bytes[5] = 0x90;
    for (i = 0; i < 4; i++)
        bytes[i + 1] = (u8)(delta >> (8 * i));
    return stage_patch(site, bytes, 6);
}
static int verify_list_icon_inline(void)
{
    static const struct
    {
        u32 va, n;
        u8 bytes[32];
    } guards[] = PSU_LIST_INLINE_GUARDS;
    u32 i;
    for (i = 0; i < COUNT(guards); ++i)
        if (!match(guards[i].va, guards[i].bytes, guards[i].n))
            return 0;
    return 1;
}
static int verify_list_direct(void)
{
    static const struct
    {
        u32 va, n;
        u8 bytes[32];
    } guards[] = PSU_LIST_DIRECT_GUARDS;
    u32 i;
    for (i = 0; i < COUNT(guards); ++i)
        if (!match(guards[i].va, guards[i].bytes, guards[i].n))
            return 0;
    return 1;
}
static int stage_list_icon_inline(void)
{
    static const u32 sites[] = PSU_LIST_INLINE_SITES;
    u32 i;
    for (i = 0; i < COUNT(sites); ++i)
    {
        u8 bytes[6] = {0xe8, 0, 0, 0, 0, 0x90};
        encode_u32(bytes + 1, (u32)hook_list_icon_inline - sites[i] - 5);
        if (!stage_patch(sites[i], bytes, COUNT(bytes)))
            return 0;
    }
    return 1;
}
#if OWNER_SCOPE
static int verify_aux_status(void)
{
    static const struct { u32 va, n; u8 bytes[32]; } guards[] = PSU_AUX_STATUS_GUARDS;
    u32 i;
    for (i = 0; i < COUNT(guards); ++i)
        if (!match(guards[i].va, guards[i].bytes, guards[i].n))
            return 0;
    return 1;
}
static int stage_aux_status(void)
{
    if (!patch_pointer(PSU_AUX_ITEM_VTABLE + 8, PSU_AUX_DETAIL_TEXT, (u32)hook_aux_detail_text) ||
        !patch_pointer(PSU_AUX_PLAYER_VTABLE + 8, PSU_AUX_DETAIL_TEXT, (u32)hook_aux_detail_text) ||
        !patch_pointer(PSU_AUX_PRODUCT_VTABLE + 8, PSU_AUX_DETAIL_TEXT, (u32)hook_aux_detail_text))
        return 0;
#if ICON_QUEUE_SCOPE
    if (!patch_pointer(PSU_AUX_ITEM_VTABLE + 0x10, PSU_AUX_DETAIL_DRAW, (u32)hook_aux_detail_draw) ||
        !patch_pointer(PSU_AUX_PRODUCT_VTABLE + 0x10, PSU_AUX_DETAIL_DRAW, (u32)hook_aux_detail_draw))
        return 0;
#endif
    return 1;
}
static int verify_job_status(void)
{
    static const struct { u32 va, n; u8 bytes[32]; } guards[] = PSU_JOB_STATUS_GUARDS;
    u32 i;
    for (i = 0; i < COUNT(guards); ++i)
        if (!match(guards[i].va, guards[i].bytes, guards[i].n))
            return 0;
    return 1;
}
static int verify_compare(void)
{
    static const struct { u32 va, n; u8 bytes[32]; } guards[] = PSU_COMPARE_GUARDS;
    u32 i;
    for (i = 0; i < COUNT(guards); ++i)
        if (!match(guards[i].va, guards[i].bytes, guards[i].n))
            return 0;
    return 1;
}
static int stage_compare(void)
{
    return patch_pointer(PSU_COMPARE_VTABLE + 8, PSU_COMPARE_TEXT_METHOD, (u32)hook_compare_text);
}
static int verify_extra_status(void)
{
    static const struct
    {
        u32 va, n;
        u8 bytes[32];
    } guards[] = PSU_EXTRA_STATUS_GUARDS;
    u32 i;
    for (i = 0; i < COUNT(guards); ++i)
        if (!match(guards[i].va, guards[i].bytes, guards[i].n))
            return 0;
    return 1;
}
/* The native state gate and panel draw stay in place. Replace only the
   complete final virtual tail transfer; the original slots stay intact. */
static int stage_status_text_dispatch(void)
{
    static const u8 sig[] = PSU_STATUS_TEXT_DISPATCH_SIG;
    u8 bytes[6] = {0xe9, 0, 0, 0, 0, 0x90};
    u32 site = PSU_STATUS_TEXT_DISPATCH + 8;
    encode_u32(bytes + 1, (u32)hook_status_text_dispatch - site - 5);
    return match(PSU_STATUS_TEXT_DISPATCH, sig, COUNT(sig)) && stage_patch(site, bytes, COUNT(bytes));
}
#if ICON_QUEUE_SCOPE
static int stage_status_graphics_dispatch(void)
{
    static const u8 sig[] = PSU_STATUS_ICON_DISPATCH_SIG;
    u8 bytes[6] = {0xe9, 0, 0, 0, 0, 0x90};
    u32 site = PSU_STATUS_ICON_DISPATCH + 5;
    encode_u32(bytes + 1, (u32)hook_status_draw_dispatch - site - 5);
    return match(PSU_STATUS_ICON_DISPATCH, sig, COUNT(sig)) && stage_patch(site, bytes, COUNT(bytes));
}
#endif
#endif
#include "ui_trace_install.inc"
/* Optional scene projection shares the UI owner: its cache call is also
   a verified dependency of the radar projection adapter. */
static int verify_scene_camera(void)
{
    static const struct
    {
        u32 va, n;
        u8 bytes[32];
    } guards[] = PSU_SCENE_GUARDS;
    u32 i;
    for (i = 0; i < COUNT(guards); i++)
        if (!match(guards[i].va, guards[i].bytes, guards[i].n))
            return 0;
    return check_call(PSU_SCENE_PROJECTION_CALL, PSU_SCENE_PROJECTION_BUILDER);
}
static int stage_scene_camera(void)
{
    u8 copy[6] = {0xe8, 0, 0, 0, 0, 0x90}, publish[7] = {0xe8, 0, 0, 0, 0, 0x90, 0x90};
    encode_u32(copy + 1, (u32)hook_scene_copy_dirty - PSU_SCENE_COPY_DIRTY_SITE - 5);
    encode_u32(publish + 1, (u32)hook_scene_publish - PSU_SCENE_PUBLISH_SITE - 5);
    return patch_call(PSU_SCENE_PROJECTION_CALL, (u32)hook_scene_projection) &&
           stage_patch(PSU_SCENE_COPY_DIRTY_SITE, copy, COUNT(copy)) &&
           stage_patch(PSU_SCENE_PUBLISH_SITE, publish, COUNT(publish));
}
/* B verifies and owns its own active-camera publication call when enabled.
   Split the surrounding guard rather than claiming a dependency on B's write. */
static int verify_scene_camera_live(int highfps)
{
    static const u8 head[] = PSU_SCENE_MANAGER_HEAD_SIG, mid[] = PSU_SCENE_MANAGER_MID_SIG,
                    tail[] = PSU_SCENE_MANAGER_TAIL_SIG;
    static const u8 rebuild_head[] = PSU_SCENE_REBUILD_HEAD_SIG, rebuild_mid[] = PSU_SCENE_REBUILD_MID_SIG;
    return match(PSU_SCENE_REFRESH_SITE, head, COUNT(head)) &&
           match(PSU_SCENE_REFRESH_SITE + 32, mid, COUNT(mid)) &&
           match(PSU_SCENE_APPLY_CALL + 5, tail, COUNT(tail)) &&
           check_u32(PSU_SCENE_MANAGER_SLOT, PSU_SCENE_REFRESH_SITE) &&
           match(PSU_SCENE_REBUILD_TARGET, rebuild_head, COUNT(rebuild_head)) &&
           match(PSU_SCENE_REBUILD_TARGET + 32, rebuild_mid, COUNT(rebuild_mid)) &&
           (highfps || check_call(PSU_SCENE_APPLY_CALL, PSU_SCENE_APPLY_TARGET));
}
static int stage_scene_camera_live(void)
{
    return patch_call(PSU_SCENE_REFRESH_SITE, (u32)hook_scene_refresh);
}
static int prepare_ui(void)
{
    u32 i, nr = 0, nd = 0, ng = 0;
    if (!ui_sites_sorted(raw_sites, COUNT(raw_sites)) || !ui_sites_sorted(root_sites, COUNT(root_sites)))
        return -1;
    if (!prepare_ui_trace_sites(0))
        return -1;
    for (i = 0; i < COUNT(root_sites); i++)
        if (!check_call(root_sites[i], g_draw_root))
            return -1;
    for (i = 0; i < COUNT(raw_sites); i++)
        if (!check_call(raw_sites[i], (u32)real_draw))
            return -1;
    for (i = 0; i < COUNT(glyph_sites); i++)
        if (!check_call(glyph_sites[i], glyph_target))
            return -1;
    for (i = 0; i < COUNT(wrapper_returns); i++)
        if (!check_call(wrapper_returns[i] - 5, PSU_TEXT_WRAPPER))
            return -1;
    if (!check_call(PSU_MODE_CLASSIFICATION_SITE, g_mode) || !check_call(PSU_CSD_CANVAS_SITE, g_canvas) ||
        !check_call(PSU_VA_493707, g_draw_root) || !check_call(PSU_CSD_VERTEX_SITE, (u32)real_draw))
        return -1;
    {
        static const u8 draw_sig[] = PSU_SIGNATURE_DRAW;
        static const u8 root_sig[] = PSU_SIGNATURE_ROOT;
        if (!match((u32)real_draw, draw_sig, COUNT(draw_sig)) || !match(g_draw_root, root_sig, COUNT(root_sig)))
            return -1;
    }
    /* CProject lifetime dependencies. */
    if (!check_u32(PSU_CSD_PROJECT_VTABLE, PSU_CSD_PROJECT_DELETE) ||
        !check_call(PSU_CSD_PROJECT_DESTROY_CALL, PSU_CSD_PROJECT_DESTRUCT) || !check_call(0x493521, 0x493310))
        return -1;
    {
        static const u8 sig[] = PSU_CSD_LIFETIME_DELETE_SIG;
        if (!match(PSU_CSD_LIFETIME_DELETE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_CSD_LIFETIME_DELETE_RETURN_SIG;
        if (!match(PSU_CSD_LIFETIME_DELETE_RETURN, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_CSD_LIFETIME_BODY_SIG;
        if (!match(PSU_CSD_LIFETIME_BODY, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_CSD_LIFETIME_BODY_RETURN_SIG;
        if (!match(PSU_CSD_LIFETIME_BODY_RETURN, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_CSD_LIFETIME_CONSTRUCTOR_SIG;
        if (!match(PSU_CSD_LIFETIME_CONSTRUCTOR, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_CSD_LIFETIME_ALLOCATE_SIG;
        if (!match(PSU_CSD_LIFETIME_ALLOCATE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_CSD_LIFETIME_PUBLISH_SIG;
        if (!match(PSU_CSD_LIFETIME_PUBLISH, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_CSD_LIFETIME_WRAPPER_RELEASE_SIG;
        if (!match(PSU_CSD_LIFETIME_WRAPPER_RELEASE, sig, COUNT(sig)))
            return -1;
    }
    /* End CProject lifetime dependencies. */
    {
        static const u8 canvas_sig[] = PSU_SIGNATURE_CANVAS;
        if (!match(g_canvas, canvas_sig, COUNT(canvas_sig)))
            return -1;
    }
    if (EXPERIMENT == 1 && (!check_u32((PSU_MODE_SCALE_TABLE + 28 * 8), 0x40000000) ||
                            !check_u32((PSU_MODE_SCALE_TABLE_Y + 28 * 8), 0x3fc00000) ||
                            !check_u32((PSU_MODE_INVERSE_TABLE + 28 * 8), 0x3f000000) ||
                            !check_u32((PSU_MODE_INVERSE_TABLE_Y + 28 * 8), 0x3f2aaaab)))
        return -1;
    if (EXPERIMENT == 10 || EXPERIMENT == 11 || (EXPERIMENT == 12 || EXPERIMENT == 13))
    {
        static const u8 sig[] = PSU_SIGNATURE_MENU_TAIL;
        if (!match(PSU_MENU_VIRTUAL_TAIL_SITE, sig, 6) || !check_call(PSU_VA_5BBC4A, PSU_CSD_UPDATE) ||
            !check_call(PSU_VA_5B3D77, PSU_CSD_UPDATE))
            return -1;
        for (i = 0; i < COUNT(menu_outer); i++)
            if (!check_call(menu_outer[i] - 5, PSU_TEXT_WRAPPER))
                return -1;
        for (i = 0; i < COUNT(menu_direct); i++)
            if (!check_call(menu_direct[i] - 5, PSU_TEXT_LAYOUT))
                return -1;
    }
    if ((EXPERIMENT == 12 || EXPERIMENT == 13))
    {
        static const u32 extra_fonts[] = {PSU_VA_5B1A39, PSU_VA_59C19D, PSU_VA_58209E, PSU_VA_5C8FE2, PSU_VA_5C904B};
        for (i = 0; i < COUNT(extra_fonts); i++)
            if (!check_call(extra_fonts[i] - 5, PSU_TEXT_WRAPPER))
                return -1;
        if (!check_call(PSU_VA_572B5F, PSU_SAFE_AREA_OFFSET) || !check_call(PSU_VA_59C078, PSU_CSD_UPDATE) ||
            !check_call(PSU_VA_59BFA6, PSU_CSD_UPDATE) || !check_call(PSU_VA_581F04, PSU_CSD_UPDATE) ||
            !check_u32((PSU_VT_SAVE_WINDOW + 0x10), PSU_VA_573780))
            return -1;
        static const u8 pro[] = PSU_SIGNATURE_SELECTABLE_PROLOGUE;
        static const u32 vt[] = {PSU_VA_8B769C, PSU_VA_8B7F5C, PSU_VA_8B85F4,
                                 PSU_VA_8B8784, PSU_VA_8BBD0C, PSU_VA_8BBEC4};
        if (!match(PSU_VA_5763A0, pro, COUNT(pro)) || !check_call(PSU_VA_57DE93, PSU_VA_5763A0) ||
            !check_call(PSU_VA_573D16, PSU_CSD_UPDATE))
            return -1;
        for (i = 0; i < COUNT(vt); i++)
            if (!check_u32((vt[i] + 0xc8), PSU_VA_573CA0) || !check_u32((vt[i] + 0x10), PSU_VA_57DF30))
                return -1;
    }
    if (EXPERIMENT == 13)
    {
        if (!check_call(PSU_LIST_ICON_ENQUEUE_SITE, PSU_ICON_ENQUEUE) || !check_call(PSU_VA_57E094, PSU_VA_576C30) ||
            !verify_list_icon_inline() || !verify_list_direct() ||
            !check_call(PSU_VA_57DF1D, PSU_VA_574EB0) || !check_call(PSU_VA_574F0E, PSU_CSD_UPDATE) ||
            !check_call(PSU_VA_5C900F, PSU_VA_567300) || !check_call(PSU_VA_5C9089, PSU_VA_567300) ||
            !check_call(PSU_VA_5C90F2, PSU_VA_567340) || !check_call(PSU_VA_5820E2, PSU_VA_567340) ||
            !check_call(PSU_VA_5821DC, PSU_VA_567300))
            return -1;
    }
    if (WORLD_LABELS && (!check_call(PSU_VA_584E30, PSU_TEXT_WRAPPER) || !check_call(PSU_VA_584F57, PSU_TEXT_WRAPPER) ||
                         !check_call(PSU_VA_6485D3, PSU_VA_4B7AA0) || !check_call(PSU_VA_4B7ADC, PSU_TEXT_LAYOUT)))
        return -1;
    if (WORLD_LABELS)
    {
        {
            static const u8 sig[] = PSU_TELOP_648482_SIG;
            if (!match(PSU_TELOP_648482_SITE, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_TELOP_64849A_SIG;
            if (!match(PSU_TELOP_64849A_SITE, sig, COUNT(sig)))
                return -1;
        }
        if (!check_u32(PSU_TELOP_INV_W_SITE, PSU_TELOP_INV_W_BITS))
            return -1;
        if (!check_u32(PSU_TELOP_INV_H_SITE, PSU_TELOP_INV_H_BITS))
            return -1;
        if (!check_u32(PSU_TELOP_ANCHOR_X_SITE, PSU_TELOP_ANCHOR_X_BITS))
            return -1;
        if (!check_u32(PSU_TELOP_ANCHOR_Y_SITE, PSU_TELOP_ANCHOR_Y_BITS))
            return -1;
        if (!check_u32(PSU_TELOP_TEXT_Y_SITE, PSU_TELOP_TEXT_Y_BITS))
            return -1;
    }
#if WORLD_DIALOGUE
    {
        static const u8 font_prologue[] = {0x81, 0xec, 0xe4, 0, 0, 0};
        if (!match(PSU_TEXT_LAYOUT, font_prologue, COUNT(font_prologue)) ||
            !check_call(PSU_NESTED_TEXT_RETURN - 5, PSU_TEXT_LAYOUT) ||
            !check_call(PSU_NEXT_PAGE_UPDATE_RETURN - 5, PSU_CSD_UPDATE) ||
            !check_call(PSU_NEXT_PAGE_DRAW_SITE, PSU_CSD_DRAW_PROJECT) ||
            !check_call(PSU_BUBBLE_PROJECT_SITE, PSU_BUBBLE_PROJECT_METHOD))
            return -1;
        {
            static const u32 parents[] = {PSU_CREATE_TEXT_RETURN_A, PSU_CREATE_TEXT_RETURN_B, PSU_CREATE_TEXT_RETURN_C,
                                          PSU_CREATE_TEXT_RETURN_CENTERED};
            for (i = 0; i < COUNT(parents); i++)
                if (!check_call(parents[i] - 5, PSU_VA_4B7A60))
                    return -1;
        }
        if (!check_u32((PSU_NEXT_PAGE_VTABLE + 4), PSU_NEXT_PAGE_UPDATE_METHOD) ||
            !check_u32((PSU_NEXT_PAGE_VTABLE + 0x10), PSU_NEXT_PAGE_DRAW_METHOD))
        {
            plan_note_failure(PSU_NEXT_PAGE_VTABLE);
            return -1;
        }
    }
#endif
    if (WORLD_REFINEMENT &&
        (!check_call(PSU_BUBBLE_NAME_TEXT_SITE, PSU_TEXT_WRAPPER) ||
         !check_call(PSU_MOVE_ANCHOR_CAPTURE_SITE, PSU_MOVE_FONT_CHECK) || !check_call(PSU_VA_50BA93, PSU_VA_4B7A60) ||
         !check_call(PSU_VA_4B7A8F, PSU_TEXT_LAYOUT) || !check_call(PSU_VA_5B8DA2, PSU_VA_573870)))
        return -1;
#if RADAR_REFINEMENT
    {
        static const u8 vs[] = PSU_RADAR_VIEWPORT_SIGNATURE, ms[] = PSU_RADAR_MODE_SIGNATURE,
                        fs[] = PSU_RADAR_FRAME_SIGNATURE;
        if (!match(PSU_RADAR_CLEAR_VIEWPORT_SITE, vs, 6) || !match(PSU_RADAR_CAMERA_MODE_LOAD, ms, 5) ||
            !match(PSU_LARGE_MAP_MODE_LOAD, ms, 5) || !match(PSU_RADAR_FRAME_UPDATE_METHOD, fs, 6))
            return -1;
        if (!check_u32(PSU_RADAR_FRAME_UPDATE_SLOT, PSU_RADAR_FRAME_UPDATE_METHOD))
        {
            plan_note_failure(PSU_RADAR_FRAME_UPDATE_SLOT);
            return -1;
        }
        if (!check_u32(PSU_RADAR_MANAGER_VTABLE, 0x59d570) || !check_u32(PSU_RADAR_FRAME_VTABLE, 0x59dff0))
            return -1;
        {
            static const u8 sig[] = PSU_RADAR_OWNER_59D435_SIG;
            if (!match(PSU_RADAR_OWNER_59D435_SITE, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_RADAR_OWNER_59D45C_SIG;
            if (!match(PSU_RADAR_OWNER_59D45C_SITE, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_RADAR_OWNER_59D477_SIG;
            if (!match(PSU_RADAR_OWNER_59D477_SITE, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_RADAR_OWNER_59DEE6_SIG;
            if (!match(PSU_RADAR_OWNER_59DEE6_SITE, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_RADAR_OWNER_59E061_SIG;
            if (!match(PSU_RADAR_OWNER_59E061_SITE, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_RADAR_OWNER_59D5C7_SIG;
            if (!match(PSU_RADAR_OWNER_59D5C7_SITE, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_RADAR_OWNER_59D60B_SIG;
            if (!match(PSU_RADAR_OWNER_59D60B_SITE, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_RADAR_OWNER_5D5460_SIG;
            if (!match(PSU_RADAR_OWNER_5D5460_SITE, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_RADAR_OWNER_5D52C0_SIG;
            if (!match(PSU_RADAR_OWNER_5D52C0_SITE, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_RADAR_OWNER_5D6100_SIG;
            if (!match(PSU_RADAR_OWNER_5D6100_SITE, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_RADAR_OWNER_5D2CB0_SIG;
            if (!match(PSU_RADAR_OWNER_5D2CB0_SITE, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_RADAR_OWNER_5D52F0_SIG;
            if (!match(PSU_RADAR_OWNER_5D52F0_SITE, sig, COUNT(sig)))
                return -1;
        }
        if (ui_scale_percent != 100 || feature_enabled(FEATURE_LIVE_UI_TEST) || scene_camera_aspect_requested())
        {
            if (!check_call(PSU_LARGE_MAP_CAMERA_CALL, PSU_LARGE_MAP_CAMERA_UPDATE) ||
                !check_call(PSU_LARGE_MAP_ENTRY_CALL, PSU_LARGE_MAP_CAMERA_SETTER))
                return -1;
            if (!check_u32(PSU_RADAR_CAMERA_WRAPPER_VTABLE, 0x4885b0) ||
                !check_u32(PSU_RADAR_CAMERA_CORE_VTABLE, 0x489ac0))
                return -1;
            {
                static const u8 sig[] = PSU_RADAR_CACHE_489AE0_SIG;
                if (!match(PSU_RADAR_CACHE_489AE0_SITE, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_RADAR_CACHE_489B00_SIG;
                if (!match(PSU_RADAR_CACHE_489B00_SITE, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_RADAR_CACHE_489B20_SIG;
                if (!match(PSU_RADAR_CACHE_489B20_SITE, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_RADAR_CACHE_489B40_SIG;
                if (!match(PSU_RADAR_CACHE_489B40_SITE, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_RADAR_CACHE_4896D0_SIG;
                if (!match(PSU_RADAR_CACHE_4896D0_SITE, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_RADAR_CACHE_4896F0_SIG;
                if (!match(PSU_RADAR_CACHE_4896F0_SITE, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_RADAR_CACHE_489710_SIG;
                if (!match(PSU_RADAR_CACHE_489710_SITE, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_RADAR_CACHE_489720_SIG;
                if (!match(PSU_RADAR_CACHE_489720_SITE, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_RADAR_CACHE_489740_SIG;
                if (!match(PSU_RADAR_CACHE_489740_SITE, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_RADAR_CACHE_489760_SIG;
                if (!match(PSU_RADAR_CACHE_489760_SITE, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_RADAR_CACHE_489780_SIG;
                if (!match(PSU_RADAR_CACHE_489780_SITE, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_RADAR_CACHE_5D49BC_SIG;
                if (!match(PSU_RADAR_CACHE_5D49BC_SITE, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_RADAR_CACHE_5D49DC_SIG;
                if (!match(PSU_RADAR_CACHE_5D49DC_SITE, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_RADAR_CACHE_488547_SIG;
                if (!match(PSU_RADAR_CACHE_488547_SITE, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_RADAR_CACHE_5D55BC_SIG;
                if (!match(PSU_RADAR_CACHE_5D55BC_SITE, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_RADAR_CACHE_5D55DC_SIG;
                if (!match(PSU_RADAR_CACHE_5D55DC_SITE, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_RADAR_CACHE_489040_SIG;
                if (!match(PSU_RADAR_CACHE_489040_SITE, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_RADAR_CACHE_489060_SIG;
                if (!match(PSU_RADAR_CACHE_489060_SITE, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_RADAR_CACHE_5D54AF_SIG;
                if (!match(PSU_RADAR_CACHE_5D54AF_SITE, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_RADAR_CACHE_489A60_SIG;
                if (!match(PSU_RADAR_CACHE_489A60_SITE, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_SMALL_PROJ_SIG_5D4B00;
                if (!match(PSU_SMALL_PROJ_VA_5D4B00, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_SMALL_PROJ_SIG_5D4B20;
                if (!match(PSU_SMALL_PROJ_VA_5D4B20, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_SMALL_PROJ_SIG_5D4B40;
                if (!match(PSU_SMALL_PROJ_VA_5D4B40, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_SMALL_PROJ_SIG_5D4B60;
                if (!match(PSU_SMALL_PROJ_VA_5D4B60, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_SMALL_PROJ_SIG_88F8C4;
                if (!match(PSU_SMALL_PROJ_VA_88F8C4, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_LARGE_PROJ_SIG_5D45BF;
                if (!match(PSU_LARGE_PROJ_VA_5D45BF, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_LARGE_PROJ_SIG_5D50A0;
                if (!match(PSU_LARGE_PROJ_VA_5D50A0, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_LARGE_PROJ_SIG_5D4B80;
                if (!match(PSU_LARGE_PROJ_VA_5D4B80, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_LARGE_PROJ_SIG_5D4A80;
                if (!match(PSU_LARGE_PROJ_VA_5D4A80, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_LARGE_PROJ_SIG_5D4AA0;
                if (!match(PSU_LARGE_PROJ_VA_5D4AA0, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_LARGE_PROJ_SIG_5D4AC0;
                if (!match(PSU_LARGE_PROJ_VA_5D4AC0, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_LARGE_PROJ_SIG_5D4AE0;
                if (!match(PSU_LARGE_PROJ_VA_5D4AE0, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_LARGE_PROJ_SIG_88F8F4;
                if (!match(PSU_LARGE_PROJ_VA_88F8F4, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_LARGE_PROJ_SIG_88F924;
                if (!match(PSU_LARGE_PROJ_VA_88F924, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_LARGE_PROJ_SIG_489793;
                if (!match(PSU_LARGE_PROJ_VA_489793, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_LARGE_PROJ_SIG_4897B3;
                if (!match(PSU_LARGE_PROJ_VA_4897B3, sig, COUNT(sig)))
                    return -1;
            }
            {
                static const u8 sig[] = PSU_LARGE_PROJ_SIG_4897D3;
                if (!match(PSU_LARGE_PROJ_VA_4897D3, sig, COUNT(sig)))
                    return -1;
            }
        }
        if (!check_u32(PSU_MAP_ICON_SLOT, PSU_MAP_ICON_DRAW) ||
            !check_call(PSU_MAP_ICON_TEXT_CALL, PSU_MAP_ICON_TEXT_METHOD))
            return -1;
        {
            static const u8 sig[] = PSU_MAP_ICON_SIG_5D3B30;
            if (!match(0x5d3b30, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_MAP_ICON_SIG_5D3B55;
            if (!match(0x5d3b55, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_MAP_ICON_SIG_5D3B75;
            if (!match(0x5d3b75, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_MAP_ICON_SIG_5D3B87;
            if (!match(0x5d3b87, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_MAP_ICON_SIG_5D3BA7;
            if (!match(0x5d3ba7, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_MAP_ICON_SIG_5D3BAA;
            if (!match(0x5d3baa, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_MAP_ICON_SIG_5D3BCA;
            if (!match(0x5d3bca, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_MAP_ICON_SIG_5D3BD0;
            if (!match(0x5d3bd0, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_MAP_ICON_SIG_5D3BF0;
            if (!match(0x5d3bf0, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_MAP_ICON_SIG_5D3BF6;
            if (!match(0x5d3bf6, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_MAP_ICON_SIG_5D3C16;
            if (!match(0x5d3c16, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_MAP_ICON_SIG_5D3C1C;
            if (!match(0x5d3c1c, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_MAP_ICON_SIG_5D3C3C;
            if (!match(0x5d3c3c, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_MAP_ICON_SIG_5D3C42;
            if (!match(0x5d3c42, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_MAP_ICON_SIG_5D3C62;
            if (!match(0x5d3c62, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_MAP_ICON_SIG_5D3C68;
            if (!match(0x5d3c68, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_MAP_ICON_SIG_5D3C81;
            if (!match(0x5d3c81, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_MAP_ICON_SIG_5D3180;
            if (!match(0x5d3180, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_MAP_ICON_SIG_5D31FC;
            if (!match(0x5d31fc, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_MAP_ICON_SIG_5D3286;
            if (!match(0x5d3286, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_MAP_ICON_SIG_5D3317;
            if (!match(0x5d3317, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_MAP_ICON_SIG_5D33A8;
            if (!match(0x5d33a8, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_MAP_ICON_SIG_5D3435;
            if (!match(0x5d3435, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_MAP_ICON_SIG_5D34C4;
            if (!match(0x5d34c4, sig, COUNT(sig)))
                return -1;
        }
    }
#endif
    {
        static const u8 sig[] = PSU_WORLD_MARKER_PROLOGUE;
        if (!match(PSU_WORLD_MARKER_METHOD, sig, COUNT(sig)))
            return -1;
        for (i = 0; i < COUNT(world_marker_calls); i++)
            if (!check_call(world_marker_calls[i], world_marker_target))
                return -1;
    }
    if (!check_call(PSU_CREATE_ANCHOR_SITE, PSU_CREATE_ANCHOR_TARGET) ||
        !check_call(PSU_CREATE_UPDATE_RETURN - 5, PSU_CSD_UPDATE) ||
        !check_call(PSU_CREATE_DRAW_SITE, PSU_CSD_DRAW_PROJECT))
        return -1;
    {
        static const u8 owner_sig[] = PSU_CREATE_OWNER_STORE_SIGNATURE;
        if (!match(PSU_CREATE_OWNER_STORE_SITE, owner_sig, COUNT(owner_sig)))
            return -1;
    }
    {
        static const u8 a[] = PSU_CREATE_INPUT_ACCEPT_SIG, b[] = PSU_CREATE_INPUT_CANCEL_SIG,
                        al[] = PSU_CREATE_INPUT_ACCEPT_LOAD_SIG, bl[] = PSU_CREATE_INPUT_CANCEL_LOAD_SIG;
        static const u32 rects[] = PSU_CREATE_INPUT_RECT_CALLS;
        if (!check_call(PSU_CREATE_INPUT_SETUP_ACCEPT, PSU_CREATE_INPUT_ACCEPT_SETTER) ||
            !check_call(PSU_CREATE_INPUT_SETUP_CANCEL, PSU_CREATE_INPUT_CANCEL_SETTER) ||
            !match(PSU_CREATE_INPUT_ACCEPT_STORE, a, COUNT(a)) || !match(PSU_CREATE_INPUT_CANCEL_STORE, b, COUNT(b)) ||
            !match(PSU_CREATE_INPUT_ACCEPT_LOAD, al, COUNT(al)) || !match(PSU_CREATE_INPUT_CANCEL_LOAD, bl, COUNT(bl)))
            return -1;
        for (i = 0; i < COUNT(creation_input_returns); i++)
            if (!check_call(creation_input_returns[i] - 5, PSU_CREATE_INPUT_FONT_HELPER))
                return -1;
        for (i = 0; i < COUNT(rects); i++)
            if (!check_call(rects[i], PSU_CREATE_INPUT_RECT_HELPER))
                return -1;
    }
#if WORLD_DIALOGUE
    {
        static const u8 a[] = PSU_TAIL_ARGS_SIGNATURE, b[] = PSU_TAIL_VECTOR_SIGNATURE, c[] = PSU_TAIL_ARGS_SIGNATURE_B,
                        d[] = PSU_TAIL_ARGS_SIGNATURE_C;
        static const u32 vts[] = {PSU_VA_8B91E4, PSU_VA_8B9384, PSU_VA_8B94A4, PSU_VA_8B96EC};
        if (!match(PSU_TAIL_ARGS_SITE, a, COUNT(a)) || !match(PSU_TAIL_VECTOR_METHOD, b, COUNT(b)) ||
            !check_call(PSU_TAIL_VECTOR_SITE, PSU_TAIL_VECTOR_METHOD) || !match(PSU_TAIL_ARGS_SITE_B, c, COUNT(c)) ||
            !match(PSU_TAIL_ARGS_SITE_C, d, COUNT(d)) || !check_call(PSU_TAIL_VECTOR_SITE_B, PSU_TAIL_VECTOR_METHOD) ||
            !check_call(PSU_TAIL_VECTOR_SITE_C, PSU_TAIL_VECTOR_METHOD))
            return -1;
        for (i = 0; i < COUNT(vts); i++)
            if (!check_u32((vts[i] + 0x100), PSU_TAIL_GENERATOR))
            {
                plan_note_failure(vts[i] + 0x100);
                return -1;
            }
    }
    {
        static const u8 sig[] = PSU_LEVELUP_SETTER_SIGNATURE;
        if (!match(PSU_LEVELUP_SETTER_ARGS_SITE, sig, COUNT(sig)) ||
            !check_call(PSU_LEVELUP_ANCHOR_SITE, levelup_anchor_target) ||
            !check_call(PSU_LEVELUP_UPDATE_RETURN - 5, PSU_CSD_UPDATE) ||
            !check_call(PSU_LEVELUP_DRAW_SITE, PSU_CSD_DRAW_PROJECT))
            return -1;
        if (!check_u32((PSU_LEVELUP_OWNER_VTABLE + 4), PSU_LEVELUP_UPDATE_METHOD) ||
            !check_u32((PSU_LEVELUP_OWNER_VTABLE + 0x10), PSU_LEVELUP_DRAW_METHOD))
        {
            plan_note_failure(PSU_LEVELUP_OWNER_VTABLE);
            return -1;
        }
    }
#endif
#if OWNER_SCOPE
    if (!check_u32(PSU_SUBTITLE_VTABLE + 8, PSU_SUBTITLE_TEXT) || !check_u32(0x9099a0, 0x3f000000))
        return -1;
    {
        static const u8 sig[] = PSU_SUBTITLE_CAST_ARGS_SIG;
        if (!match(PSU_SUBTITLE_CAST_ARGS_SITE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_SUBTITLE_MEASURE_SIG;
        if (!match(PSU_SUBTITLE_MEASURE_SITE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_SUBTITLE_CENTRE_SIG;
        if (!match(PSU_SUBTITLE_CENTRE_SITE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_SUBTITLE_LAYOUT_XY_SIG;
        if (!match(PSU_SUBTITLE_LAYOUT_XY_SITE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_SUBTITLE_MEASURE_CLEANUP_SIG;
        if (!match(PSU_SUBTITLE_MEASURE_CLEANUP_SITE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_SUBTITLE_CAST_LAYOUT_POP_SIG;
        if (!match(PSU_SUBTITLE_CAST_LAYOUT_POP_SITE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_SUBTITLE_LAYOUT_CALL_SIG;
        if (!match(PSU_SUBTITLE_LAYOUT_CALL_SITE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_SUBTITLE_WRAPPER_ENTRY_SIG;
        if (!match(PSU_SUBTITLE_WRAPPER_ENTRY_SITE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_SUBTITLE_WRAPPER_ARGS_SIG;
        if (!match(PSU_SUBTITLE_WRAPPER_ARGS_SITE, sig, COUNT(sig)))
            return -1;
    }
    if (!check_u32(PSU_VA_8B85F4 + 0x54, PSU_SCRIPT_SELECT_POSITION) ||
        !check_u32(PSU_SCRIPT_SELECT_ANCHOR_TABLE, PSU_SCRIPT_SELECT_ANCHOR_ZERO))
        return -1;
    {
        static const u8 sig[] = PSU_SCRIPT_SELECT_CREATE_VTABLES_SIG;
        if (!match(PSU_SCRIPT_SELECT_CREATE_VTABLES_SITE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_SCRIPT_SELECT_SETTER_SIG;
        if (!match(PSU_SCRIPT_SELECT_SETTER_SITE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_SCRIPT_SELECT_ORIGIN_STORE_SIG;
        if (!match(PSU_SCRIPT_SELECT_ORIGIN_STORE_SITE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_SCRIPT_SELECT_ANCHOR_DISPATCH_SIG;
        if (!match(PSU_SCRIPT_SELECT_ANCHOR_DISPATCH_SITE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_SCRIPT_SELECT_ANCHOR_ZERO_SIG;
        if (!match(PSU_SCRIPT_SELECT_ANCHOR_ZERO_SITE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_SCRIPT_SELECT_CAST_ARGS_SIG;
        if (!match(PSU_SCRIPT_SELECT_CAST_ARGS_SITE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 sig[] = PSU_SCRIPT_SELECT_DIALOG_POSITION_SIG;
        if (!match(PSU_SCRIPT_SELECT_DIALOG_POSITION_SITE, sig, COUNT(sig)))
            return -1;
    }
    {
        static const u8 a[] = PSU_CHOICE_CURSOR_BIND_SIG, b[] = PSU_CHOICE_CURSOR_CREATE_SIG, c[] = PSU_CURSOR_DRAW_SIG;
        if (!match(PSU_CHOICE_CURSOR_BIND_SITE, a, COUNT(a)) || !match(PSU_CHOICE_CURSOR_CREATE_STORE, b, COUNT(b)) ||
            !match(PSU_CURSOR_DRAW_METHOD, c, COUNT(c)) ||
            !check_u32(PSU_CURSOR_VTABLE + 0x10, PSU_CURSOR_DRAW_METHOD) ||
            !check_call(PSU_CURSOR_DRAW_SITE, PSU_CSD_DRAW_PROJECT))
            return -1;
    }
    {
        static const u8 a[] = PSU_MESSAGE_TEXT_SIG, b[] = PSU_MESSAGE_DRAW_SIG, r[] = {0xc3};
        if (!match(PSU_MESSAGE_TEXT_METHOD, a, COUNT(a)) || !match(PSU_MESSAGE_DRAW_METHOD, b, COUNT(b)) ||
            !match(PSU_MESSAGE_TEXT_RET, r, 1) || !match(PSU_MESSAGE_DRAW_RET, r, 1))
            return -1;
    }
    {
        static const u8 text[] = {0xa0,0x9c,0x38,0x9a,0x00,0x81,0xec,0x88,0x00,0x00,0x00,0xa8,0x01,0x53,0x8b,0xd9};
        static const u8 draw[] = {0xa0,0x9c,0x38,0x9a,0x00,0x83,0xec,0x38,0xa8,0x01,0x57,0x8b,0xf9};
        static const u8 cast[] = PSU_B_CSD_ANCHOR_WRAPPER_SIG, cast_ret[] = PSU_B_CSD_ANCHOR_RETURN_SIG;
        static const u8 ret[] = {0xc3};
        if (!check_u32(0x8b9824u, 0x58a2b0u) || !check_u32(0x8b982cu, 0x58a4c0u) ||
            !match(0x58a2b0u, text, COUNT(text)) || !match(0x58a4c0u, draw, COUNT(draw)) ||
            !match(0x58a4b9u, ret, 1) || !match(0x58a5e2u, ret, 1) ||
            !match(PSU_B_CSD_ANCHOR_WRAPPER, cast, COUNT(cast)) || (!feature_enabled(FEATURE_HIGHFPS) && !check_call(PSU_B_CSD_ANCHOR_SITE, PSU_B_CSD_ANCHOR_INNER)) ||
            !match(PSU_B_CSD_ANCHOR_RETURN, cast_ret, COUNT(cast_ret)) || !check_call(0x58a314u, 0x785690u) ||
            !check_call(0x58a526u, 0x785690u) || !check_call(0x58a4ddu, PSU_MESSAGE_DRAW_METHOD))
            return -1;
    }
    {
        static const u8 text[]={0x8b,0x06,0x8b,0xce,0xff,0x50,0x08};
        static const u8 draw[]={0x8b,0x16,0x8b,0xce,0xff,0x52,0x10};
        static const u8 tail[]={0x8b,0x16,0x8b,0xce,0x5e,0xff,0x62,0x10};
        if(!match(0x554062u,text,COUNT(text)) || !match(0x55415cu,draw,COUNT(draw)) ||
           !match(0x5547f7u,draw,COUNT(draw)) || !match(0x5541acu,tail,COUNT(tail))) return -1;
        for(i=0;i<COUNT(task_window_classes);i++)
        {
            const TaskWindowClass* c=&task_window_classes[i];
            if(!check_u32(c->vt+8,c->text) || !check_u32(c->vt+0x10,c->draw)) return -1;
        }
    }
    for(i=0;i<COUNT(extra_window_guards);i++)
        if(!match(extra_window_guards[i].va,extra_window_guards[i].bytes,extra_window_guards[i].n)) return -1;
    for(i=0;i<COUNT(extra_window_classes);i++)
    {
        const ExtraWindowClass* c=&extra_window_classes[i];
        if((c->text && !check_u32(c->vt+8,c->text)) || (c->draw && !check_u32(c->vt+0x10,c->draw))) return -1;
    }
    for (i = 0; i < COUNT(message_classes); i++)
    {
        u32 vt = message_classes[i];
        if (!check_u32((vt + 8), PSU_MESSAGE_TEXT_METHOD) || !check_u32((vt + 0x10), PSU_MESSAGE_DRAW_METHOD))
        {
            plan_note_failure(vt);
            return -1;
        }
    }
    {
        static const u8 sig[] = PSU_LOBBY_ACTION_DRAW_SIGNATURE;
        if (!check_u32(PSU_LOBBY_ACTION_DRAW_SLOT, PSU_LOBBY_ACTION_DRAW_METHOD))
        {
            plan_note_failure(PSU_LOBBY_ACTION_DRAW_SLOT);
            return -1;
        }
        if (!match(PSU_LOBBY_ACTION_DRAW_METHOD, sig, COUNT(sig)) ||
            !check_call(PSU_LOBBY_ACTION_POSITION_SITE, PSU_LOBBY_ACTION_POSITION_METHOD))
            return -1;
    }
    {
        static const u8 base[] = PSU_SELECT_TEXT_BASE_SIG, list[] = PSU_SELECT_TEXT_LIST_SIG, ret[] = {0xc3};
        if (!match(PSU_SELECT_TEXT_BASE, base, COUNT(base)) || !match(PSU_SELECT_TEXT_LIST, list, COUNT(list)) ||
            !check_call(PSU_SELECT_TEXT_LIST_CALL, PSU_SELECT_TEXT_BASE) || !match(PSU_SELECT_TEXT_BASE_RET, ret, 1) ||
            !match(PSU_SELECT_TEXT_LIST_RET, ret, 1))
            return -1;
        for (i = 0; i < COUNT(selectable_text_classes); i++)
        {
            u32 slot = selectable_text_classes[i] + 8;
            if (!check_u32(slot, selectable_text_method(selectable_text_classes[i])))
            {
                plan_note_failure(slot);
                return -1;
            }
        }
    }
    {
        static const u8 a[] = PSU_STATUS_TEXT_DISPATCH_SIG, b[] = PSU_ITEM_STATUS_TEXT_SIG,
                        c[] = PSU_EQUIP_STATUS_TEXT_SIG;
        if (!match(PSU_STATUS_TEXT_DISPATCH, a, COUNT(a)) || !match(PSU_ITEM_STATUS_TEXT, b, COUNT(b)) ||
            !match(PSU_EQUIP_STATUS_TEXT, c, COUNT(c)) || !check_call(PSU_VA_5B3D7C - 5, PSU_CSD_UPDATE) ||
            !verify_extra_status() || !verify_compare() || !verify_job_status() || !verify_aux_status())
            return -1;
#if ICON_QUEUE_SCOPE
        if (!check_u32(PSU_ITEM_STATUS_VTABLE + 0x158, PSU_ITEM_STATUS_DRAW) ||
            !check_u32(PSU_EQUIP_STATUS_VTABLE + 0x158, PSU_EQUIP_STATUS_DRAW))
            return -1;
        if (!check_call(0x5b33e7, 0x5c0ee0) || !check_call(0x5b1029, 0x5c0ee0))
            return -1;
        if (!check_call(0x5b339a, 0x5b3460))
            return -1;
        if (!check_call(0x5b0faa, 0x5b21f0))
            return -1;
        if (!check_call(0x5b0fd0, 0x5b21f0))
            return -1;
        if (!check_call(0x5b0f97, 0x5b1ac0))
            return -1;
        if (!check_call(0x5b0ff5, 0x5b56f0))
            return -1;
        if (!check_call(0x5b33b6, 0x5b56f0))
            return -1;
        if (!check_call(0x5b33a8, 0x5b3690))
            return -1;
        if (!check_call(0x5b0fe3, 0x5b3690))
            return -1;
        if (!check_call(0x5b36cd, 0x5b52f0))
            return -1;
        if (!check_call(0x5b35e7, 0x56a460))
            return -1;
        if (!check_call(0x5b2358, 0x5c0b60))
            return -1;
        if (!check_call(0x5b1c4c, 0x5c0b60))
            return -1;
        {
            static const u8 sig[] = PSU_STATUS_ICON_ITEM_SLOT_A_SIG;
            if (!match(PSU_STATUS_ICON_ITEM_SLOT_A, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_ITEM_SLOT_B_SIG;
            if (!match(PSU_STATUS_ICON_ITEM_SLOT_B, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_ITEM_SLOT_C_SIG;
            if (!match(PSU_STATUS_ICON_ITEM_SLOT_C, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_ITEM_SLOT_D_SIG;
            if (!match(PSU_STATUS_ICON_ITEM_SLOT_D, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_ITEM_ELEMENT_SIG;
            if (!match(PSU_STATUS_ICON_ITEM_ELEMENT, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_ELEMENT_TABLE_PART_1_SIG;
            if (!match(PSU_STATUS_ICON_ELEMENT_TABLE_PART_1, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_ELEMENT_TABLE_PART_2_SIG;
            if (!match(PSU_STATUS_ICON_ELEMENT_TABLE_PART_2, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_ELEMENT_TABLE_PART_3_SIG;
            if (!match(PSU_STATUS_ICON_ELEMENT_TABLE_PART_3, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_EQUIP_SLOT_TABLE_PART_1_SIG;
            if (!match(PSU_STATUS_ICON_EQUIP_SLOT_TABLE_PART_1, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_EQUIP_SLOT_TABLE_PART_2_SIG;
            if (!match(PSU_STATUS_ICON_EQUIP_SLOT_TABLE_PART_2, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_EQUIP_SLOT_SELECT_PART_1_SIG;
            if (!match(PSU_STATUS_ICON_EQUIP_SLOT_SELECT_PART_1, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_EQUIP_SLOT_SELECT_PART_2_SIG;
            if (!match(PSU_STATUS_ICON_EQUIP_SLOT_SELECT_PART_2, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_EQUIP_SLOT_SELECT_PART_3_SIG;
            if (!match(PSU_STATUS_ICON_EQUIP_SLOT_SELECT_PART_3, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_EQUIP_SLOT_EXTRA_SIG;
            if (!match(PSU_STATUS_ICON_EQUIP_SLOT_EXTRA, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_EQUIP_ATTRIBUTE_SIG;
            if (!match(PSU_STATUS_ICON_EQUIP_ATTRIBUTE, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_EQUIP_ATTRIBUTE_APPEND_SIG;
            if (!match(PSU_STATUS_ICON_EQUIP_ATTRIBUTE_APPEND, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_COLOR_ID_PART_1_SIG;
            if (!match(PSU_STATUS_ICON_COLOR_ID_PART_1, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_COLOR_ID_PART_2_SIG;
            if (!match(PSU_STATUS_ICON_COLOR_ID_PART_2, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_COLOR_APPEND_A_PART_1_SIG;
            if (!match(PSU_STATUS_ICON_COLOR_APPEND_A_PART_1, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_COLOR_APPEND_A_PART_2_SIG;
            if (!match(PSU_STATUS_ICON_COLOR_APPEND_A_PART_2, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_COLOR_APPEND_B_PART_1_SIG;
            if (!match(PSU_STATUS_ICON_COLOR_APPEND_B_PART_1, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_COLOR_APPEND_B_PART_2_SIG;
            if (!match(PSU_STATUS_ICON_COLOR_APPEND_B_PART_2, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_STAT_TABLE_PART_1_SIG;
            if (!match(PSU_STATUS_ICON_STAT_TABLE_PART_1, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_STAT_TABLE_PART_2_SIG;
            if (!match(PSU_STATUS_ICON_STAT_TABLE_PART_2, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_STAT_PICK_PART_1_SIG;
            if (!match(PSU_STATUS_ICON_STAT_PICK_PART_1, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_STAT_PICK_PART_2_SIG;
            if (!match(PSU_STATUS_ICON_STAT_PICK_PART_2, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_STAT_COMPARE_A_SIG;
            if (!match(PSU_STATUS_ICON_STAT_COMPARE_A, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_STAT_COMPARE_B_SIG;
            if (!match(PSU_STATUS_ICON_STAT_COMPARE_B, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_STAT_COMPARE_COPY_PART_1_SIG;
            if (!match(PSU_STATUS_ICON_STAT_COMPARE_COPY_PART_1, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_STAT_COMPARE_COPY_PART_2_SIG;
            if (!match(PSU_STATUS_ICON_STAT_COMPARE_COPY_PART_2, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_DISPATCH_SIG;
            if (!match(PSU_STATUS_ICON_DISPATCH, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_ITEM_ENTRY_SIG;
            if (!match(PSU_STATUS_ICON_ITEM_ENTRY, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_ITEM_ORIGIN_SIG;
            if (!match(PSU_STATUS_ICON_ITEM_ORIGIN, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_ITEM_CALL_SIG;
            if (!match(PSU_STATUS_ICON_ITEM_CALL, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_EQUIP_ENTRY_SIG;
            if (!match(PSU_STATUS_ICON_EQUIP_ENTRY, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_EQUIP_ORIGIN_SIG;
            if (!match(PSU_STATUS_ICON_EQUIP_ORIGIN, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_EQUIP_CALL_SIG;
            if (!match(PSU_STATUS_ICON_EQUIP_CALL, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_STAR_ENTRY_SIG;
            if (!match(PSU_STATUS_ICON_STAR_ENTRY, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_STAR_COPY_SIG;
            if (!match(PSU_STATUS_ICON_STAR_COPY, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_STAR_LOOP_SIG;
            if (!match(PSU_STATUS_ICON_STAR_LOOP, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_LOW_ATLAS_SIG;
            if (!match(PSU_STATUS_ICON_LOW_ATLAS, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_PITCH_SIG;
            if (!match(PSU_STATUS_ICON_PITCH, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_STATUS_ICON_CLIP_SIG;
            if (!match(PSU_STATUS_ICON_CLIP, sig, COUNT(sig)))
                return -1;
        }
#endif
        if (!check_u32(PSU_ITEM_STATUS_VTABLE + 4, PSU_STATUS_UPDATE) ||
            !check_u32(PSU_ITEM_STATUS_VTABLE + 8, PSU_STATUS_TEXT_DISPATCH) ||
            !check_u32(PSU_ITEM_STATUS_VTABLE + 0x10, PSU_STATUS_DRAW) ||
            !check_u32(PSU_ITEM_STATUS_VTABLE + 0x154, PSU_ITEM_STATUS_TEXT) ||
            !check_u32(PSU_EQUIP_STATUS_VTABLE + 4, PSU_STATUS_UPDATE) ||
            !check_u32(PSU_EQUIP_STATUS_VTABLE + 8, PSU_STATUS_TEXT_DISPATCH) ||
            !check_u32(PSU_EQUIP_STATUS_VTABLE + 0x10, PSU_STATUS_DRAW) ||
            !check_u32(PSU_EQUIP_STATUS_VTABLE + 0x154, PSU_EQUIP_STATUS_TEXT))
            return -1;
    }
    {
        static const u8 sig[] = PSU_CREATE_TEXT_METHOD_SIGNATURE;
        if (!check_u32(PSU_CREATE_TEXT_SLOT, PSU_CREATE_TEXT_METHOD))
        {
            plan_note_failure(PSU_CREATE_TEXT_SLOT);
            return -1;
        }
        if (!match(PSU_CREATE_TEXT_METHOD, sig, COUNT(sig)) ||
            !check_call(PSU_CREATE_ROW_TEXT_SITE, PSU_CREATE_ROW_TEXT_METHOD))
            return -1;
    }
    {
        static const u8 sig[] = PSU_RANK_POSITION_SIGNATURE;
        if (!check_call(PSU_RANK_TEXT_SITE, PSU_RANK_TEXT_METHOD) ||
            !check_call(PSU_RANK_UPDATE_RETURN - 5, PSU_CSD_UPDATE) ||
            !check_call(PSU_RANK_DRAW_SITE, PSU_CSD_DRAW_PROJECT) ||
            !check_call(PSU_RANK_OWNER_POSITION_SITE, PSU_WINDOW_SET_POSITION) ||
            !match(PSU_RANK_POSITION_ARGS_SITE, sig, COUNT(sig)))
            return -1;
        if (!check_u32((PSU_RANK_OWNER_VTABLE + 4), PSU_RANK_UPDATE_METHOD) ||
            !check_u32((PSU_RANK_OWNER_VTABLE + 0x10), PSU_RANK_DRAW_METHOD))
        {
            plan_note_failure(PSU_RANK_OWNER_VTABLE);
            return -1;
        }
    }
#endif
#if ICON_QUEUE_SCOPE
    {
        static const u8 e[] = PSU_ICON_ENQUEUE_SIGNATURE, g[] = PSU_ICON_GEOMETRY_SIGNATURE,
                        a[] = PSU_ICON_GEOMETRY_ARGS_SIGNATURE, b[] = PSU_ICON_SLOT_SIGNATURE,
                        r[] = PSU_ICON_RESET_SIGNATURE, ret[] = PSU_ICON_BUILDER_RETURN_SIGNATURE,
                        d[] = PSU_ICON_DRAW_ARGS_SIGNATURE, app[] = PSU_ICON_INLINE_APPEND_SIGNATURE;
        static const u32 app_sites[] = PSU_ICON_INLINE_APPEND_SITES;
        if (!match(PSU_ICON_ENQUEUE, e, COUNT(e)) || !match(PSU_ICON_GEOMETRY, g, COUNT(g)) ||
            !match(PSU_ICON_GEOMETRY_ARGS_SITE, a, COUNT(a)) || !match(PSU_ICON_SLOT_SITE, b, COUNT(b)) ||
            !match(PSU_ICON_RESET_SITE, r, COUNT(r)) || !match(PSU_ICON_BUILDER_RETURN_SITE, ret, COUNT(ret)) ||
            !match(PSU_ICON_DRAW_ARGS_SITE, d, COUNT(d)) || !check_call(PSU_ICON_GEOMETRY_SITE, PSU_ICON_GEOMETRY) ||
            !check_call(0x5c183fu, PSU_ICON_GEOMETRY) || !check_call(0x5c18f7u, PSU_ICON_GEOMETRY) ||
            !check_call(PSU_ICON_FLUSH_SITE, PSU_ICON_FLUSH_TARGET))
            return -1;
        for (i = 0; i < COUNT(app_sites); i++)
            if (!match(app_sites[i], app, COUNT(app)))
                return -1;
    }
#endif
#if OWNER_SCOPE && ICON_QUEUE_SCOPE
    {
        static const u8 a[] = PSU_LINE_TEXT_SIG, b[] = PSU_LINE_DRAW_SIG;
        if (!match(PSU_LINE_TEXT, a, COUNT(a)) || !match(PSU_LINE_DRAW, b, COUNT(b)) ||
            !check_u32((PSU_LINE_VTABLE + 8), PSU_LINE_TEXT) || !check_u32((PSU_LINE_VTABLE + 0x10), PSU_LINE_DRAW) ||
            !check_u32(0x8b6ae4u,PSU_LINE_TEXT) || !check_u32(0x8b6aecu,PSU_LINE_DRAW) ||
            !check_u32(0x8b6bc4u,PSU_LINE_TEXT) || !check_u32(0x8b6bccu,PSU_LINE_DRAW) ||
            !check_u32(0x8b6ca4u,PSU_LINE_TEXT) || !check_u32(0x8b6cacu,PSU_LINE_DRAW))
            return -1;
    }
#endif
    {
        static const u32 sites[] = PSU_NUMBER_CALLS;
        static const u8 sig[] = PSU_NUMBER_RENDER_SIG, ret[] = {0xc2, 0x0c, 0};
        if (!match(PSU_NUMBER_RENDER, sig, COUNT(sig)) || !match(PSU_NUMBER_RETURN, ret, COUNT(ret)))
            return -1;
        if (!check_call(PSU_NUMBER_HALF_SITE, PSU_NUMBER_VEC_SCALE))
            return -1;
        {
            static const u8 a[] = PSU_NUMBER_HALF_CONTEXT_SIG;
            if (!match(PSU_NUMBER_HALF_CONTEXT, a, COUNT(a)))
                return -1;
        }
        {
            static const u8 a[] = PSU_NUMBER_EXTENT_CONTEXT_SIG;
            if (!match(PSU_NUMBER_EXTENT_CONTEXT, a, COUNT(a)))
                return -1;
        }
        {
            static const u8 a[] = PSU_NUMBER_SUB_CONTEXT_SIG;
            if (!match(PSU_NUMBER_SUB_CONTEXT, a, COUNT(a)))
                return -1;
        }
        {
            static const u8 a[] = PSU_NUMBER_VEC_SCALE_SIG;
            if (!match(PSU_NUMBER_VEC_SCALE, a, COUNT(a)))
                return -1;
        }
        if (!check_call(PSU_NUMBER_RISE_A_SITE, PSU_NUMBER_RISE_A))
            return -1;
        if (!check_call(PSU_NUMBER_RISE_B_SITE, PSU_NUMBER_RISE_B))
            return -1;
        if (!check_call(PSU_NUMBER_RISE_C_SITE, PSU_NUMBER_RISE_C))
            return -1;
        {
            static const u8 sig[] = PSU_NUMBER_RISE_A_CALL_CTX_SIG;
            if (!match(PSU_NUMBER_RISE_A_CALL_CTX, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_NUMBER_RISE_B_CALL_CTX_SIG;
            if (!match(PSU_NUMBER_RISE_B_CALL_CTX, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_NUMBER_RISE_C_CALL_CTX_SIG;
            if (!match(PSU_NUMBER_RISE_C_CALL_CTX, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_NUMBER_RISE_C_CALL_TAIL_SIG;
            if (!match(PSU_NUMBER_RISE_C_CALL_TAIL, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_NUMBER_RISE_A_MUL_CTX_SIG;
            if (!match(PSU_NUMBER_RISE_A_MUL_CTX, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_NUMBER_RISE_B_MUL_CTX_SIG;
            if (!match(PSU_NUMBER_RISE_B_MUL_CTX, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_NUMBER_RISE_C_MUL_CTX_SIG;
            if (!match(PSU_NUMBER_RISE_C_MUL_CTX, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_NUMBER_RISE_A_RETURN_SIG;
            if (!match(PSU_NUMBER_RISE_A_RETURN, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_NUMBER_RISE_B_RETURN_SIG;
            if (!match(PSU_NUMBER_RISE_B_RETURN, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_NUMBER_RISE_C_RETURN_SIG;
            if (!match(PSU_NUMBER_RISE_C_RETURN, sig, COUNT(sig)))
                return -1;
        }
        {
            static const u8 sig[] = PSU_NUMBER_RISE_CONSTANT_SIG;
            if (!match(PSU_NUMBER_RISE_CONSTANT, sig, COUNT(sig)))
                return -1;
        }
        for (i = 0; i < COUNT(sites); i++)
            if (!check_call(sites[i], PSU_NUMBER_RENDER))
                return -1;
    }
    if (!prepare_ui_trace_sites(1))
        goto rollback;
    if (!patch_call(PSU_CSD_CANVAS_SITE, (u32)hook_canvas))
        goto rollback;
    if (!patch_call(PSU_MODE_CLASSIFICATION_SITE, (u32)hook_mode))
        goto rollback;
    for (; nr < COUNT(root_sites); nr++)
        if (!patch_call(root_sites[nr], (u32)hook_draw_root))
            goto rollback;
    if (!patch_call(PSU_CSD_VERTEX_SITE, (u32)hook_vertices))
        goto rollback;
    if (!patch_call(PSU_CSD_PROJECT_DESTROY_CALL, (u32)hook_project_destroy))
        goto rollback;
    for (; nd < COUNT(raw_sites); nd++)
        if (!patch_call(raw_sites[nd], ((raw_sites[nd] == PSU_FONT_DRAW_SITE_A || raw_sites[nd] == PSU_FONT_DRAW_SITE_B)
                                            ? (u32)hook_font_raw
                                        : (raw_sites[nd] == PSU_VA_576FF3 || raw_sites[nd] == PSU_VA_577170 ||
                                           raw_sites[nd] == PSU_VA_577249) ? (u32)hook_row_direct
                                        : WORLD_LABELS && bubble_site(raw_sites[nd]) ? (u32)hook_bubble_raw
                                                                                     : (u32)hook_raw)))
            goto rollback;
    for (; ng < COUNT(glyph_sites); ng++)
        if (!patch_call(glyph_sites[ng], (u32)hook_glyph_queue))
            goto rollback;
    if (WORLD_LABELS)
    {
        if (!patch_call(PSU_VA_584E30, (u32)hook_bubble_text))
            goto rollback;
        if (!patch_call(PSU_VA_584F57, (u32)hook_bubble_text))
            goto rollback;
    }
#if WORLD_REFINEMENT
    if (!patch_call(PSU_BUBBLE_NAME_TEXT_SITE, (u32)hook_bubble_text) ||
        !patch_call(PSU_MOVE_ANCHOR_CAPTURE_SITE, (u32)hook_move))
        goto rollback;
#endif
    if (EXPERIMENT == 13 &&
        (!patch_call(PSU_LIST_ICON_ENQUEUE_SITE, (u32)hook_list_icon) || !stage_list_icon_inline()))
        goto rollback;
    if ((EXPERIMENT == 10 || (EXPERIMENT == 12 || EXPERIMENT == 13)) && !patch_menu_tail())
        goto rollback;
#if RADAR_REFINEMENT
    {
        u32 ptr = (u32)hook_radar_frame, delta = (u32)hook_radar_viewport - PSU_RADAR_CLEAR_VIEWPORT_SITE - 5;
        u8 b[6];
        b[0] = 0xe8;
        b[5] = 0x90;
        for (i = 0; i < 4; i++)
            b[i + 1] = (u8)(delta >> (8 * i));
        if (!patch_pointer(PSU_RADAR_FRAME_UPDATE_SLOT, PSU_RADAR_FRAME_UPDATE_METHOD, ptr) ||
            !patch_call(PSU_RADAR_CAMERA_MODE_LOAD, (u32)hook_radar_mode) ||
            !patch_call(PSU_LARGE_MAP_MODE_LOAD, (u32)hook_radar_mode) ||
            !stage_patch(PSU_RADAR_CLEAR_VIEWPORT_SITE, b, 6))
            goto rollback;
        if ((ui_scale_percent != 100 || feature_enabled(FEATURE_LIVE_UI_TEST) || scene_camera_aspect_requested()) &&
            !patch_call(PSU_LARGE_MAP_CAMERA_CALL, (u32)hook_large_map_projection))
            goto rollback;
        if (!patch_pointer(PSU_MAP_ICON_SLOT, PSU_MAP_ICON_DRAW, (u32)hook_large_map_icons))
            goto rollback;
    }
#endif
    for (i = 0; i < COUNT(world_marker_calls); i++)
        if (!patch_call(world_marker_calls[i], (u32)hook_world_marker))
            goto rollback;
    if (!patch_call(PSU_CREATE_ANCHOR_SITE, (u32)hook_creation_anchor))
        goto rollback;
#if WORLD_DIALOGUE
    if (!patch_call(PSU_LEVELUP_ANCHOR_SITE, (u32)hook_levelup_anchor) ||
        !patch_call(PSU_TAIL_VECTOR_SITE, (u32)hook_tail_vector) ||
        !patch_call(PSU_TAIL_VECTOR_SITE_B, (u32)hook_tail_vector) ||
        !patch_call(PSU_TAIL_VECTOR_SITE_C, (u32)hook_tail_vector))
        goto rollback;
#endif
#if OWNER_SCOPE
    for (i = 0; i < COUNT(message_classes); i++)
    {
        u32 text = (u32)hook_message_text, draw = (u32)hook_message_draw;
        if (!patch_pointer(message_classes[i] + 8, PSU_MESSAGE_TEXT_METHOD, text) ||
            !patch_pointer(message_classes[i] + 0x10, PSU_MESSAGE_DRAW_METHOD, draw))
            goto rollback;
    }
    {
        static const u32 sites[]={0x554062u,0x55415cu,0x5547f7u,0x5541acu};
        const u32 targets[]={(u32)hook_task_text,(u32)hook_task_draw,(u32)hook_task_draw,(u32)hook_task_draw_tail};
        for(i=0;i<COUNT(sites);i++)
        {
            u8 b[8]={0xe8,0,0,0,0,0x90,0x90,0x90};
            if(i==3) b[0]=0xe9;
            encode_u32(b+1,targets[i]-sites[i]-5);
            if(!stage_patch(sites[i],b,i==3?8:7)) goto rollback;
        }
    }
    for(i=0;i<COUNT(extra_window_classes);i++)
    {
        const ExtraWindowClass* c=&extra_window_classes[i];
        if((c->text && !patch_pointer(c->vt+8,c->text,(u32)hook_extra_window_text)) ||
           (c->draw && !patch_pointer(c->vt+0x10,c->draw,(u32)hook_extra_window_draw))) goto rollback;
    }
    if (!stage_compare() || !stage_aux_status())
        goto rollback;
    if (!patch_call(PSU_RANK_TEXT_SITE, (u32)hook_rank_text))
        goto rollback;
    if (!stage_status_text_dispatch())
        goto rollback;
#if ICON_QUEUE_SCOPE
    if (!(EXPERIMENT == 10 || EXPERIMENT == 12 || EXPERIMENT == 13) && !stage_status_graphics_dispatch())
        goto rollback;
#endif
    {
        u32 ptr = (u32)hook_lobby_graphics;
        if (!patch_pointer(PSU_LOBBY_ACTION_DRAW_SLOT, PSU_LOBBY_ACTION_DRAW_METHOD, ptr))
            goto rollback;
    }
    {
        for (i = 0; i < COUNT(selectable_text_classes); i++)
        {
            u32 ptr = selectable_text_method(selectable_text_classes[i]) == PSU_SELECT_TEXT_LIST
                          ? (u32)hook_selectable_list_text
                          : (u32)hook_selectable_base_text;
            if (!patch_pointer(selectable_text_classes[i] + 8, selectable_text_method(selectable_text_classes[i]), ptr))
                goto rollback;
        }
    }
    {
        u32 ptr = (u32)hook_choice_graphics;
        if (!patch_pointer(PSU_VA_8B85F4 + 0x10, PSU_VA_57DF30, ptr))
            goto rollback;
    }
    {
        u32 ptr = (u32)hook_creator_text;
        if (!patch_pointer(PSU_CREATE_TEXT_SLOT, PSU_CREATE_TEXT_METHOD, ptr))
            goto rollback;
    }
#endif
#if ICON_QUEUE_SCOPE
    if (!patch_call(0x5c183fu, (u32)hook_low_icon_geometry) || !patch_call(0x5c18f7u, (u32)hook_low_icon_geometry) ||
        !patch_call(PSU_ICON_GEOMETRY_SITE, (u32)hook_low_icon_geometry) ||
        !patch_call(PSU_ICON_FLUSH_SITE, (u32)hook_icon_flush))
        goto rollback;
#endif
    {
        static const u32 sites[] = PSU_NUMBER_CALLS;
        for (i = 0; i < COUNT(sites); i++)
            if (!patch_call(sites[i], (u32)hook_combat_number))
                goto rollback;
        if (!patch_call(PSU_NUMBER_HALF_SITE, (u32)hook_combat_number_half))
            goto rollback;
        if (!patch_call(PSU_NUMBER_RISE_A_SITE, (u32)hook_number_rise_a))
            goto rollback;
        if (!patch_call(PSU_NUMBER_RISE_B_SITE, (u32)hook_number_rise_b))
            goto rollback;
        if (!patch_call(PSU_NUMBER_RISE_C_SITE, (u32)hook_number_rise_c))
            goto rollback;
    }
#if OWNER_SCOPE && ICON_QUEUE_SCOPE
    {
        u32 a = (u32)hook_line_text, b = (u32)hook_line_draw;
        if (!patch_pointer(PSU_LINE_VTABLE + 8, PSU_LINE_TEXT, a) ||
            !patch_pointer(PSU_LINE_VTABLE + 0x10, PSU_LINE_DRAW, b) ||
            !patch_pointer(0x8b6ae4u,PSU_LINE_TEXT,a) || !patch_pointer(0x8b6aecu,PSU_LINE_DRAW,b) ||
            !patch_pointer(0x8b6bc4u,PSU_LINE_TEXT,a) || !patch_pointer(0x8b6bccu,PSU_LINE_DRAW,b) ||
            !patch_pointer(0x8b6ca4u,PSU_LINE_TEXT,a) || !patch_pointer(0x8b6cacu,PSU_LINE_DRAW,b))
            goto rollback;
    }
#endif
    return 1;
rollback:
    return -1;
}
