#pragma once
/* Preferred-image virtual addresses for documented native data. Only the
   AOTI offline reference has verified anchors; every other executable gets a
   null table and its engine fields report unavailable instead of reading a
   guessed address. Sources: docs/research/aoti-offline.md,
   research/aoti-offline/{TIMING.md,CSD-CAST-COORDINATES.md,INPUT.md,
   AUDIO-TOPOLOGY.md,AUDIO-GAIN.md,DISPLAY-MODE-CONSUMERS.md,fields.tsv} and
   profiles/aoti_offline.h. */
#include <cstdint>

namespace psu_debug
{
enum : unsigned
{
    EXEC_AOTI_OFFLINE = 1
};
struct EngineAnchors
{
    /* Display and device (aoti-offline.md; profiles/aoti_offline.h). */
    uint32_t screen_width, screen_height, display_mode, device_ptr, hwnd;
    /* Timing and field state (aoti-offline.md, TIMING.md). */
    uint32_t frame_tick, frame_rate, field_state, field_root, field_transition;
    /* Camera and lights (aoti-offline.md, TIMING.md, RADAR-CAMERA.md). */
    uint32_t camera_index, camera_table, shared_view, light_records, light_count, renderer_ptr;
    /* CSD canvas records (CSD-CAST-COORDINATES.md) and icon queue pointer. */
    uint32_t csd_canvas0, csd_canvas1, icon_queue_ptr;
    /* Native joystick records (INPUT.md, aoti-offline.md). */
    uint32_t joystick_devices, joystick_actions;
    /* Audio owners (AUDIO-TOPOLOGY.md, AUDIO-GAIN.md). */
    uint32_t audio_se_owner_ptr, audio_bgm_owner_ptr;
    /* Native runtime quality bytes (aoti-offline.md). */
    uint32_t rate_tier, posteffect_disable;
    /* Camera core fixed offsets (TIMING.md). */
    uint32_t camera_view_off, camera_inverse_off, camera_projection_off, camera_direction_off;
    /* Native light record layout (TIMING.md, fields.tsv). */
    /* Enabled/type sit before the traversal cursor (TIMING.md). */
    uint32_t light_stride, light_enabled_back, light_type_back, light_position_off, light_direction_off;
    uint32_t light_records_end, renderer_dirty_off;
    /* Audio SE owner offsets (AUDIO-TOPOLOGY.md, AUDIO-GAIN.md). */
    uint32_t se_active_count_off, se_listener_origin_off, se_listener_look_off, se_gain_off, se_focus_off,
        se_records_off, se_record_stride;
    uint32_t canvas_width_off, canvas_height_off, canvas_inv_width_off, canvas_inv_height_off,
        canvas_origin_x_off, canvas_origin_y_off, canvas_aspect_off;
    uint32_t icon_queue_count_off, icon_queue_buffer_off;
};
inline const EngineAnchors* engine_anchors(unsigned executable)
{
    static const EngineAnchors aoti_offline = {
        0x00a6c750u, 0x00a6c754u, 0x0093fe90u, 0x00a6c760u, 0x00a6c76cu,
        0x009a3824u, 0x009a3830u, 0x00d532f8u, 0x00d61c60u, 0x00d53320u,
        0x00d5cf5cu, 0x00d50f30u, 0x00a5df70u, 0x00d6d198u, 0x00d6d134u, 0x00d5d9e0u,
        0x00a715fcu, 0x00a71618u, 0x00d5e8b8u,
        0x00a712f8u, 0x00a71400u,
        0x00a6aa7cu, 0x00a6aa80u,
        0x009a3af8u, 0x009a3aefu,
        0x10u, 0x50u, 0x90u, 0xd0u,
        0xc8u, 0x34u, 0x30u, 0x60u, 0x6cu, 0x00d6d7d8u, 0x42u,
        0x5ccu, 0x594u, 0x5a0u, 0x5acu, 0x5d8u, 0x14u, 0x2cu,
        0x0u, 0x4u, 0x8u, 0xcu, 0x10u, 0x14u, 0x18u,
        0x24u, 0x28u};
    return executable == EXEC_AOTI_OFFLINE ? &aoti_offline : nullptr;
}
inline constexpr unsigned LIGHT_CAPACITY = 8;
inline constexpr unsigned JOYSTICK_PADS = 2;
} // namespace psu_debug
