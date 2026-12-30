/* Optional linked C++ frontend. No ImGui work in DllMain or patch prepare. */
#ifdef PSU_WITH_IMGUI
#include "../core/debug_monitor.inc"
#include "../core/debug_controls.h"
static DebugMonitor debug_monitor;
static PsuDebugCommand debug_af_pending;
static PsuDebugCommand debug_socket_pending;
static u32 debug_socket_has_pending;
static u32 debug_ui_pending, debug_ui_generation;
static int debug_ui_available(void)
{
    return feature_enabled(FEATURE_LIVE_UI_TEST) && render_ready &&
           eligible(*(volatile u32*)PSU_SCREEN_WIDTH, *(volatile u32*)PSU_SCREEN_HEIGHT);
}
/* After the native pacer, after any B replay, before the next native update.
   Do not change scale during a draw or replay; discard stale device requests. */
static void debug_ui_after_pace(void)
{
    u32 next = debug_ui_pending;
    if (!next || b_active || render_scene_open)
        return;
    debug_ui_pending = 0;
    if (!debug_ui_available() || debug_ui_generation != render_generation || g_capture_active || g_capture_requested ||
        next < 50 || next > 100 || next == ui_scale_percent)
        return;
    ui_scale_percent = next;
    /* The next native frame must rebuild all UI queues before replay. */
    b_armed = 0;
    b_warm = 0;
    b_font.valid = 0;
}
static unsigned debug_live_available(void)
{
    if (g_capture_active || g_capture_requested)
        return 0;
    unsigned b = b_registered && !b_failed && !b_control_pending
                     ? (PSU_TEST_RATE | PSU_TEST_CAMERA | PSU_TEST_LOD | PSU_TEST_B_ACTION)
                     : 0;
    return b | (gp_live_prepared(FEATURE_MESH_FILTER) ? PSU_TEST_AF : 0) |
           (gp_live_available() ? PSU_TEST_GRAPHICS : 0) | (debug_ui_available() ? PSU_TEST_UI_SCALE : 0) |
           (scene_live_available() ? PSU_TEST_FOV : 0);
}
static void debug_live_queue(const PsuDebugCommand* c)
{
    if (b_active || !debug_command_valid(c, debug_live_available()))
        return;
    if (c->mask & PSU_TEST_FOV)
    {
        scene_live_queue(c->fov_percent);
        return;
    }
    if (c->mask & PSU_TEST_UI_SCALE)
    {
        debug_ui_pending = c->ui_scale;
        debug_ui_generation = render_generation;
        return;
    }
    if (c->mask & PSU_TEST_GRAPHICS)
    {
        gp_live_queue(c->graphics_action, c->graphics_value);
        return;
    }
    if (c->mask & PSU_TEST_AF)
    {
        debug_af_pending.mask = PSU_TEST_AF;
        debug_af_pending.af = c->af;
    }
    if (c->mask & PSU_TEST_RATE)
        b_debug_request_rate(c->rate);
    if ((c->mask & PSU_TEST_CAMERA) && c->camera != (unsigned)b_config_camera)
        b_debug_request(B_CTL_CAMERA);
    if ((c->mask & PSU_TEST_LOD) && c->lod != (unsigned)b_config_lod_pose)
        b_debug_request(B_CTL_LOD);
    if (c->mask & PSU_TEST_B_ACTION)
        b_debug_request(c->b_action);
}
static void debug_live_begin(void)
{
    if (!b_active && debug_af_pending.mask)
    {
        if (debug_command_valid(&debug_af_pending, debug_live_available()))
        {
            mf_toggle(debug_af_pending.af);
        }
        debug_af_pending.mask = 0;
    }
}
static void debug_live_snapshot(PsuDebugSnapshot* s)
{
    b_debug_snapshot(&s->highfps);
    gp_live_snapshot(&s->graphics);
    s->live_available = debug_live_available();
    s->live_pending = (b_control_pending ? PSU_TEST_B_ACTION : 0) | debug_af_pending.mask |
                      (debug_ui_pending ? PSU_TEST_UI_SCALE : 0) | (scene_live_pending.percent ? PSU_TEST_FOV : 0);
    s->fov_percent = scene_fov_percent;
    s->fov_changes = scene_live_changes;
    s->fov_marked = scene_live_marked;
    s->fov_rejected = scene_live_rejected;
    s->live_rate = b_config_rate;
    s->live_camera = b_config_camera;
    s->live_lod = b_config_lod_pose;
    s->live_af = gp_live_prepared(FEATURE_MESH_FILTER) &&
                 ((debug_af_pending.mask & PSU_TEST_AF) ? debug_af_pending.af : mf_live_enabled);
    s->replay_failed = b_failed;
    s->replay_good = b_completed;
    s->replay_late = b_late;
    s->replay_guard = b_guard;
    s->af_limit = mf_limit;
    s->af_fault = mf_fault;
    s->af_draws = g_af_draws;
    s->af_samplers = g_af_samplers;
    s->native_pose_options = (b_config_model ? 1u : 0) | (b_config_native ? 2u : 0);
}
#include "native_ui_gallery.inc"
/* Only populate pointers immediately before synchronous overlay draw. */
static void debug_preview_snapshot(PsuGraphicsLive* g)
{
    for(u32 i=0;i<DB_COUNT;++i)g->buffers[i]=(PsuGraphicsBuffer){0};
    if(g_capture_modes.active||g_capture_active||ms_scene_lost||g_multithread||g_recording||pw_poisoned)return;
    if(!dn_fault&&dn_dev==render_device&&dn_frame==g_frames&&dn_draws&&dn_tex)
        g->buffers[DB_GEOMETRY]=(PsuGraphicsBuffer){dn_tex,dn_w,dn_h};
    if(!ao_live_fault&&ao_live_dev==render_device&&ao_pending_frame==g_frames&&ao_pending_texture) {
        g->buffers[DB_AO_RAW]=(PsuGraphicsBuffer){ao_live_tex[2],ao_live_w,ao_live_h};
        g->buffers[DB_AO_FILTERED]=(PsuGraphicsBuffer){ao_pending_texture,ao_live_w,ao_live_h};
    }
#if PSU_BLOOM_OPTICAL
    if(gb_dev==render_device&&gb_glow_valid&&gb_glow_frame==g_frames&&(pw_active&(1u<<PW_GLARE)))
        g->buffers[DB_GLOW]=(PsuGraphicsBuffer){gb_glow_tex,gb_glow_w,gb_glow_h};
#endif
    if(!gb_fault&&gb_dev==render_device&&gb_preview_frame==g_frames&&(pw_active&(1u<<PW_BLOOM))) {
        u32 i=gb_preview_result;
        if(gb_preview_mask&(1u<<i))g->buffers[DB_BLOOM]=(PsuGraphicsBuffer){gb_tex[i],gb_preview_size[i].w,gb_preview_size[i].h};
        i=gb_preview_shape;
        if(i&&(gb_preview_mask&(1u<<i)))g->buffers[DB_GLARE]=(PsuGraphicsBuffer){gb_tex[i],gb_preview_size[i].w,gb_preview_size[i].h};
    }
}
/* Refresh every live value on the game thread regardless of whether the
   overlay is drawn this frame. The contract reads this refreshed view; the
   socket service also runs from a native timing event while the overlay is
   hidden or the game is unfocused. */
static void debug_refresh_live(DebugMonitor* m)
{
    PsuDebugSnapshot* s = &m->snapshot;
    s->width = *(volatile u32*)PSU_SCREEN_WIDTH;
    s->height = *(volatile u32*)PSU_SCREEN_HEIGHT;
    s->ui_scale_percent = ui_scale_percent;
    debug_live_snapshot(s);
    s->gallery_status = gallery_status;
    s->gallery_fixture = gallery_fixture;
    s->gallery_pending = gallery_action;
    s->executable = (unsigned)active_executable;
    s->debug_mode = (unsigned)m->mode;
    if (active_executable == PSU_EXEC_AOTI_OFFLINE && !gallery_action && !b_active)
        s->live_available |= PSU_TEST_GALLERY;
}
/* LARGE_INTEGER ABI: pointer to a signed 64-bit value. These imports exist
   only in the native ImGui build; the lean DLL stays unchanged. */
API BOOL WIN QueryPerformanceFrequency(long long*);
API BOOL WIN QueryPerformanceCounter(long long*);
static long long debug_frequency;
static u32 debug_last_gate, debug_last_result, debug_seen_events;
/* Report each event/gate/result once per process, not every frame or focus transition. */
static void debug_log_once(u32* seen, u32 id, const char* message)
{
    char line[160], *p = line;
    const char* end = line + sizeof(line) - 3;
    if (id >= 32 || (*seen & (1u << id)))
        return;
    *seen |= 1u << id;
    p = put(p, end, "debug overlay: ");
    p = put(p, end, message);
    emit("overlay", line, p, sizeof(line));
}
static void debug_log_result(int result)
{
    static const char* const messages[] = {"unknown frame result",
                                           "not ready",
                                           "GetRenderTarget failed",
                                           "GetBackBuffer failed",
                                           "active target differs from backbuffer",
                                           "backbuffer descriptor failed",
                                           "ImGui backend initialization failed",
                                           "ImGui resource recreation failed",
                                           "empty draw data (may be normal on first frame)",
                                           "draw data submitted (pixels unverified)",
                                           "font texture upload pending",
                                           "preview restore failed; post workspace quarantined"};
    if (result > 0 && (u32)result < COUNT(messages))
        debug_log_once(&debug_last_result, (u32)result, messages[result]);
}
static void debug_timing_event(const TimingEvent* e, void* c)
{
    DebugMonitor* m = (DebugMonitor*)c;
    debug_timing(m, e);
    if (e->event == TIMING_AFTER_PACE)
    {
        PsuDebugCommand socket_command = {0};
        debug_refresh_live(m);
        if (psu_debug_service(&m->snapshot, &socket_command, (unsigned)active_executable) && socket_command.mask)
        {
            debug_socket_pending = socket_command;
            debug_socket_has_pending = 1;
        }
        debug_ui_after_pace();
        gallery_after_pace();
    }
}
static void debug_input_event(const InputEvent* e, void* c)
{
    debug_input((DebugMonitor*)c, e);
}
static void debug_render_event(const RenderEvent* e, void* c)
{
    DebugMonitor* m = (DebugMonitor*)c;
    int down = 0, focused = 0, action;
    if (e->event == RENDER_CREATED || e->event == RENDER_BEFORE_RESET || e->event == RENDER_BEFORE_RELEASE ||
        (e->event == RENDER_PRESENT && e->result < 0))
        scene_live_cancel();
    if (e->event == RENDER_CREATED)
        debug_log_once(&debug_seen_events, 1, "final device observed");
    if (e->event == RENDER_BEGIN)
    {
        debug_log_once(&debug_seen_events, 2, "BeginScene observed");
        if (e->ready && e->scene_open && e->result >= 0)
            debug_live_begin();
    }
    if (e->event == RENDER_PRESENT)
        debug_log_once(&debug_seen_events, 3, "Present observed");
    if (e->event == RENDER_BEFORE_END)
    {
        debug_log_once(&debug_seen_events, 4, "before EndScene observed");
        focused = input_has_focus(*(HANDLE volatile*)PSU_GAME_HWND);
        if (!focused)
            scene_live_cancel();
        /* Track held keys even when unfocused to suppress stale edges. */
        down = input_key_down(0x79) ? 1 : 0; /* F10 */
        if (input_key_down(0x11))
            down |= 2; /* Ctrl */
        if (input_key_down(0x10))
            down |= 4; /* Shift */
        if (input_key_down(0x12))
            down |= 8; /* Alt */
        if (input_key_down(0x7a))
            down |= 16; /* F11 */
        if (input_key_down(0x1b))
            down |= 32; /* Escape */
    }
    action = debug_render(m, e, down, focused);
    if (e->event == RENDER_BEFORE_END)
    {
        if (!focused)
            debug_log_once(&debug_last_gate, 1, "waiting for game focus");
        else if (m->mode == 0)
            debug_log_once(&debug_last_gate, 2, "hidden (F10 to show)");
        else if (!e->ready || !e->scene_open)
            debug_log_once(&debug_last_gate, 3, "waiting for ready open scene");
        else if (action & DEBUG_DRAW)
            debug_log_once(&debug_last_gate, 4, "drawing requested");
    }
    if (e->event == RENDER_CREATED)
    {
        debug_frequency = 0;
        QueryPerformanceFrequency(&debug_frequency);
    }
    if (e->event == RENDER_PRESENT)
    {
        long long tick = 0;
        if (debug_frequency > 0 && QueryPerformanceCounter(&tick) && tick >= 0)
            debug_rate_observe(m, (unsigned long long)tick, (unsigned long long)debug_frequency, e->result >= 0);
        else
            debug_rate_reset(m);
    }
    if (action & DEBUG_SHUTDOWN)
        psu_debug_shutdown();
    if (action & DEBUG_INVALIDATE)
        psu_debug_invalidate();
    if (e->event == RENDER_BEFORE_END && !(action & DEBUG_DRAW)) {
        gb_preview_request=0;
        psu_debug_input_reset();
    }
    if (action & DEBUG_DRAW)
    {
        PsuDebugCommand c = {0};
        debug_refresh_live(m);
        debug_preview_snapshot(&m->snapshot.graphics);
        int result=psu_debug_frame(e->device, &m->snapshot, *(HANDLE volatile*)PSU_GAME_HWND, !b_active, &c);
        debug_log_result(result);
        if(result==PSU_DEBUG_PREVIEW_RESTORE_FAILED)pw_poisoned=1;
        for(u32 i=0;i<DB_COUNT;++i)m->snapshot.graphics.buffers[i]=(PsuGraphicsBuffer){0};
        gb_preview_request=(result==PSU_DEBUG_SUBMITTED&&(m->mode&PSU_DEBUG_MODE_WORKSPACE))?psu_debug_preview_request():0;
        if (c.mask == PSU_TEST_GALLERY)
        {
            if (debug_command_valid(&c, m->snapshot.live_available))
            {
                gallery_action = c.gallery_action;
                gallery_generation = render_generation;
            }
        }
        else if (c.mask)
            debug_live_queue(&c);
        else if (debug_socket_has_pending)
        {
            debug_live_queue(&debug_socket_pending);
            debug_socket_has_pending = 0;
        }
    }
    else if (debug_socket_has_pending)
    {
        debug_live_queue(&debug_socket_pending);
        debug_socket_has_pending = 0;
    }
    if(e->event==RENDER_BEFORE_END) {
        gb_preview_release();
#if PSU_BLOOM_OPTICAL
        gb_glow_release(!pw_poisoned);
#endif
    }
}
static void debug_register(void)
{
    debug_monitor.snapshot.size_index = 1; /* Normal compact scale */
    debug_monitor.mode = PSU_DEBUG_MODE_WORKSPACE; /* Debug build: workspace open without a key. */
    debug_monitor.snapshot.features = enabled_features;
    debug_monitor.snapshot.patches = plan_write_count();
    debug_monitor.snapshot.signatures = plan_verified_count();
    render_subscribe(debug_render_event, &debug_monitor);
    timing_subscribe(debug_timing_event, &debug_monitor);
    if (feature_enabled(FEATURE_INPUT))
        input_subscribe(debug_input_event, &debug_monitor);
}
#endif
