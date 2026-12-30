/* Override slot 5 in memory, not on disk. Both window and device readers use
   this six-pair table. Preserve all other slots, even in the supplied 4K EXE. */
static int prepare_resolution(void)
{
    static const u32 native[] = {640, 480, 800, 600, 1024, 768, 1280, 960, 1280, 1024, 1280, 720};
    static const u32 modified[] = {3840, 2160, 800, 600, 1024, 768, 3840, 2160, 1280, 1024, 3840, 2160};
    static const u8 window_read[] = {0x83, 0x7d, 0xf4, 0x06, 0x73, 0x1a, 0x8b, 0x55, 0xf4, 0x8b,
                                     0x04, 0xd5, 0x2c, 0x9d, 0x85, 0x00, 0x89, 0x45, 0xe4, 0x8b,
                                     0x4d, 0xf4, 0x8b, 0x14, 0xcd, 0x30, 0x9d, 0x85, 0x00};
    static const u8 device_read[] = {0x83, 0x7d, 0xf0, 0x06, 0x73, 0x21, 0x8b, 0x55, 0xf0, 0x8b, 0x04,
                                     0xd5, 0x2c, 0x9d, 0x85, 0x00, 0xa3, 0x50, 0xc7, 0xa6, 0x00, 0x8b,
                                     0x4d, 0xf0, 0x8b, 0x14, 0xcd, 0x30, 0x9d, 0x85, 0x00};
    u8 b[8];
    u32 i;
    const u32* expected;
    if (!display_width || !display_size_valid(display_width, display_height))
        return -1;
    if (!match(PSU_RESOLUTION_WINDOW_READ, window_read, COUNT(window_read)) ||
        !match(PSU_RESOLUTION_DEVICE_READ, device_read, COUNT(device_read)))
        return -1;
    if (!image_range(PSU_RESOLUTION_TABLE, sizeof(native)))
        return -1;
    expected = (*(const u32*)PSU_RESOLUTION_TABLE == native[0]) ? native : modified;
    for (i = 0; i < 10; i++)
        if (!check_u32(PSU_RESOLUTION_TABLE + 4 * i, expected[i]))
            return -1;
    encode_u32(b, expected[10]);
    encode_u32(b + 4, expected[11]);
    if (!match(PSU_RESOLUTION_TABLE + 40, b, 8))
        return -1;
    encode_u32(b, display_width);
    encode_u32(b + 4, display_height);
    return stage_patch(PSU_RESOLUTION_TABLE + 40, b, 8) ? 1 : -1;
}
