/* Sparse B3.4 private evaluator -> hierarchy -> skinning palette experiment.
   Optional same-frame draw substitution; only original whole-model
   ordinary clips, no special tracks, IK, workspace or boundary crossing. */
#include "native_motion.h"
#include "native_draw.h"
static BNClock bn_clocks[BN_CLOCK_CAP];
static __declspec(align(16)) BNDraw bn_draws[BN_DRAW_CAP];
static u32 bn_draw_count, bn_owner, bn_slots, bn_matched, bn_used, bn_reused, bn_published;
typedef void(__cdecl* BNEval)(void*, const void*, const void*, float);
typedef void(__cdecl* BNBuild)(void*, const void*, const void*, const void*);
static __declspec(align(16)) u32 bn_base[B_NATIVE_BONES * 12u], bn_next[BN_PHASE_CAP][B_NATIVE_BONES * 12u];
static __declspec(align(16)) u32 bn_local[B_NATIVE_BONES * 12u], bn_fractional[B_NATIVE_BONES * 12u], bn_root[16];
static __declspec(align(16)) u32 bn_hbase[B_NATIVE_BONES * 16u], bn_hnext[BN_PHASE_CAP][B_NATIVE_BONES * 16u];
static __declspec(align(16)) u32 bn_pbase[B_NATIVE_BONES * 16u], bn_pnext[BN_PHASE_CAP][B_NATIVE_BONES * 16u],
    bn_world[16];
static u32 bn_sample, bn_seen, bn_eval_wrap, bn_build_wrap, bn_palette_wrap;
static u32 bn_model, bn_out, bn_n, bn_frame, bn_hout, bn_hframe;
static u32 bn_attempt[3], bn_pass[3], bn_changed[3], bn_reject[3], bn_mismatch[3];
static void bn_clear(void)
{
    bn_frame = bn_hframe = bn_eval_wrap = bn_build_wrap = bn_palette_wrap = 0;
}
static void bn_begin(void)
{
    bn_clear();
    bn_seen = bn_draw_count = 0;
    if (b_config_native_smooth && (!b_armed || B_U32(PSU_B_TICK) - b_tick != 1u || B_U32(PSU_B_ROOT) != b_root ||
                                   render_generation != b_generation))
        bn_clock_clear(bn_clocks);
    bn_sample = b_config_native && b_armed && !b_failed && (b_config_native_smooth || b_frame % 120u == 0);
}
static int bn_draw_select(const BModelKey* key, u32* stack, double phase)
{
    BNDrawKey k = {key->model, key->source, key->aux, key->route, key->group, key->root, key->n};
    const u32* out;
    u32 slot = b_slot;
    if (!b_config_native_smooth)
        return 0;
    if (!b_active)
    {
        if (!bn_draw_observe(bn_draws, bn_draw_count, &k, (const u32*)key->source))
            return 0;
        ++bn_matched;
        slot = b_visual_ordinary_slot(b_config_rate, b_frame);
    }
    if (!(phase > 0 && phase < 1) || !slot)
        return 0;
    out = bn_draw_replay(bn_draws, bn_draw_count, &k, (const u32*)key->source, slot);
    if (!out)
        return 0;
    if (!bn_words_equal(out, (const u32*)key->source, key->n * 16u))
    {
        stack[3] = (u32)out;
        ++bn_used;
        if (!b_active)
            ++b_ord_native_ok;
    }
    return 1;
}
static void bn_log(LogBatch* batch)
{
    u32 i;
    char line[240], *p = line;
    const char* end = line + sizeof(line) - 3;
    if (!b_config_native)
        return;
    p = put(p, end, "highfps native audit (motion/hierarchy/palette)");
    for (i = 0; i < 3; i++)
    {
        p = put(p, end, " [");
        p = dec(p, end, bn_attempt[i]);
        p = put_char(p, end, '/');
        p = dec(p, end, bn_pass[i]);
        p = put_char(p, end, '/');
        p = dec(p, end, bn_changed[i]);
        p = put_char(p, end, '/');
        p = dec(p, end, bn_reject[i]);
        p = put_char(p, end, '/');
        p = dec(p, end, bn_mismatch[i]);
        p = put_char(p, end, ']');
    }
    log_batch_line("highfps", batch, line, p, sizeof(line));
    if (b_config_native_smooth)
    {
        p = line;
        p = put(p, end, "highfps native draw published=");
        p = dec(p, end, bn_published);
        p = put(p, end, " matched=");
        p = dec(p, end, bn_matched);
        p = put(p, end, " substituted=");
        p = dec(p, end, bn_used);
        p = put(p, end, " replay_rebuilt=");
        p = dec(p, end, bn_reused);
        log_batch_line("highfps", batch, line, p, sizeof(line));
    }
}
static void bn_fill(u32* p, u32 n)
{
    u32 i;
    for (i = 0; i < n; i++)
        ((volatile u32*)p)[i] = 0x7fc00000u;
}
static void bn_copy(u32* p, const u32* q, u32 n)
{
    u32 i;
    for (i = 0; i < n; i++)
        ((volatile u32*)p)[i] = q[i];
}
static void bn_eval_after(const u32* a)
{
    BNEval eval = (BNEval)PSU_B_MOTION_EVAL;
    u32 model = a[1], clip = a[2], out = a[0], n, i, slot, changed, global, total = 0;
    const u32* c = (const u32*)clip;
    union
    {
        u32 u;
        float f;
    } t, lo, hi, next;
    ++bn_attempt[0];
    bn_frame = 0;
    BReadScope scope;
    b_read_begin(&scope);
    if (!b_pose_scoped(&scope, model, 0x34) || !b_pose_scoped(&scope, clip, 20))
        goto reject;
    n = *(const u32*)(model + 0x28);
    if (!n || n > B_NATIVE_BONES || !b_pose_scoped(&scope, out, n * 48u) ||
        !b_pose_scoped(&scope, *(const u32*)(model + 0x30), n * 144u))
        goto reject;
    if (c[0] != 0x10040001u && c[0] != 0x10020001u)
        goto reject;
    if (!c[3] || c[3] > 4096u || !b_pose_scoped(&scope, c[4], c[3] * 40u))
        goto reject;
    for (i = 0; i < c[3]; i++)
        if (!bn_track_safe(((const u32*)(c[4] + 40u * i))[0]))
            goto reject;
    t.u = a[3];
    lo.u = c[1];
    hi.u = c[2];
    if (!bn_finite(t.u) || !bn_finite(lo.u) || !bn_finite(hi.u) || !bn_time(t.f, lo.f, hi.f, &next.f))
        goto reject;
    bn_slots = b_config_native_smooth ? b_visual_slots(b_config_rate, b_frame) : 1u;
    if (!bn_slots || bn_slots > BN_PHASE_CAP)
        goto reject;
    for (slot = 0; slot < bn_slots; slot++)
    {
        next.f =
            t.f + (b_config_native_smooth ? (float)(.5 * b_visual_fraction(b_config_rate, b_frame, slot + 1u)) : .25f);
        if (!(next.f > t.f && next.f < hi.f))
            goto reject;
    }
    bn_fill(bn_base, n * 12u);
    global = B_U32(PSU_B_MOTION_GLOBAL);
    eval(bn_base, (const void*)model, (const void*)clip, t.f);
    B_U32(PSU_B_MOTION_GLOBAL) = global;
    if (!bn_same_local(bn_base, (const u32*)out, n))
        goto mismatch;
    for (slot = 0; slot < bn_slots; slot++)
    {
        next.f =
            t.f + (b_config_native_smooth ? (float)(.5 * b_visual_fraction(b_config_rate, b_frame, slot + 1u)) : .25f);
        bn_fill(bn_next[slot], n * 12u);
        eval(bn_next[slot], (const void*)model, (const void*)clip, next.f);
        B_U32(PSU_B_MOTION_GLOBAL) = global;
        if (!bn_diff(bn_base, bn_next[slot], n, &changed))
            goto mismatch;
        total += changed;
        if (!bn_same_local(bn_base, (const u32*)out, n))
            goto mismatch;
    }
    ++bn_pass[0];
    bn_changed[0] += total;
    bn_model = model;
    bn_out = out;
    bn_n = n;
    bn_frame = b_frame;
    return;
reject:
    ++bn_reject[0];
    return;
mismatch:
    ++bn_mismatch[0];
}
static void bn_build_before(const u32* a)
{
    u32 model = a[1], local = a[2], root = a[3], n = bn_n;
    bn_build_wrap = 0;
    bn_hframe = 0;
    if (bn_frame != b_frame || model != bn_model || local != bn_out)
    {
        bn_frame = 0;
        return;
    }
    BReadScope scope;
    b_read_begin(&scope);
    if (!n || n > B_NATIVE_BONES || !b_pose_scoped(&scope, local, n * 48u) ||
        (root && !b_pose_scoped(&scope, root, 64)))
    {
        bn_frame = 0;
        ++bn_reject[1];
        return;
    }
    bn_copy(bn_local, (const u32*)local, n * 12u);
    if (root)
        bn_copy(bn_root, (const u32*)root, 16);
    bn_build_wrap = 1;
}
static void bn_build_after(const u32* a)
{
    BNBuild build = (BNBuild)PSU_B_MOTION_BUILD;
    u32 out = a[0], model = a[1], local = a[2], root = a[3], n = bn_n, i, slot, changed, global, nodes, preserved,
        replaced, diff, total = 0;
    bn_build_wrap = 0;
    bn_frame = 0;
    ++bn_attempt[1];
    BReadScope scope;
    b_read_begin(&scope);
    if (model != bn_model || local != bn_out || !n || n > B_NATIVE_BONES || !b_pose_scoped(&scope, model, 0x34) ||
        *(const u32*)(model + 0x28) != n || !b_pose_scoped(&scope, local, n * 48u) ||
        !b_pose_scoped(&scope, out, n * 64u) || (root && !b_pose_scoped(&scope, root, 64)))
        goto reject;
    nodes = *(const u32*)(model + 0x30);
    if (!b_pose_scoped(&scope, nodes, n * 144u))
        goto reject;
    for (i = 0; i < n; i++)
    {
        const u32* node = (const u32*)(nodes + i * 144u);
        if (!bn_node_safe(node[0], *(const short*)((const u8*)node + 6), i))
            goto reject;
    }
    if (!bn_same_local(bn_local, (const u32*)local, n) || (root && (!bn_same_matrix(bn_root, (const u32*)root, 1))))
        goto mismatch;
    bn_fill(bn_hbase, n * 16u);
    global = B_U32(PSU_B_MOTION_GLOBAL);
    build(bn_hbase, (const void*)model, bn_local, root ? bn_root : 0);
    B_U32(PSU_B_MOTION_GLOBAL) = global;
    if (!bn_same_matrix(bn_hbase, (const u32*)out, n))
        goto mismatch;
    for (slot = 0; slot < bn_slots; slot++)
    {
        if (!bn_merge(bn_base, bn_next[slot], bn_local, bn_fractional, n, &preserved, &replaced, &diff))
            goto reject;
        bn_fill(bn_hnext[slot], n * 16u);
        build(bn_hnext[slot], (const void*)model, bn_fractional, root ? bn_root : 0);
        B_U32(PSU_B_MOTION_GLOBAL) = global;
        if (!bn_matrix_diff(bn_hbase, bn_hnext[slot], n, &changed))
            goto mismatch;
        total += changed;
        if (!bn_same_matrix(bn_hbase, (const u32*)out, n) || !bn_same_local(bn_local, (const u32*)local, n) ||
            (root && (!bn_same_matrix(bn_root, (const u32*)root, 1))))
            goto mismatch;
    }
    ++bn_pass[1];
    bn_changed[1] += total;
    bn_hout = out;
    bn_hframe = b_frame;
    return;
reject:
    ++bn_reject[1];
    return;
mismatch:
    ++bn_mismatch[1];
}
static void bn_palette_after(const u32* a)
{
    BNBuild palette = (BNBuild)PSU_B_MOTION_PALETTE;
    u32 out = a[0], model = a[1], input = a[2], world = a[3], n = bn_n, m, nodes, i, slot, changed, global, total = 0;
    u8 seen[B_NATIVE_BONES];
    bn_palette_wrap = 0;
    bn_hframe = 0;
    ++bn_attempt[2];
    BReadScope scope;
    b_read_begin(&scope);
    if (model != bn_model || input != bn_hout || !n || n > B_NATIVE_BONES || !b_pose_scoped(&scope, model, 0x38u) ||
        *(const u32*)(model + 0x28) != n)
        goto reject;
    m = *(const u32*)(model + 0x34);
    nodes = *(const u32*)(model + 0x30);
    if (!m || m > B_NATIVE_BONES || !b_pose_scoped(&scope, nodes, n * 144u) || !b_pose_scoped(&scope, input, n * 64u) ||
        !b_pose_scoped(&scope, out, m * 64u) || (world && !b_pose_scoped(&scope, world, 64u)))
        goto reject;
    if (out < input + n * 64u && input < out + m * 64u)
        goto reject;
    if (world && out < world + 64u && world < out + m * 64u)
        goto reject;
    for (i = 0; i < m; i++)
        ((volatile u8*)seen)[i] = 0;
    for (i = 0; i < n; i++)
    {
        const u32* node = (const u32*)(nodes + i * 144u);
        int idx = *(const short*)((const u8*)node + 4);
        if (idx == -1)
            continue;
        if (idx < 0 || (u32)idx >= m || seen[idx])
            goto reject;
        seen[idx] = 1;
    }
    for (i = 0; i < m; i++)
        if (!seen[i])
            goto reject;
    if (!bn_same_matrix(bn_hbase, (const u32*)input, n))
        goto mismatch;
    if (world)
    {
        for (i = 0; i < 16; i++)
        {
            bn_world[i] = ((const u32*)world)[i];
            if (!bn_finite(bn_world[i]))
                goto reject;
        }
    }
    bn_fill(bn_pbase, m * 16u);
    global = B_U32(PSU_B_MOTION_GLOBAL);
    palette(bn_pbase, (const void*)model, bn_hbase, world ? bn_world : 0);
    B_U32(PSU_B_MOTION_GLOBAL) = global;
    if (!bn_same_matrix(bn_pbase, (const u32*)out, m))
        goto mismatch;
    for (slot = 0; slot < bn_slots; slot++)
    {
        bn_fill(bn_pnext[slot], m * 16u);
        palette(bn_pnext[slot], (const void*)model, bn_hnext[slot], world ? bn_world : 0);
        B_U32(PSU_B_MOTION_GLOBAL) = global;
        if (!bn_matrix_diff(bn_pbase, bn_pnext[slot], m, &changed))
            goto mismatch;
        total += changed;
        if (!bn_same_matrix(bn_pbase, (const u32*)out, m) || !bn_same_matrix(bn_hbase, (const u32*)input, n) ||
            (world && (!bn_same_matrix(bn_world, (const u32*)world, 1))))
            goto mismatch;
    }
    ++bn_pass[2];
    bn_changed[2] += total;
    if (b_config_native_smooth && total &&
        bn_draw_publish(bn_draws, &bn_draw_count, bn_owner, model, out, m, bn_slots, (const u32*)out, bn_pnext))
        ++bn_published;
    return;
reject:
    ++bn_reject[2];
    return;
mismatch:
    ++bn_mismatch[2];
}
/* saved ESP points to EFLAGS; caller return is [1], four args start at [2].
   Invalidate on other evaluators and alternate hierarchy calls because the
   engine shares its joint workspace between models. */
static void bn_record(u32 id, const u32* saved)
{
    const u32* a = (const u32*)saved[3] + 2;
    if (b_active)
    {
        if (id == 66 && b_config_native_smooth)
        {
            bn_invalidate_source(bn_draws, bn_draw_count, a[0]);
            ++bn_reused;
        }
        bn_clear();
        return;
    }
    if (!bn_sample || !b_armed || b_failed)
    {
        bn_clear();
        return;
    }
    if (id == 60)
    {
        union
        {
            u32 u;
            float f;
        } time;
        int step = 1;
        bn_clear();
        bn_owner = saved[0];
        time.u = a[3];
        if (b_config_native_smooth)
        {
            step = bn_clock_step(bn_clocks, bn_owner, a[1], a[2], b_frame, time.f);
            if (step < 0)
                bn_invalidate_owner(bn_draws, bn_draw_count, bn_owner);
        }
        if (step > 0 && bn_seen < 2u)
        {
            ++bn_seen;
            bn_eval_wrap = 1;
        }
    }
    else if (id == 61 && bn_eval_wrap)
    {
        bn_eval_wrap = 0;
        bn_eval_after(a);
    }
    else if (id == 62)
    {
        bn_clear();
    }
    else if (id == 63)
    {
        bn_build_before(a);
    }
    else if (id == 64 && bn_build_wrap)
    {
        bn_build_after(a);
    }
    else if (id == 65)
    {
        bn_clear();
    }
    else if (id == 66)
    {
        bn_palette_wrap = bn_hframe == b_frame && a[1] == bn_model && a[2] == bn_hout;
        if (!bn_palette_wrap)
        {
            bn_hframe = 0;
            if (b_config_native_smooth)
                bn_invalidate_source(bn_draws, bn_draw_count, a[0]);
        }
    }
    else if (id == 67 && bn_palette_wrap)
    {
        bn_palette_after(a);
    }
}
