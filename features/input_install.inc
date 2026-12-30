/* Replace complete verified native instruction spans; original non-self arguments remain on stack. */
static int stage_input_call(u32 site, const u8* sig, u32 n, const char* prefix, u32 offset, u32 target)
{
    u8 bytes[32];
    u32 i;
    if (n > COUNT(bytes) || offset + 5 > n || !match(site, sig, n))
        return 0;
    for (i = 0; i < n; i++)
        ((volatile u8*)bytes)[i] = i < offset ? (u8)prefix[i] : 0x90;
    bytes[offset] = 0xe8;
    encode_u32(bytes + offset + 1, target - site - offset - 5);
    return stage_patch(site, bytes, n);
}
/* Direct action-state mode: verify consumer contract and fallback entries. */
static int prepare_modern_input(void)
{
    static const struct
    {
        u32 va, n;
        u8 bytes[32];
    } guards[] = {
        {0x77802f,
         19,
         {0x8b, 0x45, 0x08, 0x6b, 0xc0, 0x24, 0x05, 0x00, 0x14, 0xa7, 0x00, 0xeb, 0x05, 0xb8, 0x00, 0x14, 0xa7, 0x00,
          0x5d}}, /* state_accessor */
        {0x7733e2, 22, {0xe8, 0x39, 0x4c, 0x00, 0x00, 0x83, 0xc4, 0x04, 0x89, 0x45, 0xf8,
                        0x8b, 0x55, 0xf8, 0x8b, 0x42, 0x20, 0x83, 0xe0, 0x01, 0x74, 0x2e}}, /* consumer_presence */
        {0x773414,
         16,
         {0x8b, 0x45, 0xf8, 0x50, 0x8b, 0x4d, 0xfc, 0x51, 0x8b, 0x4d, 0xf4, 0xe8, 0x2c, 0x00, 0x00,
          0x00}}, /* consumer_dispatch */
        {0x773494,
         19,
         {0x8b, 0x55, 0x0c, 0xd9, 0x42, 0x14, 0xd9, 0xe0, 0x51, 0xd9, 0x1c, 0x24, 0x8b, 0x45, 0x0c, 0x8b, 0x48, 0x10,
          0x51}}, /* consumer_move_y */
        {0x7734c2,
         19,
         {0x8b, 0x55, 0x0c, 0xd9, 0x42, 0x1c, 0xd9, 0xe0, 0x51, 0xd9, 0x1c, 0x24, 0x8b, 0x45, 0x0c, 0x8b, 0x48, 0x18,
          0x51}},                                                              /* consumer_camera_y */
        {0x773520, 9, {0x8b, 0x55, 0xfc, 0x81, 0xe2, 0xff, 0xff, 0x0f, 0x00}}, /* consumer_button_mask */
        {0x773551,
         25,
         {0x8b, 0x4d, 0xf8, 0x8b, 0x14, 0x8d, 0x88, 0xa1, 0x85, 0x00, 0x89, 0x55, 0xf0,
          0x8b, 0x45, 0x0c, 0x8b, 0x4d, 0xf0, 0x23, 0x08, 0xf7, 0xd9, 0x1b, 0xc9}}, /* consumer_button_lookup */
        {0x85a4c0, 32, {0x01, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00,
                        0x00, 0x08, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x20, 0x00,
                        0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00}}, /* action_masks_a */
        {0x85a4e0, 32, {0x00, 0x04, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x40, 0x00, 0x00,
                        0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00,
                        0x00, 0x80, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0x00, 0x40}}, /* action_masks_b */
        {0x778283, 6, {0x8b, 0x0d, 0x6c, 0xc7, 0xa6, 0x00}},                          /* native_hwnd */
        {0x778969,
         27,
         {0x69, 0xc0, 0x84, 0x00, 0x00, 0x00, 0x05, 0xf8, 0x12, 0xa7, 0x00, 0x89, 0x45, 0xfc,
          0x8b, 0x4d, 0xfc, 0x83, 0x79, 0x2c, 0x00, 0x0f, 0x84, 0x08, 0x01, 0x00, 0x00}}, /* rumble_start_guard */
        {0x778a97, 23, {0x69, 0xc0, 0x84, 0x00, 0x00, 0x00, 0x05, 0xf8, 0x12, 0xa7, 0x00, 0x89,
                        0x45, 0xfc, 0x8b, 0x4d, 0xfc, 0x83, 0x79, 0x2c, 0x00, 0x74, 0x3d}}, /* rumble_stop_guard */
        {0x777bf0, 11, {0x55, 0x8b, 0xec, 0x51, 0xc7, 0x45, 0xfc, 0x00, 0x00, 0x00, 0x00}}, /* init_entry */
        {0x777cb0, 9, {0x55, 0x8b, 0xec, 0x81, 0xec, 0x44, 0x01, 0x00, 0x00}},              /* update_entry */
        {0x777c80, 11, {0x55, 0x8b, 0xec, 0x51, 0xc7, 0x45, 0xfc, 0x00, 0x00, 0x00, 0x00}}, /* release_entry */
        {0x7735b7, 11, {0x8b, 0x45, 0x0c, 0x6b, 0xc0, 0x64, 0x50, 0x8b, 0x4d, 0x08, 0x51}}, /* rumble_start_args */
        {0x7735c7, 11, {0x83, 0xc4, 0x08, 0xb0, 0x01, 0x8b, 0xe5, 0x5d, 0xc2, 0x08, 0x00}}, /* rumble_start_cleanup */
        {0x7735e7, 4, {0x8b, 0x45, 0x08, 0x50}},                                            /* rumble_stop_args */
        {0x7735f0, 11, {0x83, 0xc4, 0x04, 0xb0, 0x01, 0x8b, 0xe5, 0x5d, 0xc2, 0x04, 0x00}}, /* rumble_stop_cleanup */
        {0x778960, 9, {0x55, 0x8b, 0xec, 0x83, 0xec, 0x4c, 0x8b, 0x45, 0x08}},              /* rumble_start_entry */
        {0x778a90, 7, {0x55, 0x8b, 0xec, 0x51, 0x8b, 0x45, 0x08}},                          /* rumble_stop_entry */
        {0x778376, 7, {0xc7, 0x40, 0x3c, 0xff, 0xff, 0xff, 0xff}},                          /* rumble_infinite */
        {0x86c78c,
         16,
         {0x20, 0x1c, 0x54, 0x13, 0x33, 0x8e, 0xd0, 0x11, 0x9a, 0xd0, 0x00, 0xa0, 0xc9, 0xa0, 0x6e,
          0x35}},                                            /* rumble_constant_guid */
        {0x7789b0, 6, {0x8b, 0x45, 0x0c, 0x89, 0x45, 0xc0}}, /* rumble_magnitude */
        {0x7789a1,
         15,
         {0x0f, 0xb6, 0x91, 0x80, 0x00, 0x00, 0x00, 0x85, 0xd2, 0x0f, 0x85, 0xdc, 0x00, 0x00,
          0x00}},                                                  /* rumble_active_guard */
        {0x778a24, 5, {0x68, 0x40, 0x01, 0x00, 0x20}},             /* rumble_params_flags */
        {0x778a54, 7, {0x68, 0x00, 0x00, 0x00, 0x80, 0x6a, 0x01}}, /* rumble_start_flags */
        {0x778ad2, 7, {0xc6, 0x80, 0x80, 0x00, 0x00, 0x00, 0x00}}, /* rumble_active_clear */
    };
    u32 i;
    for (i = 0; i < COUNT(guards); i++)
        if (!match(guards[i].va, guards[i].bytes, guards[i].n))
            return 0;
    if (!check_call(PSU_PAD_INIT_SITE, PSU_PAD_INIT) || !patch_call(PSU_PAD_INIT_SITE, (u32)hook_input_pad_init))
        return 0;
    if (!check_call(PSU_PAD_UPDATE_SITE, PSU_PAD_UPDATE) ||
        !patch_call(PSU_PAD_UPDATE_SITE, (u32)hook_input_pad_update))
        return 0;
    if (!check_call(PSU_PAD_SHUTDOWN_SITE, PSU_PAD_SHUTDOWN) ||
        !patch_call(PSU_PAD_SHUTDOWN_SITE, (u32)hook_input_pad_shutdown))
        return 0;
    if (!check_call(PSU_PAD_RUMBLE_START_SITE, PSU_PAD_RUMBLE_START) ||
        !patch_call(PSU_PAD_RUMBLE_START_SITE, (u32)hook_input_pad_rumble_start))
        return 0;
    if (!check_call(PSU_PAD_RUMBLE_STOP_SITE, PSU_PAD_RUMBLE_STOP) ||
        !patch_call(PSU_PAD_RUMBLE_STOP_SITE, (u32)hook_input_pad_rumble_stop))
        return 0;
    return 1;
}
static int prepare_input(void)
{
    static const u8 factory_sig[] = PSU_INPUT_FACTORY_SIG;
    static const u8 factory_release_sig[] = PSU_INPUT_FACTORY_RELEASE_SIG;
    static const u8 mouse_create_sig[] = PSU_INPUT_MOUSE_CREATE_SIG;
    static const u8 keyboard_create_sig[] = PSU_INPUT_KEYBOARD_CREATE_SIG;
    static const u8 joystick_create_sig[] = PSU_INPUT_JOYSTICK_CREATE_SIG;
    static const u8 enum_sig[] = PSU_INPUT_ENUM_SIG;
    static const u8 mouse_state_sig[] = PSU_INPUT_MOUSE_STATE_SIG;
    static const u8 joystick_state_sig[] = PSU_INPUT_JOYSTICK_STATE_SIG;
    static const u8 mouse_release_sig[] = PSU_INPUT_MOUSE_RELEASE_SIG;
    static const u8 keyboard_release_sig[] = PSU_INPUT_KEYBOARD_RELEASE_SIG;
    static const u8 joystick_release_sig[] = PSU_INPUT_JOYSTICK_RELEASE_SIG;
    static const u8 factory_args_sig[] = PSU_INPUT_FACTORY_ARGS_SIG;
    static const u8 factory_thunk_sig[] = PSU_INPUT_FACTORY_THUNK_SIG;
    static const u8 factory_release_guard_sig[] = PSU_INPUT_FACTORY_RELEASE_GUARD_SIG;
    static const u8 mouse_create_args_sig[] = PSU_INPUT_MOUSE_CREATE_ARGS_SIG;
    static const u8 keyboard_create_args_sig[] = PSU_INPUT_KEYBOARD_CREATE_ARGS_SIG;
    static const u8 joystick_create_args_sig[] = PSU_INPUT_JOYSTICK_CREATE_ARGS_SIG;
    static const u8 enum_args_sig[] = PSU_INPUT_ENUM_ARGS_SIG;
    static const u8 mouse_state_args_sig[] = PSU_INPUT_MOUSE_STATE_ARGS_SIG;
    static const u8 joystick_state_args_sig[] = PSU_INPUT_JOYSTICK_STATE_ARGS_SIG;
    static const u8 mouse_guid_sig[] = PSU_INPUT_MOUSE_GUID_SIG;
    static const u8 keyboard_guid_sig[] = PSU_INPUT_KEYBOARD_GUID_SIG;
    static const u8 factory_iid_sig[] = PSU_INPUT_FACTORY_IID_SIG;
    if (feature_enabled(FEATURE_MODERN_CONTROLLER) && !prepare_modern_input())
        return -1;
    if (!match(PSU_INPUT_FACTORY_ARGS_SITE, factory_args_sig, COUNT(factory_args_sig)))
        return -1;
    if (!match(PSU_INPUT_FACTORY_THUNK_SITE, factory_thunk_sig, COUNT(factory_thunk_sig)))
        return -1;
    if (!match(PSU_INPUT_FACTORY_RELEASE_GUARD_SITE, factory_release_guard_sig, COUNT(factory_release_guard_sig)))
        return -1;
    if (!match(PSU_INPUT_MOUSE_CREATE_ARGS_SITE, mouse_create_args_sig, COUNT(mouse_create_args_sig)))
        return -1;
    if (!match(PSU_INPUT_KEYBOARD_CREATE_ARGS_SITE, keyboard_create_args_sig, COUNT(keyboard_create_args_sig)))
        return -1;
    if (!match(PSU_INPUT_JOYSTICK_CREATE_ARGS_SITE, joystick_create_args_sig, COUNT(joystick_create_args_sig)))
        return -1;
    if (!match(PSU_INPUT_ENUM_ARGS_SITE, enum_args_sig, COUNT(enum_args_sig)))
        return -1;
    if (!match(PSU_INPUT_MOUSE_STATE_ARGS_SITE, mouse_state_args_sig, COUNT(mouse_state_args_sig)))
        return -1;
    if (!match(PSU_INPUT_JOYSTICK_STATE_ARGS_SITE, joystick_state_args_sig, COUNT(joystick_state_args_sig)))
        return -1;
    if (!match(PSU_INPUT_MOUSE_GUID_SITE, mouse_guid_sig, COUNT(mouse_guid_sig)))
        return -1;
    if (!match(PSU_INPUT_KEYBOARD_GUID_SITE, keyboard_guid_sig, COUNT(keyboard_guid_sig)))
        return -1;
    if (!match(PSU_INPUT_FACTORY_IID_SITE, factory_iid_sig, COUNT(factory_iid_sig)))
        return -1;
    if (!stage_input_call(PSU_INPUT_FACTORY_SITE, factory_sig, COUNT(factory_sig), 0, 0, (u32)hook_input_factory))
        return -1;
    if (!stage_input_call(PSU_INPUT_FACTORY_RELEASE_SITE, factory_release_sig, COUNT(factory_release_sig),
                          "\xff\x35\x70\xc7\xa6\x00", 6, (u32)hook_input_factory_release))
        return -1;
    if (!stage_input_call(PSU_INPUT_MOUSE_CREATE_SITE, mouse_create_sig, COUNT(mouse_create_sig),
                          "\xff\x35\x70\xc7\xa6\x00", 6, (u32)hook_input_mouse_create))
        return -1;
    if (!stage_input_call(PSU_INPUT_KEYBOARD_CREATE_SITE, keyboard_create_sig, COUNT(keyboard_create_sig),
                          "\xff\x35\x70\xc7\xa6\x00", 6, (u32)hook_input_keyboard_create))
        return -1;
    if (!stage_input_call(PSU_INPUT_JOYSTICK_CREATE_SITE, joystick_create_sig, COUNT(joystick_create_sig),
                          "\xff\x35\x70\xc7\xa6\x00", 6, (u32)hook_input_joystick_create))
        return -1;
    if (!stage_input_call(PSU_INPUT_ENUM_SITE, enum_sig, COUNT(enum_sig), "\xff\x35\x70\xc7\xa6\x00", 6,
                          (u32)hook_input_enum))
        return -1;
    if (!stage_input_call(PSU_INPUT_MOUSE_STATE_SITE, mouse_state_sig, COUNT(mouse_state_sig), "\x8b\x45\xf8\xff\x30",
                          5, (u32)hook_input_mouse_state))
        return -1;
    if (!stage_input_call(PSU_INPUT_JOYSTICK_STATE_SITE, joystick_state_sig, COUNT(joystick_state_sig), "\xff\x75\xf0",
                          3, (u32)hook_input_joystick_state))
        return -1;
    if (!stage_input_call(PSU_INPUT_MOUSE_RELEASE_SITE, mouse_release_sig, COUNT(mouse_release_sig),
                          "\x8b\x45\xfc\xff\x30", 5, (u32)hook_input_mouse_release))
        return -1;
    if (!stage_input_call(PSU_INPUT_KEYBOARD_RELEASE_SITE, keyboard_release_sig, COUNT(keyboard_release_sig),
                          "\xff\x35\x28\x15\xa7\x00", 6, (u32)hook_input_keyboard_release))
        return -1;
    if (!stage_input_call(PSU_INPUT_JOYSTICK_RELEASE_SITE, joystick_release_sig, COUNT(joystick_release_sig),
                          "\x8b\x45\xfc\xff\x70\x2c", 6, (u32)hook_input_joystick_release))
        return -1;
    return 1;
}
