#include "../core/trace_samples.h"
/* _ReturnAddress is a compiler intrinsic on both MSVC and clang-cl. */
void* _ReturnAddress(void);
void* _AddressOfReturnAddress(void);
#pragma intrinsic(_AddressOfReturnAddress)
#pragma intrinsic(_ReturnAddress)
/* Glyph records are 0x3c bytes. The enqueue routines reuse their pool.
   Tag every enqueue before the original writes its record; collisions fail closed. */
static const u32 glyph_sites[] = {PSU_VA_4B874E, PSU_VA_4B8B78, PSU_VA_4B8D82};
static u32 glyph_target = PSU_FONT_ENQUEUE;
static const u32 wrapper_returns[] = {
    PSU_VA_557209, PSU_VA_567333, PSU_VA_56738B, PSU_VA_5673E8, PSU_VA_569E8F, PSU_VA_569F3E, PSU_VA_569FC7,
    PSU_VA_56F0E2, PSU_VA_570941, PSU_VA_570A11, PSU_VA_570A95, PSU_VA_5764FC, PSU_VA_57668F, PSU_VA_576999,
    PSU_VA_576A83, PSU_VA_576C08, PSU_VA_578E6A, PSU_VA_57BDA5, PSU_VA_57EED4, PSU_VA_580995, PSU_VA_58209E,
    PSU_VA_584E35, PSU_VA_584F5C, PSU_VA_587B48, PSU_VA_58A478, PSU_VA_58A4AF, PSU_VA_58B287, PSU_VA_58CAD0,
    PSU_VA_5910DF, PSU_VA_593789, PSU_VA_596E5D, PSU_VA_596F1B, PSU_VA_596FCE, PSU_VA_59700E, PSU_VA_5970C0,
    PSU_VA_59722E, PSU_VA_5972EB, PSU_VA_5973A0, PSU_VA_597454, PSU_VA_597522, PSU_VA_5975D1, PSU_VA_597690,
    PSU_VA_597787, PSU_VA_597879, PSU_VA_597994, PSU_VA_597AA3, PSU_VA_597AE3, PSU_VA_597B26, PSU_VA_598355,
    PSU_VA_5983F3, PSU_VA_598441, PSU_VA_5984E2, PSU_VA_59858A, PSU_VA_59862B, PSU_VA_5986A4, PSU_VA_59873C,
    PSU_VA_5987D2, PSU_VA_598869, PSU_VA_5988C7, PSU_VA_5995C5, PSU_VA_599FB0, PSU_VA_599FEC, PSU_VA_59A0F9,
    PSU_VA_59A135, PSU_VA_59C19D, PSU_VA_59ED4A, PSU_VA_59EFEC, PSU_VA_59F489, PSU_VA_5A0027, PSU_VA_5A1D8B,
    PSU_VA_5A1E2F, PSU_VA_5A29A4, PSU_VA_5A2A0D, PSU_VA_5A2A46, PSU_VA_5A3FBD, PSU_VA_5A7C3D, PSU_VA_5AFCCF,
    PSU_VA_5AFD06, PSU_VA_5AFD37, PSU_VA_5AFD64, PSU_VA_5AFDEE, PSU_VA_5AFE1F, PSU_VA_5AFE69, PSU_VA_5AFE92,
    PSU_VA_5B0315, PSU_VA_5B033E, PSU_VA_5B1829, PSU_VA_5B189A, PSU_VA_5B1904, PSU_VA_5B19D0, PSU_VA_5B1A39,
    PSU_VA_5B2020, PSU_VA_5B215F, PSU_VA_5B4211, PSU_VA_5B4249, PSU_VA_5B4276, PSU_VA_5B42A2, PSU_VA_5B42FC,
    PSU_VA_5B4348, PSU_VA_5B481B, PSU_VA_5B4853, PSU_VA_5B48A0, PSU_VA_5B4992, PSU_VA_5B4E62, PSU_VA_5B4E96,
    PSU_VA_5B4EC4, PSU_VA_5B4EF6, PSU_VA_5B4F56, PSU_VA_5B5086, PSU_VA_5B5123, PSU_VA_5B5139, PSU_VA_5B55D0,
    PSU_VA_5B568E, PSU_VA_5B56B3, PSU_VA_5B5947, PSU_VA_5B59DB, PSU_VA_5B5A26, PSU_VA_5B5ACD, PSU_VA_5B5B5A,
    PSU_VA_5B5BD7, PSU_VA_5B5C3D, PSU_VA_5B62C9, PSU_VA_5B6FC4, PSU_VA_5B7065, PSU_VA_5B70A7, PSU_VA_5B7147,
    PSU_VA_5B7401, PSU_VA_5B7506, PSU_VA_5B8692, PSU_VA_5B86BB, PSU_VA_5B86E4, PSU_VA_5B8793, PSU_VA_5B87C8,
    PSU_VA_5B87F1, PSU_VA_5B8A1F, PSU_VA_5B8B7A, PSU_VA_5B90AE, PSU_VA_5B92D8, PSU_VA_5B937B, PSU_VA_5B95A4,
    PSU_VA_5B98D1, PSU_VA_5B9AC4, PSU_VA_5BA183, PSU_VA_5BA1AC, PSU_VA_5BA1D5, PSU_VA_5BA64B, PSU_VA_5BA67E,
    PSU_VA_5BA722, PSU_VA_5BA755, PSU_VA_5BA7A8, PSU_VA_5BB4C4, PSU_VA_5BB57D, PSU_VA_5BB61E, PSU_VA_5BB6C6,
    PSU_VA_5BB782, PSU_VA_5BB7AB, PSU_VA_5BB7D4, PSU_VA_5BC1D1, PSU_VA_5BC223, PSU_VA_5BC2CF, PSU_VA_5BC3AB,
    PSU_VA_5BC457, PSU_VA_5BC4EE, PSU_VA_5BC595, PSU_VA_5BC638, PSU_VA_5BC6DB, PSU_VA_5BC77E, PSU_VA_5BC821,
    PSU_VA_5BC8C4, PSU_VA_5BC967, PSU_VA_5BCA0A, PSU_VA_5BCAAA, PSU_VA_5BCB4D, PSU_VA_5BCBF0, PSU_VA_5BE6C1,
    PSU_VA_5BE6E3, PSU_VA_5BE6EC, PSU_VA_5BE720, PSU_VA_5BE767, PSU_VA_5BE79B, PSU_VA_5BE7EC, PSU_VA_5BE81B,
    PSU_VA_5BE86C, PSU_VA_5BE89B, PSU_VA_5BE8EC, PSU_VA_5BE91B, PSU_VA_5BE96C, PSU_VA_5BE9F0, PSU_VA_5BEA12,
    PSU_VA_5BEB6C, PSU_VA_5BEB9A, PSU_VA_5BEBEB, PSU_VA_5BF347, PSU_VA_5BF36C, PSU_VA_5BF3CE, PSU_VA_5BF414,
    PSU_VA_5BF479, PSU_VA_5BF4BF, PSU_VA_5BF524, PSU_VA_5BF589, PSU_VA_5BF5EE, PSU_VA_5BF7B4, PSU_VA_5BF81A,
    PSU_VA_5BF993, PSU_VA_5C0265, PSU_VA_5C0311, PSU_VA_5C03C2, PSU_VA_5C03F1, PSU_VA_5C046F, PSU_VA_5C04B4,
    PSU_VA_5C05F4, PSU_VA_5C061D, PSU_VA_5C0765, PSU_VA_5C07B8, PSU_VA_5C07E1, PSU_VA_5C094E, PSU_VA_5C0996,
    PSU_VA_5C09BE, PSU_VA_5C09EE, PSU_VA_5C6FAF, PSU_VA_5C6FD0, PSU_VA_5C701D, PSU_VA_5C70A1, PSU_VA_5C70EE,
    PSU_VA_5C710F, PSU_VA_5C7148, PSU_VA_5C7169, PSU_VA_5C7871, PSU_VA_5C78BE, PSU_VA_5C799B, PSU_VA_5C79E8,
    PSU_VA_5C7AC5, PSU_VA_5C7B12, PSU_VA_5C7BEF, PSU_VA_5C7C28, PSU_VA_5C7E71, PSU_VA_5C7EBE, PSU_VA_5C7F9B,
    PSU_VA_5C7FD4, PSU_VA_5C863A, PSU_VA_5C8687, PSU_VA_5C8764, PSU_VA_5C878B, PSU_VA_5C88AD, PSU_VA_5C8FE2,
    PSU_VA_5C904B, PSU_VA_5D36A8, PSU_VA_5D3749, PSU_VA_5D37EB, PSU_VA_61AFCE, PSU_VA_61B0B4, PSU_VA_61B196,
    PSU_VA_61B24B, PSU_VA_61B333, PSU_VA_61B413, PSU_VA_61B4FD, PSU_VA_61B5FF, PSU_VA_61B764, PSU_VA_647FA4,
    PSU_VA_64993C, PSU_VA_6694FC, PSU_VA_69CBBF, PSU_VA_69CC5B, PSU_VA_69CC90, PSU_VA_69CD45, PSU_VA_69CDCF,
    PSU_VA_6B3426, PSU_VA_6B34C0, PSU_VA_6B35BB, PSU_VA_6B364B, PSU_VA_6B63BC, PSU_VA_6B7D0E, PSU_VA_6B7DFD,
    PSU_VA_6B7EE8, PSU_VA_6BFC10, PSU_VA_6BFC3F,
};
static u32 wrapper_origin(const u32* stack, u32 offset)
{
    u32 i, outer = stack[(offset + 0x9c) / 4];
    for (i = 0; i < COUNT(wrapper_returns); i++)
        if (wrapper_returns[i] == outer)
            return outer;
    return 0;
}
static u32 nested_wrapper_parent(const u32* stack, u32 off, u32 origin)
{
    u32 parent;
    if (origin != PSU_NESTED_TEXT_RETURN || !off ||
        stack[(off + PSU_NESTED_TEXT_FRAME) / 4] != PSU_TEXT_WRAPPER_INNER_RETURN)
        return 0;
    parent = wrapper_origin(stack, off + PSU_NESTED_TEXT_FRAME);
    switch (parent)
    {
    case PSU_VA_584E35:
    case PSU_VA_584F5C:
    case PSU_VA_587B48:
    case PSU_VA_5D36A8:
    case PSU_VA_5D3749:
    case PSU_VA_5D37EB:
    case PSU_VA_557209:
        return parent;
    default:
        return 0;
    }
}
#if OWNER_SCOPE
/* TSubTitle's already-physical font cast is the native centre/baseline.
   Recover the original cast and measured width from the verified caller
   frame, not the first glyph. Leave the separately scaled CSD project alone. */
static int subtitle_snapshot(OwnerTransform* t, const u32* stack, u32 off, u32 origin, u32 outer, u32 w, u32 h)
{
    union
    {
        u32 u;
        float f;
    } x, y, m, lx, ly;
    const u32* p;
    float error, half;
    if (t->kind || !off || outer != PSU_VA_557209 || !eligible(w, h) || ui_scale_percent < 50 || ui_scale_percent > 100)
        return 0;
    if (origin == PSU_NESTED_TEXT_RETURN)
    {
        if (stack[(off + PSU_NESTED_TEXT_FRAME) / 4] != PSU_TEXT_WRAPPER_INNER_RETURN)
            return 0;
        off += PSU_NESTED_TEXT_FRAME;
    }
    else if (origin != PSU_TEXT_WRAPPER_INNER_RETURN)
        return 0;
    p = stack + (off + 0x9c) / 4;
    if (p[0] != PSU_VA_557209)
        return 0;
    x.u = p[PSU_SUBTITLE_CAST_X / 4];
    y.u = p[PSU_SUBTITLE_CAST_Y / 4];
    m.u = p[PSU_SUBTITLE_MEASURED_WIDTH / 4];
    lx.u = p[PSU_SUBTITLE_LAYOUT_X / 4];
    ly.u = p[PSU_SUBTITLE_LAYOUT_Y / 4];
    if (!(x.f >= 0 && x.f <= w && y.f >= 0 && y.f < h && m.f > 0 && m.f <= w && ly.f == y.f))
        return 0;
    error = lx.f - (x.f - m.f * .5f);
    if (!(error >= -.125f && error <= .125f))
        return 0;
    half = m.f * .5f * ui_display_axis_scale(w, h, 1280.0f);
    if (x.f - half < 0 || x.f + half > w)
        return 0;
    return physical_anchor_transform(t, 31, w, h, x.f, y.f);
}
/* Result windows already place text in physical panel coordinates but
   keep the native 19px glyph size. Preserve the whole string's alignment
   point, reconstructed from its exact native layout/measurement frame. */
static int result_font_snapshot(OwnerTransform* t, const u32* stack, u32 off, u32 origin, u32 outer, u32 w, u32 h)
{
    const u32* p;
    u32 xy, width_offset = 0;
    float alignment = 1.0f;
    union { u32 u; float f; } x, y, measured;
    if (t->kind || !off || !eligible(w, h))
        return 0;
    if (origin == PSU_TEXT_WRAPPER_INNER_RETURN)
    {
        p = stack + (off + 0x9c) / 4;
        if (p[0] != outer)
            return 0;
        switch (outer)
        {
        case PSU_VA_5C7871: case PSU_VA_5C799B: case PSU_VA_5C7AC5: case PSU_VA_5C7BEF:
        case PSU_VA_5C863A: case PSU_VA_5C8764:
            xy = 0x30; width_offset = 0x14; break;
        case PSU_VA_5C7E71: case PSU_VA_5C7F9B:
            xy = 0x30; width_offset = 0x1c; break;
        case PSU_VA_5C7EBE:
            xy = 0x38; width_offset = 0x24; break;
        case PSU_VA_5C78BE: case PSU_VA_5C79E8: case PSU_VA_5C7B12: case PSU_VA_5C8687:
            xy = 0x38; width_offset = 0x1c; break;
        case PSU_VA_5C7C28: case PSU_VA_5C7FD4: case PSU_VA_5C878B:
            xy = 0x30; break;
        case PSU_VA_5C88AD:
            xy = 0x30; width_offset = 0x14; alignment = 0.5f; break;
        default:
            return 0;
        }
    }
    else
    {
        p = stack + off / 4;
        if (p[0] != origin || outer)
            return 0;
        xy = 8; /* native by-value 64-byte layout block after pointer */
        switch (origin)
        {
        case 0x5c502fu: break;
        case 0x5c50f8u: case 0x5c51ebu: width_offset = 0x7c; break;
        default: return 0;
        }
    }
    x.u = p[xy / 4]; y.u = p[xy / 4 + 1];
    if (width_offset)
    {
        measured.u = p[width_offset / 4];
        if (!(measured.f >= 0 && measured.f <= (float)w))
            return 0;
        x.f += alignment * measured.f;
    }
    return physical_anchor_transform(t, 32, w, h, x.f, y.f);
}
#endif
typedef struct
{
    u32 ptr, origin, enqueue, outer, menu;
#if WORLD_LABELS
    float ax, ay;
    u32 bubble;
#endif
#if OWNER_SCOPE
    OwnerTransform owner_transform;
#endif
} GlyphTag;
static GlyphTag glyph_tags[8192];
static u32 glyph_origin, glyph_enqueue, glyph_outer, glyph_menu, glyph_current_ptr;
#ifndef HOST_TEST
/* Shared, frame-latched Track B research gate; native UI remains active. */
static volatile u32 bcs_runtime;
static void bcs_glyph_capture(const u32* obj, u32 ptr, const u32* p, u32 x, u32 y);
static void bcs_glyph_observe(u32 ptr, const u32* vertices, u32 count, u32 stride, u32 primitive, u32 transform);
#endif
#if OWNER_SCOPE
static OwnerTransform glyph_owner_transform;
#endif
#if WORLD_LABELS
static float glyph_ax, glyph_ay;
static u32 glyph_bubble;
#endif
static unsigned enqueue_seen[1024 * 2], enqueue_n;
static void log_enqueue(u32 origin, u32 outer, u32 site)
{
    unsigned key = outer ? outer : origin;
    char line[160], *p = line;
    if (!trace_sample_take(enqueue_seen, 1024, 1, &key, 512, &enqueue_n, 1))
        return;
    p = put(p, line + sizeof(line) - 3, "font enqueue origin_return=");
    p = hex(p, line + sizeof(line) - 3, origin);
    p = put(p, line + sizeof(line) - 3, " outer_return=");
    p = hex(p, line + sizeof(line) - 3, outer);
    p = put(p, line + sizeof(line) - 3, " enqueue=");
    p = hex(p, line + sizeof(line) - 3, site);
    emit("ui", line, p, sizeof(line));
}
static u32 glyph_hash(u32 p)
{
    return ((p >> 2) ^ (p >> 15)) & 8191;
}
static __declspec(noinline) void __cdecl tag_glyph(const u32* stack, const u32* obj)
{
    u32 site = stack[0] - 5, origin = 0, ptr, outer = 0, off = 0;
    GlyphTag* t;
    if (site == PSU_VA_4B874E)
    {
        off = 0x13c;
        origin = stack[off / 4];
        if (origin == PSU_VA_4B7A4E)
        {
            off += 0xac;
            origin = stack[off / 4];
        }
    }
    else if (site == PSU_VA_4B8B78)
    {
        origin = stack[0xd4 / 4];
        if (origin == PSU_VA_4B7984)
            origin = stack[(0xd4 + 0xa8) / 4];
    }
    else if (site == PSU_VA_4B8D82)
        origin = stack[0x70 / 4];
    if (!obj || obj[0x58 / 4] >= 2000)
        return;
    ptr = obj[0x54 / 4];
    if (!ptr)
        return;
    if (origin < PSU_CODE_START || origin >= PSU_CODE_END)
        origin = 0;
    if (origin == PSU_TEXT_WRAPPER_INNER_RETURN && off)
    {
        outer = wrapper_origin(stack, off);
        if ((EXPERIMENT == 13 || EXPERIMENT == 5) && (outer == PSU_VA_567333 || outer == PSU_VA_56738B))
            outer = alignment_parent(outer, stack[(off + 0x9c + 0x10) / 4]);
    }
#if WORLD_DIALOGUE
    /* One verified recursive layout frame: retain only the approved
       dialogue and full-map parents; do not infer ownership by bounds. */
    if (origin == PSU_NESTED_TEXT_RETURN)
        outer = nested_wrapper_parent(stack, off, origin);
#endif
#if WORLD_LABELS
    if (origin == PSU_VA_4B7AE1 && off && stack[(off + 0x60) / 4] == PSU_VA_6485D8)
        outer = PSU_VA_6485D8;
#if WORLD_REFINEMENT
    if (origin == PSU_VA_4B7A94 && off)
    {
        u32 parent = stack[(off + PSU_CREATE_TEXT_HELPER_FRAME) / 4];
        if (parent == PSU_MOVE_TEXT_RETURN || creation_text_kind(parent))
            outer = parent;
    }
#endif
#endif
    t = &glyph_tags[glyph_hash(ptr)];
    t->ptr = ptr;
    t->origin = origin;
    t->enqueue = site;
    t->outer = outer;
    t->menu = menu_scope_active;
#if WORLD_LABELS
    t->bubble = (outer == PSU_VA_584E35 || outer == PSU_VA_584F5C) && bubble_valid;
    t->ax = bubble_x;
    t->ay = bubble_y;
#if WORLD_REFINEMENT
    if (outer == PSU_VA_587B48 && bubble_valid)
        t->bubble = 1;
    if (outer == PSU_MOVE_TEXT_RETURN && move_valid)
    {
        t->bubble = 2;
        t->ax = move_x;
        t->ay = move_y;
    }
#if WORLD_DIALOGUE
    /* TTransWindow::draw passes a by-value 64-byte font parameter block
       immediately after the first pointer argument. x/y already include
       the script's physical normalized position. Keep it as an anchor. */
    if (origin == PSU_SCRIPT_TEXT_LAYOUT_RETURN && site == PSU_VA_4B874E && off)
    {
        union
        {
            u32 u;
            float f;
        } x, y;
        x.u = stack[(off + PSU_SCRIPT_TEXT_X_ARG) / 4];
        y.u = stack[(off + PSU_SCRIPT_TEXT_Y_ARG) / 4];
        if (x.f >= 0 && x.f < 16384 && y.f >= 0 && y.f < 16384)
        {
            t->bubble = 3;
            t->ax = x.f;
            t->ay = y.f;
        }
    }
    /* Input text is queued separately from the CSD editor, including IME
       composition and mode indicators. Snapshot the same parent pivot. */
    if (creation_input_font(origin) && creation_input_anchor(&t->ax, &t->ay))
        t->bubble = 5;
    /* All four creation producers share the panel's physical parent anchor.
       Their own alignment and row spacing must scale as part of the panel. */
    if (origin == PSU_VA_4B7A94 && creation_text_kind(outer) && site == PSU_VA_4B874E && off)
    {
        if (creation_current_anchor(0, &t->ax, &t->ay))
            t->bubble = 4;
    }
#endif
#endif
#endif
#ifndef HOST_TEST
    if ((EXPERIMENT == 12 || EXPERIMENT == 13) && origin == PSU_TEXT_WRAPPER_INNER_RETURN && off)
    {
        u32 owner = 0;
        if (selectable_stack_owner(stack, off, outer, &owner) && selectable_owner(owner))
            t->menu = 2;
    }
#endif
#if OWNER_SCOPE
    t->owner_transform = owner_scope;
    if (!t->owner_transform.kind && t->menu == 1 && menu_scope_depth == 1)
        t->owner_transform = menu_owner_scope;
    if (outer == PSU_VA_557209)
        subtitle_snapshot(&t->owner_transform, stack, off, origin, outer, *(volatile u32*)PSU_SCREEN_WIDTH,
                          *(volatile u32*)PSU_SCREEN_HEIGHT);
    if (site == PSU_VA_4B874E)
        result_font_snapshot(&t->owner_transform, stack, off, origin, outer, *(volatile u32*)PSU_SCREEN_WIDTH,
                             *(volatile u32*)PSU_SCREEN_HEIGHT);
#if WORLD_LABELS
    snapshot_anchored_glyph(&t->owner_transform, t->bubble, *(volatile u32*)PSU_SCREEN_WIDTH,
                            *(volatile u32*)PSU_SCREEN_HEIGHT, t->ax, t->ay);
#endif
#endif
#ifndef HOST_TEST
    /* Reuse the verified subtitle caller frame even at native UI scale.
       All other enqueue paths invalidate the corresponding slot receipt. */
    if (bcs_runtime)
    {
        const u32* p = 0;
        u32 so = off;
        if (site == PSU_VA_4B874E && outer == PSU_VA_557209 && so)
        {
            if (origin == PSU_NESTED_TEXT_RETURN)
            {
                if (stack[(so + PSU_NESTED_TEXT_FRAME) / 4] == PSU_TEXT_WRAPPER_INNER_RETURN)
                    so += PSU_NESTED_TEXT_FRAME;
                else
                    so = 0;
            }
            else if (origin != PSU_TEXT_WRAPPER_INNER_RETURN)
                so = 0;
            if (so)
                p = stack + (so + 0x9c) / 4;
        }
        bcs_glyph_capture(obj, ptr, p, stack[3], stack[4]);
    }
#endif
    log_enqueue(origin, outer, site);
}
static __declspec(naked) void hook_glyph_queue(void)
{
    __asm {
    pushfd
    pushad
    mov ebp,esp
    sub esp,528
    and esp,-16
    fxsave [esp]
    push dword ptr [ebp+24]
    lea eax,[ebp+36]
    push eax
    call tag_glyph
    add esp,8
    fxrstor [esp]
    mov esp,ebp
    popad
    popfd
    jmp dword ptr [glyph_target]
    }
}
static __declspec(noinline) void __cdecl identify_glyph(u32 ptr)
{
    GlyphTag* t = &glyph_tags[glyph_hash(ptr)];
    glyph_origin = 0;
    glyph_enqueue = 0;
    glyph_outer = 0;
    glyph_menu = 0;
    glyph_current_ptr = 0;
#if WORLD_LABELS
    glyph_bubble = 0;
    if (t->ptr == ptr)
    {
        glyph_bubble = t->bubble;
        glyph_ax = t->ax;
        glyph_ay = t->ay;
    }
#endif
#if OWNER_SCOPE
    glyph_owner_transform.kind = 0;
    if (t->ptr == ptr)
        glyph_owner_transform = t->owner_transform;
#endif
    if (t->ptr == ptr)
    {
        glyph_current_ptr = ptr;
        glyph_origin = t->origin;
        glyph_enqueue = t->enqueue;
        glyph_outer = t->outer;
        glyph_menu = t->menu;
    }
}
