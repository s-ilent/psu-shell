/* Native TFontBoardManager atlas lock/unlock ownership. No extra source
 * resource lock or GPU readback. Bounded retained references, released on reset.
 * Match only proven native white glyph coverage to prebaked tiles. */
#include "font_sdf_core.inc"
#include "font_sdf_pack.inc"
#include "font_sdf_native_key.inc"
#include "font_sdf_file.inc"
#include "font_sdf_source.inc"
#define FS_PAGES 8
#define FS_CELLS 144
#define FS_SIZE 256
#define FS_ATLAS (FS_SIZE * FS_SCALE)
typedef struct
{
    int pitch;
    void* bits;
} FSLocked;
typedef GHR(WIN* FSLock)(void*, u32, FSLocked*, const void*, u32);
typedef GHR(WIN* FSUnlock)(void*, u32);
typedef GHR(WIN* FSGetConst)(void*, u32, float*, u32);
#include "font_sdf_cache.inc"
#include "font_sdf_ascii.inc"
static int fs_cache_prefer_a8;
/* Native mode-0 source validation. Reuse the existing bounded readable-range
 * helper; no new memory API, no dependency on HighFPS being enabled. */
static u32 fs_native_frame = 0xffffffffu, fs_native_manager, fs_native_metrics, fs_native_bitmaps, fs_native_count;
static u32 fs_native_board, fs_native_records;
static int fs_native_context_ok;
typedef struct
{
    void *source, *field;
    FSLocked lock;
    u32 stamp, locked, ready, field_bpp, native_only;
    u8 valid[FS_CELLS], dirty[FS_CELLS], alpha[FS_CELLS][FS_CELL * FS_CELL];
    int baked[FS_CELLS];
    FSNativeLookup identity[FS_CELLS];
} FSPage;
static FSPage fs_pages[FS_PAGES];
static void* fs_ps;
static u32 fs_enabled, fs_fault, fs_clock, fs_draws, fs_updates, fs_skips, fs_frame = 0xffffffffu, fs_frame_updates;
static u32 fs_diag_seen;
/* One receipt per gate per device generation; no capture or per-glyph log spam. */
static void fs_note(u32 bit, const char* msg)
{
    if (!(fs_diag_seen & bit))
    {
        fs_diag_seen |= bit;
        g_msg(msg);
    }
}
static void fs_drop(FSPage* p)
{
    ms_release(&p->field);
    ms_release(&p->source);
    p->locked = p->ready = p->stamp = p->field_bpp = p->native_only = 0;
}
static void fs_batch_free(void);
static void fs_free(void)
{
    fs_batch_free();
    fs_ascii_free();
    for (u32 i = 0; i < FS_PAGES; i++)
        fs_drop(&fs_pages[i]);
    ms_release(&fs_ps);
    fs_pack_close();
    fs_cache_prefer_a8 = 0;
    fs_native_frame = 0xffffffffu;
    fs_native_context_ok = 0;
    fs_fault = fs_clock = fs_diag_seen = 0;
    fs_frame = 0xffffffffu;
    fs_frame_updates = 0;
}
static FSPage* fs_find(void* t)
{
    for (u32 i = 0; i < FS_PAGES; i++)
        if (fs_pages[i].source == t)
            return &fs_pages[i];
    return 0;
}
static FSPage* fs_claim(void* t)
{
    FSPage* p = fs_find(t);
    if (p)
        return p;
    for (u32 i = 0; i < FS_PAGES; i++)
        if (!fs_pages[i].locked && (!p || !fs_pages[i].source || fs_pages[i].stamp < p->stamp))
            p = &fs_pages[i];
    if (!p)
        return 0;
    fs_drop(p);
    GM(t, 1, GU0)(t);
    p->source = t;
    for (u32 i = 0; i < FS_CELLS; i++)
    {
        p->valid[i] = 0;
        p->dirty[i] = 1;
        p->baked[i] = -2;
        p->identity[i].valid = 0;
    }
    return p;
}
static int fs_desc(void* t)
{
    GDesc d;
    void* owner = 0;
    int ok = 0;
    if (!t || GM(t, 17, GHR(WIN*)(void*, u32, GDesc*))(t, 0, &d) < 0 || d.format != 21 || d.type != 1 ||
        d.w != FS_SIZE || d.h != FS_SIZE || (d.usage & 3) || d.ms)
        return 0;
    if (GM(t, 3, Gout)(t, &owner) >= 0 && owner == render_device)
        ok = 1;
    ms_release(&owner);
    return ok;
}
static int fs_flush(void);
static GHR WIN gd_font_lock(void* t, u32 level, FSLocked* out, const void* rect, u32 flags)
{
#ifdef FW_TEXTURE_BEFORE_WRITE
    FW_TEXTURE_BEFORE_WRITE(t,flags);
#endif
    GHR h = GM(t, 19, FSLock)(t, level, out, rect, flags);
    FSPage* p = fs_find(t);
    if (h < 0)
        return h;
    if (p)
    {
        p->ready = 0;
        p->locked = 0;
        p->native_only = 0;
    }
    if ((!fs_enabled && !feature_enabled(FEATURE_LIVE_GRAPHICS_TEST)) || fs_fault || g_multithread || !render_device ||
        level || rect || flags || !out || !out->bits || out->pitch < 1024 || out->pitch > 16384 || !fs_desc(t))
        return h;
    p = fs_claim(t);
    if (p)
    {
        p->lock = *out;
        p->locked = 1;
        p->native_only = 0;
        p->stamp = ++fs_clock;
        fs_note(1u << 0, "SDF atlas lock observed");
    }
    return h;
}
/* Copy from the game's still-valid CPU lock before calling native UnlockRect.
 * Only changed cells need regenerating; a failed unlock cannot publish. */
static void fs_snapshot(FSPage* p)
{
    for (u32 i = 0; i < FS_CELLS; i++)
    {
        u32 ox = (i % 12) * FS_CELL, oy = (i / 12) * FS_CELL;
        int white = 1, changed = !p->valid[i];
        for (u32 y = 0; y < FS_CELL; y++)
        {
            const u8* row = (const u8*)p->lock.bits + (oy + y) * p->lock.pitch + ox * 4;
            for (u32 x = 0; x < FS_CELL; x++)
            {
                const u8* v = row + x * 4;
                u8 a = v[3];
                if ((a != 0 && a != 85 && a != 170 && a != 255) || (a && (v[0] != 255 || v[1] != 255 || v[2] != 255)))
                    white = 0;
                if (p->alpha[i][y * FS_CELL + x] != a)
                    changed = 1;
                p->alpha[i][y * FS_CELL + x] = a;
            }
        }
        p->valid[i] = (u8)white;
        if (changed || !white)
        {
            p->dirty[i] = 1;
            p->baked[i] = -2;
        }
    }
}
static GHR WIN gd_font_unlock(void* t, u32 level)
{
    FSPage* p = fs_find(t);
    int observed = p && p->locked && !level;
    if (observed)
        fs_snapshot(p);
    GHR h = GM(t, 20, FSUnlock)(t, level);
    if (p)
    {
        p->locked = 0;
        p->lock.bits = 0;
        p->ready = observed && h >= 0;
        p->stamp = ++fs_clock;
        if (p->ready)
            fs_note(1u << 1, "SDF atlas snapshot published");
        else
            for (u32 i = 0; i < FS_CELLS; i++)
                p->dirty[i] = 1;
    }
    return h;
}
#ifndef HOST_TEST
/* Keep native stdcall cleanup. EAX is the texture; the lock's out/rect/flags
 * are already pushed, while UnlockRect has no other arguments. */
static __declspec(naked) void hook_gd_font_lock(void)
{
    __asm {
    pop ecx
    push 0
    push eax
    push ecx
    jmp gd_font_lock
    }
}
static __declspec(naked) void hook_gd_font_unlock(void)
{
    __asm {
    pop ecx
    push 0
    push eax
    push ecx
    jmp gd_font_unlock
    }
}
static __declspec(naked) void hook_gd_font_unlock_ebx(void)
{
    __asm {
    pop ecx
    push ebx
    push eax
    push ecx
    jmp gd_font_unlock
    }
}
/* Called at 0x4B7605, after every glyph in the native font page list and
 * before native font-state teardown. */
static void __cdecl hook_gd_font_page_end(void)
{
    fs_flush();
    ((void(__cdecl*)(void))0x71d9b0u)();
}
#endif
static int fs_compile(void* d)
{
    GBCompile compile;
    void *blob = 0, *err = 0;
    GHR h = -1;
    if (fs_ps)
        return 1;
    compile = gb_get_compiler();
    if (compile)
    {
        h = compile(fs_source, sizeof(fs_source) - 1, "PSU SDF font", 0, 0, "FontSDF", "ps_3_0", 0, 0, &blob, &err);
        if (h >= 0 && blob)
            h = GM(d, 106, Gshader)(d, GM(blob, 3, GBPointer)(blob), &fs_ps);
    }
    if (h < 0 || !fs_ps)
    {
        fs_fault = 1;
        ms_release(&fs_ps);
        gp_compiler_diagnostic(err, "SDF font compiler: ");
        g_msg("SDF font shader unavailable; native fallback");
    }
    ms_release(&blob);
    ms_release(&err);
    return fs_ps != 0;
}
/* Global identities and board layout are guarded by prepare_graphics.
 * The manager and bitmap archive are borrowed only during a native font draw.
 * Revalidate readable regions and strict metric ordering once per frame or
 * when archive identities change; revalidate board pointer each draw. */
static int fs_native_live_identity(void* texture, u32 cell, FSNativeKey* out)
{
    u32 manager = *(volatile u32*)0xd5d0a8u, metrics = *(volatile u32*)0xd5138cu;
    u32 bitmaps = *(volatile u32*)0xd51390u, count = *(volatile u32*)0xd51388u, board, records;
    if (!manager || !metrics || !bitmaps || !count || count > FS_PACK_MAX)
        return 0;
    if (fs_native_frame != g_frames || manager != fs_native_manager || metrics != fs_native_metrics ||
        bitmaps != fs_native_bitmaps || count != fs_native_count)
    {
        fs_native_frame = g_frames;
        fs_native_manager = manager;
        fs_native_metrics = metrics;
        fs_native_bitmaps = bitmaps;
        fs_native_count = count;
        fs_native_board = fs_native_records = 0;
        fs_native_context_ok = b_pose_readable(manager, 0x4360u) && b_pose_readable(metrics, count * 3u) &&
                               b_pose_readable(bitmaps, count * 64u) && fs_metric_valid((const u8*)metrics, count) &&
                               fs_native_board_shape((const u8*)manager);
    }
    if (!fs_native_context_ok)
        return 0;
    board = fs_le((const u8*)manager + 0xc);
    if (!board)
        return 0;
    /* Board and record arrays are stable for the frame. Validate their
     * protection once per frame instead of issuing two VirtualQuery calls
     * per glyph; a pointer change revalidates immediately. */
    if (board != fs_native_board)
    {
        if (!b_pose_readable(board, 8))
        {
            fs_native_board = 0;
            return 0;
        }
        fs_native_board = board;
        fs_native_records = 0;
    }
    records = fs_le((const u8*)board + 4);
    if (!records)
        return 0;
    if (records != fs_native_records)
    {
        if (!b_pose_readable(records, 4 * 96))
            return 0;
        fs_native_records = records;
    }
    return fs_native_page_key((const u8*)manager, (const u8*)records, (u32)texture, cell, (const u8*)metrics,
                              (const u8*)bitmaps, count, out);
}
static int fs_tile(void* d, FSPage* p, u32 cell, void** field, u32* dest, int native_producer)
{
    static u8 data[FS_OUTLINE_BYTES];
    int uploaded, ascii;
    *field = 0;
    *dest = cell;
    if (cell >= FS_CELLS || (!p->valid[cell] && !(fs_pack_version >= 2 && (p->native_only || native_producer))) || !fs_pack_count)
        return 0;
    if (fs_pack_version >= 2)
    {
        FSNativeKey id;
        int index;
        if (!fs_native_live_identity(p->source, cell, &id))
        {
            fs_note(1u << 2, "SDF native glyph identity rejected");
            return 0;
        }
        index = fs_native_cached_index(&p->identity[cell], &id, fs_pack_index, fs_pack_count);
        if (p->baked[cell] != index)
        {
            p->baked[cell] = index;
            p->dirty[cell] = 1;
        }
    }
    else if (p->baked[cell] == -2)
    {
        u8 key[32];
        fs_hash(p->alpha[cell], key);
        p->baked[cell] = fs_pack_find(fs_pack_index, fs_pack_count, key);
    }
    if (p->baked[cell] < 0)
    {
        fs_note(1u << 3, "SDF native key not in font pack");
        return 0;
    }
    if ((ascii = fs_ascii_slot(p->baked[cell])) >= 0)
    {
        *field = fs_ascii_field;
        *dest = (u32)ascii;
        return 1;
    }
    if (p->field && !p->dirty[cell])
    {
        *field = p->field;
        return 1;
    }
    if (!p->field)
    {
        if (!fs_cache_create_size(d, &p->field, &p->field_bpp, fs_cache_prefer_a8,
                                  fs_pack_version >= 3 ? FS_OUTLINE_ATLAS : FS_ATLAS))
        {
            fs_note(1u << 4, "SDF field texture allocation rejected");
            return 0;
        }
        for (u32 i = 0; i < FS_CELLS; i++)
            p->dirty[i] = 1;
    }
    if (!p->dirty[cell])
    {
        *field = p->field;
        return 1;
    }
    if (fs_frame != g_frames)
    {
        fs_frame = g_frames;
        fs_frame_updates = 0;
    }
    if (fs_frame_updates >= 32)
        return 0;
    fs_frame_updates++;
    if (!fs_pack_read_tile((u32)p->baked[cell], data))
    {
        fs_fault = 1;
        g_msg("SDF tile read failed; native fallback");
        return 0;
    }
    uploaded =
        fs_cache_upload_size(p->field, p->field_bpp, cell, data, fs_pack_version >= 3 ? FS_OUTLINE_TILE : FS_TILE);
    if (uploaded < 0)
    {
        ms_release(&p->field);
        p->field_bpp = 0;
    }
    if (uploaded != 1)
    {
        fs_note(1u << 5, "SDF field upload rejected");
        return 0;
    }
    p->dirty[cell] = 0;
    fs_updates++;
    *field = p->field;
    return 1;
}
typedef struct
{
    float x, y, z, rhw;
    u32 colour;
    float u, v;
} FSVertex;
#include "font_sdf_outline.inc"
static int fs_quad(const FSVertex* q)
{
    float u0 = q[0].u, v0 = q[0].v, u1 = u0, v1 = v0, x0 = q[0].x, x1 = x0, y0 = q[0].y, y1 = y0;
    int c;
    u32 corners = 0;
    for (u32 i = 0; i < 4; i++)
    {
        if (!(q[i].u >= 0 && q[i].u <= 1 && q[i].v >= 0 && q[i].v <= 1 && q[i].x >= -32768 && q[i].x <= 32768 &&
              q[i].y >= -32768 && q[i].y <= 32768 && q[i].rhw == 1.0f))
            return -1;
        if (q[i].u < u0)
            u0 = q[i].u;
        if (q[i].u > u1)
            u1 = q[i].u;
        if (q[i].v < v0)
            v0 = q[i].v;
        if (q[i].v > v1)
            v1 = q[i].v;
        if (q[i].x < x0)
            x0 = q[i].x;
        if (q[i].x > x1)
            x1 = q[i].x;
        if (q[i].y < y0)
            y0 = q[i].y;
        if (q[i].y > y1)
            y1 = q[i].y;
    }
    c = fs_cell(u0, v0, u1, v1);
    if (c < 0 || !(x1 > x0 && y1 > y0))
        return -1; /* no size-based bitmap fallback */
    for (u32 i = 0; i < 4; i++)
    {
        int r = (q[i].u == u1), b = (q[i].v == v1);
        if (q[i].u != (r ? u1 : u0) || q[i].v != (b ? v1 : v0) || q[i].x != (r ? x1 : x0) || q[i].y != (b ? y1 : y0))
            return -1;
        corners |= 1u << (r + 2 * b);
    }
    return corners == 15 ? c : -1;
}
/* A separate shader, no change to layout, vertex data, blend, depth, stencil
 * or native texture. Accept only absent or near-zero native alpha test.
 * Restore each modified sampler, shader, texture and constant. */
typedef struct
{
    void* texture;
    u32 values[6];
    float constant[4];
    int changed;
    const void* draw;
    FSVertex outline[4];
} FSChange;
static const u32 fs_ss[][2] = {{1, 3}, {2, 3}, {5, 2}, {6, 2}, {7, 0}, {11, 0}};
/* Mark attempts before setters: a failed driver call may have changed state.
 * Retry restoration once, never repeat a successful glyph draw. */
#define FS_CHANGED_CONST 1u
#define FS_CHANGED_TEXTURE 2u
#define FS_CHANGED_SHADER 4u
#define FS_CHANGED_SAMPLER(i) (8u << (i))
#define FS_RESTORE(call) do { if ((call) < 0 && (call) < 0) ok = 0; } while (0)
typedef struct
{
    int active, have_dest;
    void *device, *ps, *texture, *field;
    FSPage* page;
    u32 values[6], sampler_mask, dest;
    float constant[4];
} FSBatch;
static FSBatch fs_batch;
static void fs_batch_free(void)
{
    fs_batch.active = 0;
    ms_release(&fs_batch.texture);
    fs_batch.page = 0;
    fs_batch.field = 0;
    fs_batch.have_dest = 0;
}
static int fs_flush(void)
{
    int ok = 1;
    void* d;
    if (!fs_batch.active)
        return 1;
    d = fs_batch.device;
    fs_batch.active = 0;
    if (!d)
    {
        ms_release(&fs_batch.texture);
        return 1;
    }
    /* The native page teardown runs immediately after this hook, so restore
     * every binding the page-wide SDF state replaced. */
    FS_RESTORE(GM(d, 107, Gout)(d, fs_batch.ps));
    if (fs_batch.texture)
        FS_RESTORE(GM(d, 65, Gbind)(d, 0, fs_batch.texture));
    for (u32 i = 0; i < COUNT(fs_ss); i++)
        if (fs_batch.sampler_mask & (1u << i))
            FS_RESTORE(GM(d, 69, Gset2)(d, 0, fs_ss[i][0], fs_batch.values[i]));
    FS_RESTORE(GM(d, 109, GBConst)(d, 0, fs_batch.constant, 1));
    ms_release(&fs_batch.texture);
    fs_batch.page = 0;
    fs_batch.field = 0;
    fs_batch.have_dest = 0;
    if (!ok)
    {
        fs_fault = 1;
        g_msg("SDF font state restore failed; disabled");
    }
    return ok;
}
static int fs_end(void* d, FSChange* c)
{
    int ok = 1;
    if (fs_batch.active && fs_batch.device == d)
    {
        /* Native font page state stays installed across all glyphs. */
        c->changed = 0;
        c->texture = 0;
        return 1;
    }
    if (c->changed & FS_CHANGED_SHADER)
        FS_RESTORE(GM(d, 107, Gout)(d, 0));
    if (c->changed & FS_CHANGED_TEXTURE)
        FS_RESTORE(GM(d, 65, Gbind)(d, 0, c->texture));
    for (u32 i = 0; i < COUNT(fs_ss); i++)
        if (c->changed & FS_CHANGED_SAMPLER(i))
            FS_RESTORE(GM(d, 69, Gset2)(d, 0, fs_ss[i][0], c->values[i]));
    if (c->changed & FS_CHANGED_CONST)
        FS_RESTORE(GM(d, 109, GBConst)(d, 0, c->constant, 1));
    ms_release(&c->texture);
    c->changed = 0;
    if (!ok)
    {
        fs_fault = 1;
        g_msg("SDF font state restore failed; disabled");
    }
    return ok;
}
static int fs_begin_cached(void* d, u32 site, u32 type, u32 count, const void* v, u32 stride, FSChange* c,
                           int native_producer)
{
    void* field = 0;
    u32 dest;
    int cell, ok = 0;
    FSPage* p = fs_batch.page;
    c->changed = 0;
    c->texture = 0;
    c->draw = v;
    if (!fs_enabled || !fs_pack_count || fs_fault || g_capture_modes.active || site != 0x71d582u || type != 5 ||
        count != 2 || stride != sizeof(FSVertex) || !v)
        return 0;
    if ((cell = fs_quad((const FSVertex*)v)) < 0)
        return 0;
    if (!p || p->locked || (p->native_only && fs_pack_version < 2))
        return 0;
    p->stamp = ++fs_clock;
    if (!fs_tile(d, p, (u32)cell, &field, &dest, native_producer) || !fs_compile(d) || !field)
        return 0;
    if (fs_pack_version >= 3)
    {
        const u8* key = fs_pack_index + 32 * (u32)p->baked[cell];
        if (!fs_outline_quad_to((const FSVertex*)v, c->outline, (u32)cell, key[1], dest))
        {
            fs_note(1u << 14, "SDF outline geometry rejected");
            return 0;
        }
        c->draw = c->outline;
    }
    if (!fs_batch.have_dest || fs_batch.dest != dest)
    {
        float tile = fs_pack_version >= 3 ? FS_OUTLINE_TILE : FS_TILE,
              atlas = fs_pack_version >= 3 ? FS_OUTLINE_ATLAS : FS_ATLAS;
        float bounds[4] = {((dest % 12) * tile + .5f) / atlas, ((dest / 12) * tile + .5f) / atlas,
                           ((dest % 12 + 1) * tile - .5f) / atlas, ((dest / 12 + 1) * tile - .5f) / atlas};
        if (GM(d, 109, GBConst)(d, 0, bounds, 1) < 0)
        {
            fs_fault = 1;
            g_msg("SDF font state restore failed; disabled");
            fs_flush();
            return -1;
        }
        fs_batch.dest = dest;
        fs_batch.have_dest = 1;
    }
    if (field != fs_batch.field)
    {
        if (GM(d, 65, Gbind)(d, 0, field) < 0)
        {
            fs_fault = 1;
            g_msg("SDF font state restore failed; disabled");
            fs_flush();
            return -1;
        }
        fs_batch.field = field;
    }
    ok = 1;
    return ok;
}
#undef FS_RESTORE
static int fs_begin(void* d, u32 site, u32 type, u32 count, const void* v, u32 stride, FSChange* c)
{
    void *t = 0, *vs = 0, *ps = 0, *field = 0;
    FSPage* p;
    u32 fvf, alpha, ref, func, dest;
    int cell, ok = 0;
#ifndef HOST_TEST
    int native_producer = fs_native_draw_scope && fs_pack_version >= 2;
#else
    int native_producer = 0;
#endif
    if (fs_batch.active)
    {
        if (native_producer && fs_batch.device == d)
            return fs_begin_cached(d, site, type, count, v, stride, c, native_producer);
        if (!fs_flush())
            return -1;
    }
    c->changed = 0;
    c->texture = 0;
    c->draw = v;
    if (!fs_enabled || !fs_pack_count || fs_fault || g_capture_modes.active || site != 0x71d582u || type != 5 ||
        count != 2 || stride != sizeof(FSVertex) || !v)
        return 0;
    fs_note(1u << 6, "SDF candidate submission reached");
    if ((cell = fs_quad((const FSVertex*)v)) < 0)
    {
        if (native_producer)
            fs_note(1u << 16, "SDF native font quad rejected");
        goto done;
    }
    /* A native-keyed pack need not have seen the page's creation/upload.
     * The verified native producer and live mode-0 record are sufficient.
     * Keep the stricter descriptor and snapshot policy for generic submissions
     * and legacy bitmap-hash packs. */
    if (GM(d, 64, Gobj)(d, 0, &t) < 0 || !t)
        goto done;
    p = fs_find(t);
    if (!p && fs_pack_version >= 2)
    {
        FSNativeKey id;
        if (fs_native_live_identity(t, (u32)cell, &id) && (native_producer || fs_desc(t)) && (p = fs_claim(t)))
        {
            p->native_only = 1;
            fs_note(1u << 7, "SDF atlas discovered from live native identity");
        }
    }
    if (!p)
    {
        if (native_producer)
            fs_note(1u << 17, "SDF native font page identity rejected");
        goto done;
    }
    fs_note(1u << 8, "SDF native font page reached");
    if (p->locked || (!native_producer && !p->native_only && (!p->ready || !p->valid[cell])))
    {
        fs_note(1u << 9, "SDF page locked, unready or invalid coverage");
        goto done;
    }
    if (p->native_only && fs_pack_version < 2)
        goto done;
    p->stamp = ++fs_clock;
    if (GM(d, 90, Gout)(d, &fvf) < 0 || fvf != 0x144 || GM(d, 93, Gout)(d, &vs) < 0 || GM(d, 108, Gout)(d, &ps) < 0 ||
        vs || ps || (!native_producer && (!pl_state(d, 27, 1) || !pl_state(d, 19, 5) || !pl_state(d, 20, 6) ||
        !pl_state(d, 171, 1) || !pl_state(d, 28, 0) || !pl_state(d, 206, 0) || !pl_state(d, 52, 0) ||
        !pl_state(d, 194, 0))))
    {
        fs_note(1u << 10, "SDF fixed-function render state rejected");
        goto done;
    }
    if (!native_producer && (GM(d, 58, Gget)(d, 15, &alpha) < 0 || GM(d, 58, Gget)(d, 24, &ref) < 0 ||
        GM(d, 58, Gget)(d, 25, &func) < 0 || (alpha && (func != 5 || ref > 1))))
    {
        fs_note(1u << 11, "SDF alpha-test state rejected");
        goto done;
    }
    if (!native_producer && (!pl_stage(d, 0, 1, 4) || !pl_stage(d, 0, 2, 2) || !pl_stage(d, 0, 3, 1) ||
        !pl_stage(d, 0, 4, 4) || !pl_stage(d, 0, 5, 2) || !pl_stage(d, 0, 6, 1) || !pl_stage(d, 0, 11, 0) ||
        !pl_stage(d, 0, 24, 0) || !pl_stage(d, 1, 1, 1)))
    {
        fs_note(1u << 12, "SDF texture combiner rejected");
        goto done;
    }
    fs_note(1u << 13, "SDF font state admitted");
    if (native_producer)
        fs_note(1u << 18, "SDF native producer path admitted");
    if (!fs_tile(d, p, (u32)cell, &field, &dest, native_producer) || !fs_compile(d))
        goto done;
    if (fs_pack_version >= 3)
    {
        const u8* key = fs_pack_index + 32 * (u32)p->baked[cell];
        if (!fs_outline_quad_to((const FSVertex*)v, c->outline, (u32)cell, key[1], dest))
        {
            fs_note(1u << 14, "SDF outline geometry rejected");
            goto done;
        }
        c->draw = c->outline;
    }
    for (u32 i = 0; i < COUNT(fs_ss); i++)
        if (GM(d, 68, Gget2)(d, 0, fs_ss[i][0], &c->values[i]) < 0)
            goto done;
    if (GM(d, 110, FSGetConst)(d, 0, c->constant, 1) < 0)
        goto done;
    c->texture = t;
    t = 0;
    c->changed = FS_CHANGED_CONST;
    {
        float tile = fs_pack_version >= 3 ? FS_OUTLINE_TILE : FS_TILE,
              atlas = fs_pack_version >= 3 ? FS_OUTLINE_ATLAS : FS_ATLAS;
        float bounds[4] = {((dest % 12) * tile + .5f) / atlas, ((dest / 12) * tile + .5f) / atlas,
                           ((dest % 12 + 1) * tile - .5f) / atlas, ((dest / 12 + 1) * tile - .5f) / atlas};
        if (GM(d, 109, GBConst)(d, 0, bounds, 1) < 0)
            goto done;
    }
    c->changed |= FS_CHANGED_TEXTURE;
    if (GM(d, 65, Gbind)(d, 0, field) < 0)
        goto done;
    c->changed |= FS_CHANGED_SHADER;
    if (GM(d, 107, Gout)(d, fs_ps) < 0)
        goto done;
    for (u32 i = 0; i < COUNT(fs_ss); i++)
        if (c->values[i] != fs_ss[i][1])
        {
            c->changed |= FS_CHANGED_SAMPLER(i);
            if (GM(d, 69, Gset2)(d, 0, fs_ss[i][0], fs_ss[i][1]) < 0)
                goto done;
        }
    if (native_producer)
    {
        /* The native deferred renderer sets its font state once per page and
         * emits every glyph draw before the page-end hook. Keep the SDF
         * bindings for that page and only update per-glyph geometry inputs. */
        fs_batch.active = 1;
        fs_note(1u << 19, "SDF native page batch active");
        fs_batch.device = d;
        fs_batch.ps = ps;
        fs_batch.texture = c->texture;
        c->texture = 0;
        fs_batch.field = field;
        fs_batch.page = p;
        fs_batch.dest = dest;
        fs_batch.have_dest = 1;
        fs_batch.sampler_mask = 0;
        for (u32 i = 0; i < COUNT(fs_ss); i++)
        {
            fs_batch.values[i] = c->values[i];
            if (c->changed & FS_CHANGED_SAMPLER(i))
                fs_batch.sampler_mask |= 1u << i;
        }
        for (int i = 0; i < 4; i++)
            fs_batch.constant[i] = c->constant[i];
    }
    ok = 1;
done:
    if (!ok && c->changed)
    {
        fs_note(1u << 15, "SDF shader binding rejected");
        if (!fs_end(d, c))
            ok = -1; /* native fallback is unsafe after persistent restore failure */
    }
    ms_release(&vs);
    ms_release(&ps);
    ms_release(&t);
    if (ok <= 0)
        fs_skips++;
    return ok;
}
