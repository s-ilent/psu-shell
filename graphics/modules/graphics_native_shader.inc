/* Scoped shader ownership in the existing draw owner. No native object
 * replacement, no COM vtable hook, no second native renderer. */
#include "native_shader_match.inc"
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
#include "native_shared_compile.inc"
#include "native_pixel_constants.inc"
#endif
#define NS_SLOTS 19u
#define NS_ARCHIVE_FAMILIES 4u
#define NS_IDENTITY_COUNT (NS_SLOTS + NS_ARCHIVE_FAMILIES)
#ifndef NS_OWNER
#define NS_OWNER (*(volatile u32*)0xd610b0u)
#define NS_LIVE_SLOT(owner, slot, pixel) (*(void**)((owner) + 8 + 20 * (slot) + 4 * (pixel)))
#endif
static void* ns_compiled[COUNT(ns_programs)];
static u8 ns_compile_fault[COUNT(ns_programs)];
static u32 ns_checked[NS_IDENTITY_COUNT], ns_vs[NS_IDENTITY_COUNT], ns_ps[NS_IDENTITY_COUNT], ns_owner;
/* Retain the exact identities we validated. A stale pointer cannot be reused
 * for a different COM object while this bounded cache owns a reference. */
static void* ns_identity[NS_IDENTITY_COUNT][2];
static u32 ns_last = NS_SLOTS, ns_slot_faults;
static u32 ns_fault, ns_draws, ns_fallback, ns_unmatched, ns_compiles, ns_discovered, ns_replaced_slots;
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
/* A shared implementation can fail while the reference replacement and
 * independent AO material remain usable. These are slot-local faults. */
static u32 ns_shared_slot_faults, ns_shared_draws, ns_shared_rejects;
static u32 ns_fog_slot_faults, ns_fog_draws, ns_fog_rejects;
static u32 ns_pixel_faults[2], ns_pixel_draws, ns_pixel_candidates;
/* Archive-only pairs have no verified manager slot. Own only observed exact
 * pairs; a small negative cache avoids rereading ordinary foreign shaders. */
static const char* const ns_archive_names[NS_ARCHIVE_FAMILIES] = {
    "SceneNrm", "SceneTex0", "SceneTex1", "SceneTex2"};
static void* ns_archive_misses[8][2];
static u32 ns_archive_miss_next, ns_archive_draws;
static u32 ns_archive_family(const char* name)
{
    for (u32 i = 0; i < NS_ARCHIVE_FAMILIES; i++)
        if (ns_equal_name(name, ns_archive_names[i]))
            return i;
    return NS_ARCHIVE_FAMILIES;
}
static void ns_archive_clear(void)
{
    for (u32 i = 0; i < COUNT(ns_archive_misses); i++)
    {
        ms_release(&ns_archive_misses[i][0]);
        ms_release(&ns_archive_misses[i][1]);
    }
    ns_archive_miss_next = 0;
}
#endif
enum { NS_WRITE_VS = 1, NS_WRITE_PS = 2, NS_WRITE_FOG_CONSTANTS = 4, NS_WRITE_FOG_ENABLE = 8, NS_WRITE_PIXEL_LIGHT = 16 };
typedef struct
{
    void *vs, *ps;
    u32 active, slot, shared, writes, pixel_lit;
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    u32 fog;
    float old_fog[12], old_light[24];
#endif
} NSChange;
static void ns_forget_slot(u32 slot)
{
    if (slot < NS_IDENTITY_COUNT)
    {
        ns_checked[slot] = ns_vs[slot] = ns_ps[slot] = 0;
        ns_slot_faults &= ~(1u << slot);
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
        ns_shared_slot_faults &= ~(1u << slot);
        ns_fog_slot_faults &= ~(1u << slot);
        ns_pixel_faults[0] &= ~(1u << slot);
        ns_pixel_faults[1] &= ~(1u << slot);
#endif
        ms_release(&ns_identity[slot][0]);
        ms_release(&ns_identity[slot][1]);
        if (ns_last == slot)
            ns_last = NS_SLOTS;
    }
}
static void ns_sync_owner(u32 owner)
{
    if (owner != ns_owner)
    {
        for (u32 i = 0; i < NS_IDENTITY_COUNT; i++)
            ns_forget_slot(i);
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
        ns_archive_clear();
#endif
        ns_owner = owner;
    }
}
static int ns_live_pair(u32 slot, void* vs, void* ps)
{
    u32 owner = NS_OWNER;
    return owner && owner == ns_owner && slot < NS_SLOTS && ns_vs[slot] &&
           ns_ps[slot] && ns_identity[slot][0] == vs && ns_identity[slot][1] == ps &&
           NS_LIVE_SLOT(owner, slot, 0) == vs && NS_LIVE_SLOT(owner, slot, 1) == ps;
}
static void ns_free(void)
{
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    ns_shared_free();
#endif
    for (u32 i = 0; i < COUNT(ns_programs); i++)
    {
        ms_release(&ns_compiled[i]);
        ns_compile_fault[i] = 0;
    }
    for (u32 i = 0; i < NS_IDENTITY_COUNT; i++)
        ns_forget_slot(i);
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    ns_archive_clear();
#endif
    ns_owner = ns_fault = ns_slot_faults = 0;
    ns_last = NS_SLOTS;
}
static int ns_program_match(void* vs, void* ps, const char* name, u32* outv, u32* outp)
{
    u32 bytes[2] = {0, 0}, sizes[2];
    void* objects[2] = {vs, ps};
    u32* code[2] = {0, 0};
    int ok = -1;
    for (u32 i = 0; i < 2; i++)
    {
        if (GM(objects[i], 4, Gcode)(objects[i], 0, &bytes[i]) < 0 || bytes[i] < 8 || bytes[i] > 16384 ||
            (bytes[i] & 3))
            goto end;
        code[i] = (u32*)HeapAlloc(GetProcessHeap(), 0, bytes[i]);
        if (!code[i])
            goto end;
        sizes[i] = bytes[i];
        if (GM(objects[i], 4, Gcode)(objects[i], code[i], &sizes[i]) < 0 || sizes[i] != bytes[i])
            goto end;
    }
    ok = 0;
    for (u32 i = 0; i < COUNT(ns_programs); i++)
    {
        const NSProgram* v = &ns_programs[i];
        int named = name && ns_slot_name(name, v->name);
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
        if (!name)
            named = ns_archive_family(v->name) < NS_ARCHIVE_FAMILIES;
#endif
        if (v->pixel || !named || !ns_match(v, code[0], bytes[0] / 4))
            continue;
        for (u32 j = 0; j < COUNT(ns_programs); j++)
        {
            const NSProgram* p = &ns_programs[j];
            if (!p->pixel || !ns_equal_name(v->name, p->name) || !ns_match(p, code[1], bytes[1] / 4))
                continue;
            *outv = i + 1;
            *outp = j + 1;
            ok = 1;
            goto end;
        }
    }
end:
    for (u32 i = 0; i < 2; i++)
        if (code[i])
            HeapFree(GetProcessHeap(), 0, code[i]);
    return ok;
}
/* Discovery uses live manager slots, not the historical creation log. The
 * observed bound pair supplies valid COM references for identity checks. */
static int ns_check_slot(u32 owner, u32 slot, void* vs, void* ps)
{
    void *v = NS_LIVE_SLOT(owner, slot, 0), *p = NS_LIVE_SLOT(owner, slot, 1);
    int result;
    if (ns_checked[slot] && (ns_identity[slot][0] != v || ns_identity[slot][1] != p))
        ns_forget_slot(slot);
    if (v != vs || p != ps)
        return 0;
    if (!ns_checked[slot])
    {
        result = ns_program_match(vs, ps, gd_names[slot], &ns_vs[slot], &ns_ps[slot]);
        if (result < 0)
            return 0; /* transient read/allocation failure is retryable */
        GM(vs, 1, GU0)(vs);
        GM(ps, 1, GU0)(ps);
        ns_identity[slot][0] = vs;
        ns_identity[slot][1] = ps;
        ns_checked[slot] = 1;
        if (!result)
        {
            ns_unmatched++;
            g_msg("native shader pair not in exact archive");
            g_msg(gd_names[slot]);
        }
        else
            ns_discovered++;
    }
    return ns_vs[slot] && ns_ps[slot];
}
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
static u32 ns_archive_pair(u32 owner, void* vs, void* ps)
{
    u32 v = 0, p = 0;
    /* Named manager contracts always have priority, including rejection.
     * Do not reinterpret a failed named material as an auxiliary pass. */
    for (u32 i = 0; i < NS_SLOTS; i++)
        if (NS_LIVE_SLOT(owner, i, 0) == vs && NS_LIVE_SLOT(owner, i, 1) == ps)
            return NS_IDENTITY_COUNT;
    for (u32 i = NS_SLOTS; i < NS_IDENTITY_COUNT; i++)
        if (ns_identity[i][0] == vs && ns_identity[i][1] == ps)
            return i;
    for (u32 i = 0; i < COUNT(ns_archive_misses); i++)
        if (ns_archive_misses[i][0] == vs && ns_archive_misses[i][1] == ps)
            return NS_IDENTITY_COUNT;
    int result = ns_program_match(vs, ps, 0, &v, &p);
    if (result < 0)
        return NS_IDENTITY_COUNT;
    if (!result)
    {
        u32 i = ns_archive_miss_next++ % COUNT(ns_archive_misses);
        ms_release(&ns_archive_misses[i][0]);
        ms_release(&ns_archive_misses[i][1]);
        GM(vs, 1, GU0)(vs);
        GM(ps, 1, GU0)(ps);
        ns_archive_misses[i][0] = vs;
        ns_archive_misses[i][1] = ps;
        return NS_IDENTITY_COUNT;
    }
    u32 slot = NS_SLOTS + ns_archive_family(ns_programs[v - 1].name);
    if (slot >= NS_IDENTITY_COUNT)
        return NS_IDENTITY_COUNT;
    ns_forget_slot(slot);
    GM(vs, 1, GU0)(vs);
    GM(ps, 1, GU0)(ps);
    ns_identity[slot][0] = vs;
    ns_identity[slot][1] = ps;
    ns_checked[slot] = 1;
    ns_vs[slot] = v;
    ns_ps[slot] = p;
    g_msg("native archive-only shader pair observed");
    g_msg(ns_programs[v - 1].name);
    return slot;
}
#endif
static void* ns_compile(void* d, u32 id)
{
    void *blob = 0, *err = 0;
    GBCompile compile;
    GHR h;
    const NSProgram* p;
    if (!id || id > COUNT(ns_programs))
        return 0;
    --id;
    p = &ns_programs[id];
    if (ns_compile_fault[id])
        return 0;
    if (ns_compiled[id])
        return ns_compiled[id];
    compile = gb_get_compiler();
    if (!compile)
        goto fail;
    h = compile(p->source, p->bytes, p->name, 0, 0, "main", p->pixel ? "ps_3_0" : "vs_3_0", 0, 0, &blob, &err);
    if (h < 0 || !blob)
        goto fail;
    h = GM(d, p->pixel ? 106 : 91, Gshader)(d, GM(blob, 3, GBPointer)(blob), &ns_compiled[id]);
    if (h < 0 || !ns_compiled[id])
        goto fail;
    ms_release(&blob);
    ms_release(&err);
    ns_compiles++;
    return ns_compiled[id];
fail:
    gp_compiler_diagnostic(err, "native shader replacement: ");
    ms_release(&blob);
    ms_release(&err);
    ms_release(&ns_compiled[id]);
    ns_compile_fault[id] = 1;
    g_msg(p->name);
    return 0;
}
static int ns_end(void* d, NSChange* c)
{
    int ok = 1;
    if (!c->active)
        return 1;
    if ((c->writes & NS_WRITE_PS) && GM(d, 107, Gout)(d, c->ps) < 0)
        ok = 0;
    if ((c->writes & NS_WRITE_VS) && GM(d, 92, Gout)(d, c->vs) < 0)
        ok = 0;
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    if ((c->writes & NS_WRITE_PIXEL_LIGHT) && GM(d, 109, GBConst)(d, 80, c->old_light, 6) < 0)
        ok = 0;
    if (c->fog)
    {
        if ((c->writes & NS_WRITE_FOG_CONSTANTS) && GM(d, 109, GBConst)(d, 75, c->old_fog, 3) < 0)
            ok = 0;
        if ((c->writes & NS_WRITE_FOG_ENABLE) && GM(d, 57, Gset)(d, 28, c->fog) < 0)
            ok = 0;
    }
#endif
    ms_release(&c->ps);
    ms_release(&c->vs);
    c->active = c->writes = 0;
    if (!ok)
    {
        ns_fault = pl_fault = 1;
        g_msg("native shader pair restoration failed");
    }
    return ok;
}
/* Fault the implementation actually attempted, not the proven identity.
 * A rejected shared draw retries the original immediately; the next draw
 * may use the reference SM3 pair. Independent geometry can still use
 * the original identity after either implementation is rejected. */
static void ns_reject_pair(const NSChange* c)
{
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    if (c->pixel_lit)
    {
        ns_pixel_faults[c->fog != 0] |= 1u << c->slot;
        return;
    }
    if (c->fog)
    {
        ns_fog_slot_faults |= 1u << c->slot;
        ns_fog_rejects++;
        return;
    }
    if (c->shared)
    {
        ns_shared_slot_faults |= 1u << c->slot;
        ns_shared_rejects++;
        return;
    }
#endif
    ns_slot_faults |= 1u << c->slot;
}
static int ns_begin(void* d, NSChange* c)
{
    u32 slot, fog = 0, owner;
    void *vs, *ps;
    GHR h;
    int safe = 1;
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    float fog_values[12], light[24];
    c->fog = 0;
#endif
    c->active = c->shared = c->writes = c->pixel_lit = 0;
    c->slot = NS_SLOTS;
    c->vs = c->ps = 0;
    if (ns_fault || pl_fault || !pl_enabled || g_recording || g_multithread || g_capture_modes.active ||
        mt_debug_active())
        return 0;
    owner = NS_OWNER;
    ns_sync_owner(owner);
    if (!owner)
        return 0;
    if (GM(d, 93, Gout)(d, &c->vs) < 0 || !c->vs || GM(d, 108, Gout)(d, &c->ps) < 0 || !c->ps)
        goto end;
    if (GM(d, 58, Gget)(d, 28, &fog) < 0)
        goto end;
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    if (fog && (!de_native_fog_read(d, fog_values) || fog_values[3] == 0))
        goto end;
#else
    if (fog)
        goto end;
#endif
    slot = ns_last;
    if (slot >= NS_SLOTS || !ns_check_slot(owner, slot, c->vs, c->ps))
    {
        for (slot = 0; slot < NS_SLOTS; slot++)
            if (ns_check_slot(owner, slot, c->vs, c->ps))
                break;
    }
    if (slot < NS_SLOTS && ns_live_pair(slot, c->vs, c->ps))
        ns_last = slot;
    else
    {
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
        if (fog || (slot = ns_archive_pair(owner, c->vs, c->ps)) >= NS_IDENTITY_COUNT)
            goto end;
#else
        goto end;
#endif
    }
    c->slot = slot;
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    if(slot==9||slot==10)ns_pixel_candidates++;
    if ((slot == 9 || slot == 10) && !(ns_pixel_faults[fog != 0] & (1u << slot)) &&
        ns_pixel_read(d,light) &&
        GM(d, 110, GBConst)(d, 80, c->old_light, 6) >= 0 &&
        (!fog || GM(d, 110, GBConst)(d, 75, c->old_fog, 3) >= 0) &&
        ns_shared_pair_variant(d, ns_vs[slot], ns_ps[slot], &vs, &ps, 2u | (fog != 0)))
    {
        c->shared = c->pixel_lit = 1;
        c->fog = fog;
    }
    else if (fog)
    {
        /* Verified scene contracts only, not shadow, glare or velocity. */
        if (slot < 2 || slot > 13 || (ns_fog_slot_faults & (1u << slot)) ||
            !ns_shared_pair_variant(d, ns_vs[slot], ns_ps[slot], &vs, &ps, 1) ||
            GM(d, 110, GBConst)(d, 75, c->old_fog, 3) < 0)
            goto end;
        c->shared = 1;
        c->fog = fog;
    }
    else
#endif
    {
        if (ns_slot_faults & (1u << slot))
            goto end; /* identity remains available to the geometry owner */
        /* Candidate compile/create or previous submission failure keeps the
         * complete existing reference pair, never a half-replaced pair. */
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
        c->shared = !(ns_shared_slot_faults & (1u << slot)) &&
                    ns_shared_pair(d, ns_vs[slot], ns_ps[slot], &vs, &ps);
        if (!c->shared)
#endif
        {
            if (!(vs = ns_compile(d, ns_vs[slot])) || !(ps = ns_compile(d, ns_ps[slot])))
                goto end;
        }
    }
    c->slot = slot;
    c->active = 1;
    h = 0;
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
    if (c->pixel_lit)
    {
        c->writes |= NS_WRITE_PIXEL_LIGHT;
        h = GM(d, 109, GBConst)(d, 80, light, 6);
    }
    if (h >= 0 && c->fog)
    {
        /* A rejected D3D call may have partially changed state: mark the
         * attempt before the call, but never restore unattempted fields. */
        c->writes |= NS_WRITE_FOG_CONSTANTS;
        h = GM(d, 109, GBConst)(d, 75, fog_values, 3);
        if (h >= 0)
        {
            c->writes |= NS_WRITE_FOG_ENABLE;
            h = GM(d, 57, Gset)(d, 28, 0);
        }
    }
#endif
    if (h >= 0)
    {
        c->writes |= NS_WRITE_VS;
        h = GM(d, 92, Gout)(d, vs);
    }
    if (h >= 0)
    {
        c->writes |= NS_WRITE_PS;
        h = GM(d, 107, Gout)(d, ps);
    }
    if (h < 0)
    {
        safe = ns_end(d, c);
        ns_reject_pair(c);
        c->pixel_lit = 0; /* caller draws the original pair after a safe bind rejection */
        g_msg("native shader pair bind failed");
    }
end:
    if (!c->active)
    {
        ms_release(&c->ps);
        ms_release(&c->vs);
    }
    return safe ? c->active != 0 : -1;
}
/* 1: native retry, 0: no retry, -1: failed restoration; do not submit. */
static int ns_finish(void* d, NSChange* c, GHR h)
{
    if (!ns_end(d, c))
        return -1;
    if (h >= 0)
    {
        ns_draws++;
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
        if (c->shared)
            ns_shared_draws++;
        if (c->pixel_lit)
            ns_pixel_draws++;
        if (c->fog)
            ns_fog_draws++;
        if (c->slot >= NS_SLOTS)
            ns_archive_draws++;
#endif
        ns_replaced_slots |= 1u << c->slot;
        return 0;
    }
    ns_reject_pair(c);
    ns_fallback++;
    return 1;
}
