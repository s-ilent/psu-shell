/* Shared-shell graphics port. No COM interception, standalone proxy, or second INI. */
#include "graphics_path.h"
#define GVT(o) (*(void***)(o))
#define GM(o, n, T) ((T)GVT(o)[n])
typedef long GHR;
typedef GHR(WIN* G0)(void*);
typedef u32(WIN* GU0)(void*);
typedef GHR(WIN* Gout)(void*, void*);
typedef GHR(WIN* Gset)(void*, u32, u32);
typedef GHR(WIN* Gget)(void*, u32, u32*);
typedef GHR(WIN* Gget2)(void*, u32, u32, u32*);
typedef GHR(WIN* Gset2)(void*, u32, u32, u32);
typedef GHR(WIN* Gobj)(void*, u32, void**);
typedef GHR(WIN* Gbind)(void*, u32, void*);
typedef GHR(WIN* Gshader)(void*, const u32*, void**);
typedef GHR(WIN* Gcode)(void*, void*, u32*);
typedef struct
{
    u32 w, h, format, count, ms, quality, swap, window, windowed, auto_depth, depth, flags, refresh, interval;
} GPP;
typedef struct
{
    u32 format, type, usage, pool, ms, quality, w, h;
} GDesc;
typedef void*(WIN* Gcreate)(u32);
typedef GHR(WIN* Gdevice)(void*, u32, u32, void*, u32, GPP*, void**);
typedef GHR(WIN* Gpresent)(void*, const void*, const void*, void*, const void*);
typedef GHR(WIN* Greset)(void*, GPP*);
typedef GHR(WIN* Gdraw)(void*, u32, u32, u32);
typedef GHR(WIN* Gdrawidx)(void*, u32, int, u32, u32, u32, u32);
typedef GHR(WIN* Gdrawup)(void*, u32, u32, const void*, u32);
typedef GHR(WIN* Gdrawidxup)(void*, u32, u32, u32, u32, const void*, u32, const void*, u32);
static u32 g_frames, g_start, g_limit, g_af_draws, g_draws, g_shader_count, g_events, g_event_limit = 6000,
                                                                                      g_multithread, g_recording;
static u32 g_capture_requested;
static u32 g_capture_active, g_capture_index, g_auto_done = 1, g_capture_truncated, g_capture_debug_views;
static u32 g_live_ao, g_soft_particles, g_ao_phases = 2;
static u32 gl_enabled, g_fixed_trace, g_af_samplers, g_af_candidates, g_af_skipped, g_draw_failures;
static HANDLE g_capture_file, gp_module;
static int g_capture_io_failed;
static int gp_paths_ok, gp_initialized;
static u32 gp_windowed, gp_window_known;
static char g_game_dir[270], g_output_dir[300], g_log_path[340], g_ini_path[300], g_trigger_path[300];
static void g_signal(void)
{
} /* no competing hotkey or audible default */
static void g_emit(char* line, char* p)
{
    u32 n, bytes, saved = GetLastError();
    char record[LOG_RECORD_CAP];
    if (p < line)
        return;
    bytes = log_record(record, sizeof(record), "graphics", line, (u32)(p - line));
    if (!bytes)
        return;
    if (g_capture_file)
    {
        if (!WriteFile(g_capture_file, record, bytes, &n, 0) || n != bytes)
            g_capture_io_failed = 1;
    }
    else
        log_write(record, bytes);
    SetLastError(saved);
}
static void g_msg(const char* s)
{
    char b[200];
    g_emit(b, put(b, b + sizeof(b) - 3, s));
}
/* Legacy diagnostic appenders: migrate remaining call sites separately.
   Path construction and free-form messages no longer use these. */
#define put gp_put
#define hex gp_hex
#define dec gp_dec
static char* put(char* p, const char* s)
{
    while (*s)
        *p++ = *s++;
    return p;
}
static char* hex(char* p, u32 n)
{
    int i;
    p = put(p, "0x");
    for (i = 28; i >= 0; i -= 4)
        *p++ = "0123456789ABCDEF"[(n >> i) & 15];
    return p;
}
static char* dec(char* p, u32 n)
{
    char b[10];
    int i = 0;
    do
    {
        b[i++] = (char)('0' + n % 10);
        n /= 10;
    } while (n);
    while (i)
        *p++ = b[--i];
    return p;
}
static char* g_num(char* p, const char* key, u32 val)
{
    return dec(put(p, key), val);
}
static char* g_hex(char* p, const char* key, u32 val)
{
    return hex(put(p, key), val);
}
static int g_trace(void)
{
    if (!g_capture_active || g_frames < g_start || g_frames - g_start >= g_limit)
        return 0;
    if (g_events >= g_event_limit)
    {
        if (!g_capture_truncated)
        {
            g_capture_truncated = 1;
            g_msg("frame event limit reached; incomplete detail");
        }
        return 0;
    }
    ++g_events;
    return 1;
}
typedef GHR(WIN* Gsurface_create)(void*, u32, u32, u32, u32, u32, int, void**, HANDLE*);
typedef GHR(WIN* Gtex_create)(void*, u32, u32, u32, u32, u32, u32, void**, HANDLE*);
typedef GHR(WIN* Gstretch)(void*, void*, const void*, void*, const void*, u32);
typedef struct
{
    u32 adapter, type;
    HANDLE window;
    u32 behavior;
} GPDeviceCreation;
typedef GHR(WIN* GPCheckMS)(void*, u32, u32, u32, int, u32, u32*);
typedef GHR(WIN* GMode)(void*, u32, void*);
typedef GHR(WIN* GMatch)(void*, u32, u32, u32, u32, u32);
typedef GHR(WIN* GAIdentifier)(void*, u32, u32, void*);
typedef GHR(WIN* GAFormat)(void*, u32, u32, u32, u32, u32, u32);
static int gp_ms_caps(void* d, u32 color, u32 depth, u32 samples)
{
    GPDeviceCreation c;
    void* f = 0;
    u32 mode[4], cq = 0, dq = 0;
    int ok = 0;
    if (!gp_window_known || GM(d, 9, Gout)(d, &c) < 0 || GM(d, 6, Gout)(d, &f) < 0 || !f)
        return 0;
    if (GM(f, 8, GMode)(f, c.adapter, mode) >= 0 &&
        GM(f, 12, GMatch)(f, c.adapter, c.type, mode[3], color, depth) >= 0 &&
        GM(f, 11, GPCheckMS)(f, c.adapter, c.type, color, gp_windowed, samples, &cq) >= 0 &&
        GM(f, 11, GPCheckMS)(f, c.adapter, c.type, depth, gp_windowed, samples, &dq) >= 0 && cq && dq)
        ok = 1;
    GM(f, 2, GU0)(f);
    return ok;
}
#define MS_CHECK_CAPS(d, c, z, n) gp_ms_caps(d, c, z, n)
#include "graphics_capture_bundle.inc"
#include "graphics_capture_modes.inc"
static GCaptureModes g_capture_modes;
static u32 g_compare_capture;
static void g_compare_begin(void);
static int gp_capture_paths(u32 index)
{
    char name[360], digits[11], view_suffix[] = "-view-0.png";
    *dec(digits, index) = 0; /* u32: at most ten decimal digits. */
    if (!gp_path_join(name, COUNT(name), g_output_dir, "PSU-Graphics-Capture-") ||
        !gp_path_join(name, COUNT(name), name, digits) ||
        !gp_path_join(g_bundle_path, COUNT(g_bundle_path), name, ".zip") ||
        !gp_path_join(g_capture_path, COUNT(g_capture_path), name, ".log") ||
        !gp_path_join(g_picture_path, COUNT(g_picture_path), name, ".png") ||
        !gp_path_join(g_depth_picture_path, COUNT(g_depth_picture_path), name, "-depthnormals.dds") ||
        !gp_path_join(g_ao_paths[0], COUNT(g_ao_paths[0]), name, "-ao-raw.png") ||
        !gp_path_join(g_ao_paths[1], COUNT(g_ao_paths[1]), name, "-ao-filtered.png") ||
        !gp_path_join(g_material_ao_paths[0], COUNT(g_material_ao_paths[0]), name, "-material-baseline.png") ||
        !gp_path_join(g_material_ao_paths[1], COUNT(g_material_ao_paths[1]), name, "-material-ambient-ao.png"))
        return 0;
    for (u32 j = 0; j < COUNT(g_compare_paths); ++j)
    {
        view_suffix[6] = (char)('0' + j);
        if (!gp_path_join(g_compare_paths[j], COUNT(g_compare_paths[j]), name, view_suffix))
            return 0;
    }
    return 1;
}
/* The raw capture is diagnostic evidence, even when its producer fails.
 * Close once, detach the handle, and never publish an incomplete capture. */
static void g_capture_end_file(int complete)
{
    if (!g_capture_file)
        return;
    if (!CloseHandle(g_capture_file))
        g_capture_io_failed = 1;
    g_capture_file = 0;
    if (g_capture_io_failed)
        g_msg("capture log I/O failed; preserving raw files");
    else if (complete)
        g_bundle_complete();
}
static void g_capture_start(void)
{
    char line[440], *p;
    HANDLE f;
    if (!g_limit || g_capture_active)
        return;
    g_start = g_frames;
    g_capture_active = 1;
    g_auto_done = 1;
    g_shader_count = g_events = g_capture_truncated = 0;
    g_capture_io_failed = 0;
    g_picture_ok = g_compare_ok = g_depth_picture_ok = g_ao_ok = g_material_ao_ok = 0;
    for (u32 i = 0; i < 10000; ++i)
    {
        if (!gp_capture_paths(++g_capture_index))
        {
            g_msg("capture path too long");
            break;
        }
        f = CreateFileA(g_bundle_path, 0, 7, 0, 3, 0x80, 0);
        if (f != (HANDLE)-1)
        {
            CloseHandle(f);
            continue;
        }
        f = CreateFileA(g_capture_path, 0x40000000, 1, 0, 1, 0x80, 0);
        if (f != (HANDLE)-1)
        {
            p = put(put(line, "capture file: "), g_capture_path);
            g_emit(line, p);
            g_capture_file = f;
            break;
        }
        if (GetLastError() != 80 && GetLastError() != 183)
            break;
    }
    if (!g_capture_file)
        g_msg("capture file unavailable; writing into session log");
    p = g_num(put(line, "capture started build=shared-port"), " frame=", g_start);
    p = g_num(p, " frames=", g_limit);
    p = g_num(p, " native_detail=", 1);
    g_emit(line, p);
    g_compare_begin();
    g_signal();
}
#include "graphics_scene_msaa.inc"
#include "graphics_stage_timing.inc"
typedef BOOL(WIN* GTClock)(long long*);
static GTClock gt_counter;
static GTick gt_clock_freq;
static GTick gt_cpu_frequency(void)
{
    return gt_clock_freq;
}
static GTick gt_cpu_now(void)
{
    long long t = 0;
    return gt_counter && gt_counter(&t) && t > 0 ? (GTick)t : 0;
}
static void gt_clock_init(void)
{
    HANDLE lib = GetModuleHandleA("kernel32.dll");
    long long f = 0;
    GTClock frequency = lib ? (GTClock)GetProcAddress(lib, "QueryPerformanceFrequency") : 0;
    gt_counter = lib ? (GTClock)GetProcAddress(lib, "QueryPerformanceCounter") : 0;
    gt_clock_freq = gt_counter && frequency && frequency(&f) && f > 0 ? (GTick)f : 0;
    if (!gt_clock_freq)
        gt_counter = 0;
}
static void gt_report(u32 frame, u32 config, u32 mask, const u32* gpu, const u32* cpu, u32 cm)
{
    static const char* names[] = {"scene", "opaque_window", "gtao", "material_replay", "bloom", "grade",
        "authored_glow", "dof", "dof_prepare", "dof_half_h", "dof_half_v", "dof_reduce", "dof_quarter_h", "dof_quarter_v", "dof_composite"};
    char b[1800], *q = g_num(put(b, "graphics stage timing"), " frame=", frame);
    q = g_num(q, " msaa=", config & 31u);
    q = g_num(q, " ao=", (config >> 5) & 1u);
    q = g_num(q, " ao_phases=", (config >> 6) & 7u);
    q = g_num(q, " bloom=", (config >> 9) & 1u);
    q = g_num(q, " grade=", (config >> 10) & 1u);
    q = g_num(q, " soft=", (config >> 11) & 1u);
    q = g_num(q, " light=", (config >> 12) & 1u);
    q = g_num(q, " cutout=", (config >> 13) & 1u);
    q = g_num(q, " af=", (config >> 14) & 1u);
    q = g_num(q, " dof_mode=", (config >> 15) & 3u);
    q = g_num(q, " forward=", (config >> 17) & 1u);
    q = g_num(q, " soft_direct=", (config >> 18) & 1u);
    q = g_hex(q, " gpu_mask=", mask);
    q = g_hex(q, " cpu_mask=", cm);
    for (u32 i = 0; i < GT_COUNT; i++)
    {
        if (mask & (1u << i))
        {
            q = put(put(q, " "), names[i]);
            q = g_num(q, "_gpu_us=", gpu[i]);
        }
        if (cm & (1u << i))
        {
            q = put(put(q, " "), names[i]);
            q = g_num(q, "_cpu_us=", cpu[i]);
        }
    }
    q = g_num(q, " ring_busy=", gt_busy);
    q = g_num(q, " disjoint=", gt_disjoint);
    g_emit(b, g_num(q, " invalid=", gt_invalid));
}

#include "post_workspace.inc"
#include "post_boundary.h"
static PostBoundary gp_post;
#include "graphics_bloom_live.inc"
#include "graphics_a2c.inc"
#include "graphics_perpixel.inc"
/* Comparison modes override live effects. */
static u32 mt_debug, mt_debug_fault, mt_prepared, mt_light;
static int mt_debug_active(void);
static int mt_lighting_active(void);
static int gp_geometry_active(void);
static int gp_live_active(void);
#include "graphics_depth_capture.inc"
#include "world_ao_policy.inc"
#include "graphics_environment_depth.inc"
#include "graphics_world_base.inc"
#include "graphics_ao_capture.inc"
#include "graphics_packet_snapshot.inc"
#include "graphics_upload_mirror.inc"
#define FW_TEXTURE_BEFORE_WRITE(t,flags) fw_texture_before_write(t,flags)
static void fw_texture_before_write(void*t,u32 flags);
static int fw_texture_publish(void*d,void*t);
#define FW_TEXTURE_PUBLISH(t) fw_texture_publish(render_device,t)
#include "material_probe_native.inc"
#undef FW_TEXTURE_PUBLISH
static int mt_debug_active(void)
{
    return mt_debug && mt_prepared && pl_enabled && !pl_fault && !mt_debug_fault && !mt_mask_fault &&
           !g_capture_active && !g_capture_modes.active;
}
#include "material_debug.inc"
static int mt_lighting_active(void)
{
    return mt_prepared && mt_light && mt_mask_count && pl_enabled && !pl_fault && !md_lit_fault && !mt_mask_fault &&
           !mt_debug_active() && !g_capture_active && !g_capture_modes.active;
}
#include "graphics_world_ao.inc"
#include "graphics_native_scene_ao.inc"
#include "graphics_material_ao_replay.inc"
#include "graphics_soft_particles.inc"
/* Stop auxiliary draws for an already latched-off consumer. */
static int gp_ao_usable(void)
{
    return g_live_ao && !rp_live_fault && !ao_live_fault && !gu_fault && !rp_buffer_fault && !pl_fault && !dn_fault;
}
static int gp_geometry_active(void)
{
    return g_capture_modes.active
               ? pl_debug == 2
               : !mt_debug_active() && (gp_ao_usable() || (g_soft_particles && !sp_direct && !sp_fault && !pl_fault && !dn_fault));
}
static int gp_live_active(void)
{
    return !g_capture_modes.active && !mt_debug_active() && gp_ao_usable();
}
static void g_compare_begin(void)
{
    if (g_compare_capture && g_limit == 4 && g_capture_file && !pl_fault)
    {
        gcm_begin(&g_capture_modes, &pl_enabled, &pl_debug, &gb_view);
        g_msg("comparison capture: original, perpixel, normals, depth preview; added bloom bypassed");
    }
}
static void pl_report_frame(void)
{
    char q[640], *r = g_num(put(q, "perpixel frame"), " enabled=", pl_enabled);
    r = g_num(r, " normal_debug=", pl_debug);
    r = g_num(r, " frame=", g_frames);
    r = g_num(r, " candidates=", pl_candidates);
    r = g_num(r, " draws=", pl_draws);
    r = g_num(r, " rigid=", pl_rigid);
    r = g_num(r, " weighted=", pl_weighted);
    r = g_num(r, " third_stage_draws=", pl_third_draws);
    r = g_num(r, " skip_state=", pl_skip_state);
    r = g_num(r, " skip_light=", pl_skip_light);
    r = g_num(r, " skip_matrix=", pl_skip_matrix);
    r = g_num(r, " fallback=", pl_fallback);
    r = g_num(r, " reject_render=", pl_skip_render);
    r = g_num(r, " reject_decl=", pl_skip_decl);
    r = g_num(r, " reject_combiner=", pl_skip_combiner);
    r = g_num(r, " reject_texture=", pl_skip_texture);
    r = g_num(r, " reject_fog=", pl_skip_fog);
    r = g_num(r, " reject_material=", pl_skip_material);
    g_emit(q, g_num(r, " fault=", pl_fault));
}
static void ns_report(void);
static void gp_report_world(void);
static void rp_report_geometry_batch(void);
static void gp_report_live(void)
{
    char b[980], *p = g_num(put(b, "graphics live"), " ao_runs=", rp_live_runs);
    p = g_num(p, " ao_draws=", rp_live_draws);
    p = g_num(p, " ao_skips=", rp_live_skips);
    p = g_num(p, " world_ao_draws=", rp_live_world_draws);
    p = g_num(p, " world_colour_draws=", wa_draws);
    p = g_num(p, " world_rejects=", rp_world_rejects);
    p = g_num(p, " world_mirror_rejects=", rp_world_mirror_rejects);
    p = g_num(p, " world_colour_skips=", wa_skips);
    p = g_num(p, " world_copy=", wa_copies);
    p = g_num(p, " world_resolve=", wa_resolves);
    p = g_num(p, " world_fault=", wa_copy_fault || wa_shader_faults);
    p = g_num(p, " world_base_draws=", wb_draws);
    p = g_num(p, " world_base_fallback=", wb_fallback);
    p = g_num(p, " world_base_fault=", wb_faults);
    p = g_num(p, " ao_fault=", rp_live_fault || ao_live_fault);
    p = g_num(p, " ordinary_ao_fault=", rp_lit_fault);
    p = g_num(p, " mirror_uploads=", gu_mirrored);
    p = g_num(p, " mirror_queued=", gu_queued);
    p = g_num(p, " mirror_realized=", gu_realized);
    p = g_num(p, " mirror_eager=", gu_eager);
    p = g_num(p, " mirror_abandoned=", gu_abandoned);
    p = g_num(p, " mirror_pending_bytes=", gu_pending_bytes);
    p = g_num(p, " mirror_incomplete=", gu_incomplete);
    p = g_num(p, " mirror_failed=", gu_failed);
    p = g_num(p, " mirror_fault=", gu_fault);
    p = g_num(p, " soft_draws=", sp_draws);
    p = g_num(p, " soft_skips=", sp_skips);
    p = g_num(p, " soft_direct=", sp_direct);
    p = g_num(p, " soft_depth_runs=", sp_depth_runs);
    p = g_num(p, " soft_depth_skips=", sp_depth_skips);
    p = g_num(p, " soft_fault=", sp_fault);
    g_emit(b, g_num(p, " grade_runs=", gc_runs));
    ns_report();
    gp_report_world();
    rp_report_geometry_batch();
}
static void g_on_present(GHR h)
{
    if (!g_frames)
        g_msg("first device Present reached");
    if ((g_live_ao || g_soft_particles || gc_enabled) && (g_frames % 600 == 0 || g_capture_active))
        gp_report_live();
    if (g_capture_active && g_frames >= g_start && g_frames - g_start < g_limit)
    {
        char line[1500], *p = g_num(put(line, "present"), " frame=", g_frames);
        p = put(p, " mode=native_boundary");
        p = g_num(p, " observed_draws=", g_draws);
        p = g_num(p, " af_draws=", g_af_draws);
        p = g_num(p, " af_samplers=", g_af_samplers);
        p = g_num(p, " af_candidates=", g_af_candidates);
        p = g_num(p, " af_skipped=", g_af_skipped);
        p = g_num(p, " draw_failures=", g_draw_failures);
        p = g_num(p, " detail_truncated=", g_capture_truncated);
        p = g_num(p, " msaa_frames_total=", ms_frames);
        p = g_num(p, " msaa_resolves_total=", ms_resolves);
        p = g_num(p, " msaa_binds_total=", ms_binds);
        p = g_num(p, " msaa_fault=", ms_fault);
        p = g_num(p, " msaa_copy_retries=", ms_copy_retries);
        p = g_num(p, " msaa_restart_retries=", ms_restart_retries);
        p = g_num(p, " msaa_scene_lost=", ms_scene_lost);
        p = g_hex(p, " msaa_last_error=", (u32)ms_last_error);
        p = g_num(p, " msaa_skips_total=", ms_skips);
        p = g_num(p, " bloom_runs_total=", gb_runs);
        p = g_num(p, " bloom_skips_total=", gb_skips);
        p = g_num(p, " bloom_fault=", gb_fault);
        p = g_num(p, " bloom_view=", gb_view);
        p = g_num(p, " bloom_enabled=", gb_enabled);
        p = g_num(p, " bloom_strength=", gb_strength);
        p = g_num(p, " bloom_threshold=", gb_threshold);
        p = g_num(p, " cutout_aa=", ga_mode);
        p = g_num(p, " cutout_ssaa_supported=", ga_ssaa_supported);
        p = g_num(p, " a2c_supported=", ga_supported);
        p = g_num(p, " a2c_paused=", ga_paused);
        p = g_num(p, " a2c_candidates=", ga_candidates);
        p = g_num(p, " cutout_ssaa_draws=", ga_draws);
        p = g_num(p, " a2c_converted=", ga_converted);
        p = g_num(p, " a2c_rejected=", ga_rejected);
        p = g_num(p, " a2c_fault=", ga_fault);
        p = g_num(p, " bloom_spread=", gb_spread);
        p = g_num(p, " bloom_coarse=", gb_coarse);
        p = g_num(p, " display_grade=", gc_enabled);
        p = g_num(p, " display_runs_total=", gc_runs);
        p = g_num(p, " display_skips_total=", gc_skips);
        p = g_num(p, " display_fault=", gc_fault);
        p = g_hex(p, " hr=", (u32)h);
        g_emit(line, p);
        pl_report_frame();
        if (g_frames - g_start + 1 == g_limit)
        {
            g_msg("capture complete");
            gcm_end(&g_capture_modes, &pl_enabled, &pl_debug, &gb_view);
            g_capture_end_file(1);
            g_signal();
            g_capture_active = 0;
        }
    }
    if (g_capture_modes.active)
        gcm_select(g_frames - g_start + 1, &pl_enabled, &pl_debug, &gb_view);
    if (pl_report_pending || (!pl_reported_candidates && pl_candidates) || (!pl_reported_draws && pl_draws))
    {
        if (!g_capture_active)
            pl_report_frame();
        pl_report_pending = 0;
        if (pl_candidates)
            pl_reported_candidates = 1;
        if (pl_draws)
            pl_reported_draws = 1;
    }
    pl_skip_render = pl_skip_decl = pl_skip_combiner = pl_skip_texture = pl_skip_fog = pl_skip_material = 0;
    pl_candidates = pl_third_draws = pl_draws = pl_rigid = pl_weighted = pl_skip_state = pl_skip_light =
        pl_skip_matrix = pl_fallback = 0;
    ga_candidates = ga_draws = ga_converted = ga_rejected = 0;
    g_draws = g_af_draws = g_events = g_capture_truncated = g_af_samplers = g_af_candidates = g_af_skipped =
        g_draw_failures = 0;
    if (g_frames != 0xffffffffu)
        g_frames++;
    if (g_capture_requested && !b_active && !g_capture_active)
    {
        g_capture_requested = 0;
        if (g_limit && gp_paths_ok)
            g_capture_start();
    }
    if (g_limit && gp_paths_ok && !b_active && !g_capture_active && !(g_frames % 30))
    {
        HANDLE f = CreateFileA(g_trigger_path, 0, 7, 0, 3, 0x80, 0);
        if (f != (HANDLE)-1)
        {
            CloseHandle(f);
            if (DeleteFileA(g_trigger_path))
                g_capture_start();
        }
    }
}
static void g_shader_log(const char* s, void* o)
{
    u32 size = 0, i, hash = 2166136261u;
    u8* buf;
    HANDLE heap;
    char b[180], *p;
    if (!g_limit || !o || g_shader_count >= 512)
        return;
    g_shader_count++;
    p = g_hex(put(b, s), " ptr=", (u32)o);
    if (GM(o, 4, Gcode)(o, 0, &size) >= 0 && size >= 4 && size <= 65536)
    {
        heap = GetProcessHeap();
        buf = (u8*)HeapAlloc(heap, 0, size);
        if (buf)
        {
            u32 capacity = size;
            if (GM(o, 4, Gcode)(o, buf, &size) >= 0 && size >= 4 && size <= capacity)
            {
                for (i = 0; i < size; i++)
                    hash = (hash ^ buf[i]) * 16777619u;
                p = g_num(p, " bytes=", size);
                p = g_hex(p, " version=", *(u32*)buf);
                p = g_hex(p, " fnv1a=", hash);
            }
            HeapFree(heap, 0, buf);
        }
    }
    g_emit(b, p);
}
static void ga_caps(void* api, u32 adapter, u32 type)
{
    u32 mode[4], identifier[300], vendor = 0;
    GHR h = -1, ss = -1;
    char b[220], *p;
    ga_supported = ga_ssaa_supported = 0;
    ga_fault = 0;
    if (GM(api, 5, GAIdentifier)(api, adapter, 0, identifier) >= 0)
        vendor = identifier[266];
    if (vendor == 0x10de && GM(api, 8, GMode)(api, adapter, mode) >= 0)
    {
        h = GM(api, 10, GAFormat)(api, adapter, type, mode[3], 0, 1, A2C_TOKEN);
        ss = GM(api, 10, GAFormat)(api, adapter, type, mode[3], 0, 1, SSAA_TOKEN);
    }
    ga_supported = h >= 0;
    ga_ssaa_supported = ss >= 0;
    p = g_hex(put(b, "cutout AA capability"), " vendor=", vendor);
    p = g_hex(p, " atoc_hr=", (u32)h);
    p = g_hex(p, " ssaa_hr=", (u32)ss);
    g_emit(b, g_num(p, " ssaa_supported=", ga_ssaa_supported));
}
static void g_present_surfaces(void* d)
{
    void *rt = 0, *ds = 0;
    GDesc desc;
    char b[200], *p;
    GHR h;
    h = GM(d, 38, Gobj)(d, 0, &rt);
    if (h >= 0 && rt)
    {
        h = GM(rt, 12, Gout)(rt, &desc);
        if (h >= 0)
        {
            p = g_num(put(b, "present_rt"), " w=", desc.w);
            p = g_num(p, " h=", desc.h);
            p = g_num(p, " format=", desc.format);
            p = g_num(p, " ms=", desc.ms);
            g_emit(b, g_num(p, " quality=", desc.quality));
        }
        GM(rt, 2, GU0)(rt);
    }
    h = GM(d, 40, Gout)(d, &ds);
    if (h >= 0 && ds)
    {
        h = GM(ds, 12, Gout)(ds, &desc);
        if (h >= 0)
        {
            p = g_num(put(b, "present_depth"), " w=", desc.w);
            p = g_num(p, " h=", desc.h);
            p = g_num(p, " format=", desc.format);
            p = g_num(p, " ms=", desc.ms);
            g_emit(b, g_num(p, " quality=", desc.quality));
        }
        GM(ds, 2, GU0)(ds);
    }
}
static void gp_paths(void)
{
    char path[300], directory[COUNT(g_output_dir)];
    u32 n = GetModuleFileNameA(gp_module, path, 260);
    if (!n || n >= 260)
        return;
    while (n && path[n - 1] != '\\' && path[n - 1] != '/')
        --n;
    if (!n)
        return;
    path[n] = 0;
    if (!gp_path_join(g_game_dir, COUNT(g_game_dir), path, "") ||
        !gp_path_join(directory, COUNT(directory), g_game_dir, "psu-graphics") ||
        !gp_path_join(g_output_dir, COUNT(g_output_dir), directory, "\\") ||
        !gp_path_join(g_log_path, COUNT(g_log_path), log_current_path(), "") ||
        !gp_path_join(g_ini_path, COUNT(g_ini_path), g_game_dir, "psu-fix.ini") ||
        !gp_path_join(g_trigger_path, COUNT(g_trigger_path), g_output_dir, "capture.request"))
        return;
    if (!CreateDirectoryA(directory, 0) && GetLastError() != 183)
        return;
    gp_paths_ok = 1;
}
static int gp_active(void* d)
{
    return d && d == render_device && render_ready && gp_initialized && !g_multithread;
}
static int gp_scene_a(void* d)
{
    void* rt = 0;
    int ok = GM(d, 38, Gobj)(d, 0, &rt) >= 0 && rt && (ms_active ? ms_slot(rt) : ms_native_slot(rt)) == 0;
    ms_release(&rt);
    return ok;
}
#include "graphics_forward_texture.inc"
#include "graphics_font_sdf.inc"
#undef FW_TEXTURE_BEFORE_WRITE
#include "graphics_dof_live.inc"
#include "graphics_soft_depth.inc"
#include "graphics_native_detail.inc"
static void rp_report_geometry_batch(void)
{
    char b[640], *q = g_num(put(b, "retained geometry batch"), " queued=", rp_geom_queued);
    q = g_num(q, " batches=", rp_geom_batches);
    q = g_num(q, " draws=", rp_geom_draws);
    q = g_num(q, " peak=", rp_geom_peak);
    q = g_num(q, " failures=", rp_geom_failures);
    q = g_num(q, " stream_reject=", rp_geom_stream_reject);
    q = g_num(q, " alpha_reject=", rp_geom_alpha_reject);
    q = g_num(q, " vertex_alpha=", rp_geom_vertex_alpha);
    q = g_num(q, " texture_alpha=", rp_geom_texture_alpha);
    q = g_num(q, " alpha_untagged=", rp_geom_alpha_untagged);
    q = g_num(q, " texture_free=", rp_geom_texture_free);
    q = g_num(q, " lit_queued=", rp_geom_family_queued[0]);
    q = g_num(q, " env_queued=", rp_geom_family_queued[1]);
    q = g_num(q, " native_queued=", rp_geom_family_queued[2]);
    q = g_num(q, " lit_draws=", rp_geom_family_draws[0]);
    q = g_num(q, " env_draws=", rp_geom_family_draws[1]);
    g_emit(b, g_num(q, " native_draws=", rp_geom_family_draws[2]));
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    q=g_num(put(b,"compact material packets")," captured=",rp_compact_captured);
    q=g_num(q," rejected=",rp_compact_rejected);
    q=g_num(q," geometry=",rp_compact_geometry);
    q=g_num(q," colour=",rp_compact_colour);
    q=g_num(q," writes=",rp_compact_writes);
    g_emit(b,g_num(q," redundant_writes_skipped=",rp_compact_skipped_writes));
#endif
}
static void gp_report_world(void)
{
    char b[480], *q = g_num(put(b, "world GTAO admission"), " native_candidates=", ns_world_candidates);
    q = g_num(q, " native_state_reject=", ns_world_state_rejects);
    q = g_num(q, " native_projection_reject=", ns_world_projection_rejects);
    q = g_num(q, " native_identity_reject=", ns_world_identity_rejects);
    q = g_num(q, " native_compile_reject=", ns_world_compile_rejects);
    q = g_num(q, " packets=", rp_world_admitted);
    q = g_num(q, " packet_state_reject=", rp_world_state_rejects);
    q = g_num(q, " packet_attachment_reject=", rp_world_attachment_rejects);
    q = g_num(q, " partial_mirrors=", gu_partial);
    q = g_num(q, " coverage_reject=", gu_coverage_rejects);
    g_emit(b, g_num(q, " replay_draws=", rp_live_world_draws));
}
#include "graphics_live.inc"
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
static u32 rp_sample_candidates,rp_sample_pixel,rp_sample_compact,rp_sample_geometry,rp_sample_colour;
static void rp_sample_begin(void)
{
    rp_measure.active=feature_enabled(FEATURE_LIVE_GRAPHICS_TEST)&&g_frames&&!(g_frames%GT_INTERVAL)&&
        !g_capture_active&&!g_capture_requested&&!g_capture_modes.active&&!mt_debug_active()&&gt_cpu_frequency()!=0;
    for(u32 i=0;i<RP_MEASURE_COUNT;i++){rp_measure.ticks[i]=0;rp_measure.calls[i]=0;}
    rp_sample_candidates=ns_pixel_candidates;rp_sample_pixel=ns_pixel_draws;
    rp_sample_compact=rp_compact_captured;rp_sample_geometry=rp_compact_geometry;rp_sample_colour=rp_compact_colour;
}
static void rp_sample_end(void)
{
    static const char* names[]={"compact_capture","full_capture","compact_bind"};
    if(!rp_measure.active)return;
    rp_measure.active=0;
    char b[640],*q=g_num(put(b,"renderer submission sample")," frame=",g_frames);
    q=g_num(q," native_normal_candidates=",ns_pixel_candidates-rp_sample_candidates);
    q=g_num(q," native_pixel_lit=",ns_pixel_draws-rp_sample_pixel);
    q=g_num(q," compact_packets=",rp_compact_captured-rp_sample_compact);
    q=g_num(q," compact_geometry=",rp_compact_geometry-rp_sample_geometry);
    q=g_num(q," compact_colour=",rp_compact_colour-rp_sample_colour);
    for(u32 i=0;i<RP_MEASURE_COUNT;i++)
    {
        u32 us=0;
        if(rp_measure.calls[i]&&gt_us(0,rp_measure.ticks[i],gt_cpu_frequency(),&us))
        {
            q=put(put(q," "),names[i]);q=g_num(q,"_calls=",rp_measure.calls[i]);
            q=put(put(q," "),names[i]);q=g_num(q,"_cpu_us=",us);
        }
    }
    g_emit(b,q);
}
#endif
static void gp_capture_abort(void)
{
    if (g_capture_active)
    {
        g_msg("capture cancelled on lifecycle transition");
        gcm_end(&g_capture_modes, &pl_enabled, &pl_debug, &gb_view);
        g_capture_end_file(0);
        g_capture_active = 0;
    }
}
static int gp_capture_blocks_replay(void)
{
    return g_capture_active != 0 || g_capture_requested != 0;
}
static void gp_release(void)
{
    fw_shadow_reset();
    fw_shader_free();
    fw_restore_drop();
    fw_enabled=fw_fault=fw_tex_fault=0;
    gt_free();
    rp_opaque_free();
    ns_free();
    ns_ao_free();
    md_free();
    mt_stop();
    gp_live_cancel();
    gp_capture_abort();
    fs_free();
    gu_reset();
    sp_free();
    rp_live_free();
    ao_live_free();
    rp_free();
    ao_release_pending();
    df_free();
    ms_free();
#if PSU_BLOOM_OPTICAL
    gb_glow_release(!pw_poisoned);
#endif
    gb_free();
    gb_preview_request=0;
    pw_free();
    post_reset(&gp_post);
    gb_frame = gc_frame = ~0u;
    pl_free();
    dn_free();
    wb_free();
    de_free();
    gp_initialized = 0;
    gr_depth = 0;
}
static void gp_device(const RenderEvent* e)
{
    GPDeviceCreation c;
    u32 caps[128];
    void* f = 0;
    gp_release();
    if (e->event == RENDER_CREATED)
    {
        gd_name_owner = 0;
        gu_fault = 0;
    }
    gp_window_known = e->parameters != 0;
    if (gp_window_known)
        gp_windowed = ((GPP*)e->parameters)->windowed;
    if (!gp_paths_ok)
        gp_paths();
    if (!e->device || GM(e->device, 9, Gout)(e->device, &c) < 0)
        return;
    g_multithread = (c.behavior & 4u) != 0;
    if (g_multithread)
        return;
    if (gp_live_prepared(FEATURE_SDF_FONT) && fs_pack_open(gp_module))
    {
        fs_cache_prefer_a8 = fs_cache_a8_supported(e->device);
        g_msg(fs_cache_prefer_a8 ? "SDF A8 filtering supported" : "SDF RGBA compatibility cache");
        if (fs_pack_version >= 3)
            g_msg(fs_ascii_preload(e->device, fs_cache_prefer_a8) ? "SDF ASCII preloaded"
                                                                  : "SDF ASCII preload unavailable; lazy cache");
    }
    if (GM(e->device, 7, Gout)(e->device, caps) >= 0)
        pl_wfog = (caps[9] & 0x00100000u) != 0;
    if (ga_mode && GM(e->device, 6, Gout)(e->device, &f) >= 0 && f)
    {
        ga_caps(f, c.adapter, c.type);
        GM(f, 2, GU0)(f);
    }
    ms_fault = gb_fault = gc_fault = pl_fault = dn_fault = de_fault = ga_fault = rp_buffer_fault = df_fault = 0;
    gp_initialized = 1;
    gt_clock_init();
    mt_start();
}
static void gp_before_present(void* d)
{
    fs_flush();
    if (!gp_active(d))
        return;
    ms_present(d);
    if (g_frames && g_frames%240==0 && feature_enabled(FEATURE_LIVE_GRAPHICS_TEST)) fw_report();
    if (ms_scene_lost)
    {
        gt_abort_frame();
        return;
    }
    if (g_capture_active && g_frames >= g_start && g_frames - g_start < g_limit)
    {
        g_present_surfaces(d);
        if (g_capture_file)
        {
            if (g_capture_modes.active)
            {
                u32 step = g_frames - g_start;
                if ((step < 2 || g_capture_debug_views) && g_capture_picture_to(d, g_compare_paths[step]))
                    g_compare_ok |= 1u << step;
                if (step == 3)
                {
                    de_report();
                    rp_export();
                    ao_capture(d);
                    dn_save();
                    fw_probe_shaders(d);
                }
            }
            else if (g_frames - g_start + 1 == g_limit)
                g_capture_picture(d);
        }
    }
}
/* Actual execution receipt, not a synthetic successful frame. Sampled
 * periodically and on admission/result changes. Logical texture KiB only. */
static void gp_post_report(void)
{
    static u32 last=~0u, generation=~0u, last_tuning=~0u;
    u32 signature,tuning=2166136261u;
    char b[1800],*p;
    if (!df_mode && !gb_enabled && !gc_enabled) return;
    signature=gp_post.reason | (gp_post.attempted<<3) | (gp_post.completed<<5) |
        (df_actual<<7) | ((df_fault!=0)<<9) | ((pw_poisoned!=0)<<10) | ((gb_view&3u)<<11) |
        ((df_boundary.native_drawn!=0)<<13) | ((gb_fault!=0)<<14) | ((gc_fault!=0)<<15) |
        ((df_mode&3u)<<16) | ((gb_enabled!=0)<<18) | ((gc_enabled!=0)<<19) |
        ((gc_map_actual&3u)<<20) | ((gb_linear_attempted!=0)<<22) | ((gb_raw_status&7u)<<23) | ((gc_lut_state&3u)<<26) | ((gc_lut_used!=0)<<28);
    {u32 values[]={df_radius,df_profile,gb_strength,gb_threshold,gb_knee,gb_peak,gb_spread,gb_coarse,gb_levels,gc_gamma,gc_sat
#if PSU_BLOOM_OPTICAL
        ,gb_glow_gain,gb_glare_shape
#endif
        };for(u32 i=0;i<COUNT(values);++i)tuning=(tuning^values[i])*16777619u;}
    if(signature==last && generation==render_generation && tuning==last_tuning && g_frames%GT_INTERVAL) return;
    last=signature; generation=render_generation;last_tuning=tuning;
    p=g_num(put(b,"post receipt")," frame=",g_frames);
    p=g_num(p," generation=",render_generation);
    p=g_num(p," bucket=",gp_post.category);
    p=g_num(p," reason=",gp_post.reason);
    p=g_num(p," msaa=",ms_request);
    p=g_num(p," dof_requested=",df_mode);
    p=g_num(p," dof_actual=",df_actual);
    p=g_num(p," native_dof_observed=",df_boundary.native_drawn);
    p=g_num(p," dof_fault=",df_fault);
    p=g_num(p," dof_folded_passes=",df_folded_passes);
    p=g_num(p," dof_fold_fetches_saved_stage_sum=",df_fold_fetches_saved);
    p=g_num(p," dof_fold_fetches_saved_k=",df_fold_fetches_saved_kib);
    p=g_num(p," bloom_requested=",gb_enabled);
    p=g_num(p," grade_requested=",gc_enabled);
    p=g_num(p," display_map=",gc_map_actual);
    p=g_num(p," gt7_lut_state=",gc_lut_state);
    p=g_num(p," gt7_lut_used=",gc_lut_used);
    p=g_num(p," raw_glow_status=",gb_raw_status);
    p=g_num(p," dof_profile=",df_profile);
    p=g_num(p," dof_radius=",df_radius);
    p=g_num(p," bloom_view=",gb_view);
    p=g_num(p," bloom_strength=",gb_strength);
    p=g_num(p," bloom_threshold=",gb_threshold);
    p=g_num(p," bloom_knee=",gb_knee);
    p=g_num(p," bloom_peak=",gb_peak);
    p=g_num(p," bloom_spread=",gb_spread);
    p=g_num(p," bloom_coarse=",gb_coarse);
    p=g_num(p," bloom_levels=",gb_levels);
    p=g_num(p," gamma_x100=",gc_gamma);
    p=g_num(p," saturation=",gc_sat);
    p=g_num(p," linear_optics_attempted=",gb_linear_attempted);
    p=g_num(p," linear_optics_completed=",gb_linear_completed);
    p=g_num(p," attempted=",gp_post.attempted);
    p=g_num(p," completed=",gp_post.completed);
    p=g_num(p," bloom_fault=",gb_fault);
    p=g_num(p," grade_fault=",gc_fault);
    p=g_num(p," workspace_poisoned=",pw_poisoned);
    p=g_num(p," peak_live_kib=",pw_peak_live_kib);
    p=g_num(p," peak_cached_kib=",pw_peak_cached_kib);
    p=g_num(p," cached_kib=",pw_cached_kib);
    p=g_num(p," live_kib=",pw_live_kib);
    p=g_num(p," allocations=",pw_allocations);
    p=g_num(p," reuses=",pw_reuses);
    p=g_num(p," evictions=",pw_evictions);
    p=g_num(p," alloc_failures=",pw_failures);
    p=g_num(p," cache_budget_kib=",pw_budget_kib);
    p=g_num(p," budget_evictions=",pw_budget_evictions);
    p=g_num(p," dof_logical_kib=",pw_graph_logical_kib[PW_DOF]);
    p=g_num(p," dof_reserved_kib=",pw_graph_reserved_kib[PW_DOF]);
    p=g_num(p," bloom_logical_kib=",pw_graph_logical_kib[PW_BLOOM]);
    p=g_num(p," bloom_reserved_kib=",pw_graph_reserved_kib[PW_BLOOM]);
#if PSU_BLOOM_OPTICAL
    p=g_num(p," optical_state=",gb_optical_state);
    p=g_num(p," glow_captures=",gb_glow_captures);
    p=g_num(p," glow_uses=",gb_glow_uses);
    p=g_num(p," glow_direct_uses=",gb_glow_direct_uses);
    p=g_num(p," glow_bypass=",gb_glow_bypass_departures);
    p=g_num(p," glow_gain=",gb_glow_gain);
    p=g_num(p," glare_shape=",gb_glare_shape);
    p=g_num(p," glow_last_capture_frame=",gb_glow_frame);
    p=g_num(p," glow_source_w=",gb_glow_source_w);
    p=g_num(p," glow_source_h=",gb_glow_source_h);
    p=g_num(p," glow_source_format=",gb_glow_source_format);
#endif
    g_emit(b,p);
}
static void gp_event(const RenderEvent* e, void* context)
{
    (void)context;
    if (e->event == RENDER_CREATED || (e->event == RENDER_RESET && e->result >= 0))
    {
        gp_device(e);
        return;
    }
    if (e->event == RENDER_BEFORE_RESET || e->event == RENDER_BEFORE_RELEASE)
    {
        fs_flush();
        gp_release();
        if (e->event == RENDER_BEFORE_RELEASE)
            gd_name_owner = 0;
        return;
    }
    if (e->event == RENDER_BEGIN && e->result >= 0)
    {
        fs_flush();
        fw_shadow_reset();
        fw_restore_drop();
        ms_scene_lost = 0;
        ms_last_error = 0;
        dn_closed = dn_late = 0;
        dn_frame = 0xffffffffu;
        dn_draws = dn_skips = 0;
        dn_projection_valid = 0;
        rp_free();
        ao_release_pending();
        gc_frame = 0xffffffffu;
        df_new_frame();
        gb_preview_release();
#if PSU_BLOOM_OPTICAL
        gb_glow_release(!pw_poisoned);
#endif
        post_reset(&gp_post);
        gc_map_actual=gb_linear_attempted=gb_linear_completed=gb_raw_status=gc_lut_used=0;
        pw_new_frame();
        gp_live_begin();
        sp_depth_begin_frame(e->device);
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
        rp_sample_begin();
#endif
        if (feature_enabled(FEATURE_LIVE_GRAPHICS_TEST) && gp_active(e->device)) {
            static u32 last_dof_mode = ~0u;
            static const char* const names[] = {
                "DoF request: Native (preview off)", "DoF request: 360",
                "DoF request: Disk", "DoF request: Disk HQ"
            };
            if (last_dof_mode != df_mode && df_mode < COUNT(names)) {
                last_dof_mode = df_mode;
                g_msg(names[df_mode]);
            }
        }
        if (gp_active(e->device))
        {
            u32 config = (ms_request & 31u) | ((g_live_ao != 0) << 5) | ((g_ao_phases & 7u) << 6) |
                         ((gb_enabled != 0) << 9) | ((gc_enabled != 0) << 10) | ((g_soft_particles != 0) << 11) |
                         ((pl_enabled != 0) << 12) | ((ga_mode && !ga_paused) << 13) | ((mf_live_enabled != 0) << 14) |
                         ((df_mode & 3u) << 15) | ((fw_enabled != 0) << 17) | ((sp_direct != 0) << 18);
            gt_frame_begin(e->device, g_frames, config,
                           feature_enabled(FEATURE_LIVE_GRAPHICS_TEST) && !g_capture_active && !g_capture_requested &&
                               !g_capture_modes.active && !mt_debug_active());
        }
    }
    if (e->event == RENDER_BEFORE_END && gp_active(e->device))
    {
        fw_barrier(e->device);
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
        if(!ms_scene_lost)rp_sample_end();else rp_measure.active=0;
#endif
        pw_budget_trim();
        gp_post_report();
        if (ms_scene_lost)
            gt_abort_frame();
        else
            gt_frame_end();
    }
    if (e->event == RENDER_BEFORE_PRESENT)
        gp_before_present(e->device);
    if (e->event == RENDER_PRESENT)
    {
        if (e->result < 0)
        {
            gt_abort_frame();
            gp_live_cancel();
            gp_capture_abort();
            rp_release_packets();
            ao_release_pending();
            return;
        }
        if (gp_active(e->device))
            g_on_present(e->result);
    }
}
static void gp_register(HANDLE module)
{
    gp_module = module;
    fs_enabled = feature_enabled(FEATURE_SDF_FONT);
    ms_request = feature_enabled(FEATURE_SCENE_MSAA) ? graphics_msaa_samples : 0;
    ga_mode = gp_live_prepared(FEATURE_CUTOUT_AA);
    ga_paused = !feature_enabled(FEATURE_CUTOUT_AA);
    mf_live_enabled = feature_enabled(FEATURE_MESH_FILTER);
    gb_enabled = feature_enabled(FEATURE_BLOOM);
    gb_strength = 35;
    gb_threshold = 70;
    gb_knee = 20;
    gb_peak = 25;
    gb_spread = 150;
    gb_coarse = 100; /* Optical reconstruction weights at reference strength. */
    pl_enabled = feature_enabled(FEATURE_PER_PIXEL);
    g_limit = feature_enabled(FEATURE_GRAPHICS_CAPTURE) ? 4 : 0;
    mt_prepared = feature_enabled(FEATURE_LIVE_GRAPHICS_TEST) || feature_enabled(FEATURE_GRAPHICS_CAPTURE);
    mt_light = mt_prepared && pl_enabled;
    g_live_ao = feature_enabled(FEATURE_LIVE_AO);
    g_soft_particles = feature_enabled(FEATURE_SOFT_PARTICLES);
    g_ao_phases = graphics_ao_phases;
    gc_enabled = feature_enabled(FEATURE_DISPLAY_GRADE);
#if defined(PSU_DOF_TEST_STARTUP) && PSU_DOF_TEST_STARTUP
    /* This is reached only after the checked installation succeeds. */
    if (feature_enabled(FEATURE_LIVE_GRAPHICS_TEST))
    {
        df_mode = 1;
        gp_paths();
        g_msg("DoF acceptance v2: checked live graphics installed; 360 requested at registration");
    }
#endif
    g_compare_capture = g_limit != 0;
    gr_enabled = g_limit != 0 || pl_enabled || g_live_ao || g_soft_particles || gc_enabled || df_mode || gb_enabled;
    gl_enabled = g_limit != 0;
    g_fixed_trace = g_limit != 0;
    if (!render_subscribe(gp_event, 0))
        OutputDebugStringA("PSU graphics: lifecycle subscription failed");
}
#undef MS_CHECK_CAPS
#undef put
#undef hex
#undef dec
