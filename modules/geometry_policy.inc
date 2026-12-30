/* 493bfa is the common update followed by the 493c18..493cec anchor
   routine. For this path, the actual translation delta is (screen-base)
   minus the safe offset on right/bottom, plus it on left/top.
   Rebase to the original 1280x720 anchor before multiplying geometry. */
static int anchor_delta(u32 flags, u32 site, u32 w, u32 h, float* dx, float* dy)
{
    int right = 0, bottom = 0;
    if (site != PSU_VA_493BFA || !anchor_offset_known)
        return 0;
    if (flags & 0x00100000)
    {
        right = 1;
        bottom = 1;
    }
    else if (flags & 0x00800000)
    {
        bottom = 1;
    }
    else if (flags & 0x10000000)
    {
        right = 1;
    }
    else if (!(flags & 0x80000000))
        return 0;
    if (psu_uniform_fit_display(w, h))
    {
        *dx = (float)w * (right ? (anchor_offset_active ? .925f : 1.0f) : (anchor_offset_active ? .075f : 0.0f));
        *dy = (float)h * (bottom ? (anchor_offset_active ? .925f : 1.0f) : (anchor_offset_active ? .075f : 0.0f));
        return 1;
    }
    {
        float wx = (float)(w - 1280), hy = (float)(h - 720);
        float ox = anchor_offset_active ? wx * 0.075f : 0.0f, oy = anchor_offset_active ? hy * 0.075f : 0.0f;
        *dx = right ? wx - ox : ox;
        *dy = bottom ? hy - oy : oy;
    }
    return 1;
}
/* Reference-derived mapping classes. Scope by draw and update identity, not
   by UI flag alone. Native trace proves same-size quads with these anchor deltas.
   Do not apply to full-screen, world-projected, or unclassified geometry. */
static int reference_delta(u32 site, u32 update, u32 flags, u32 w, u32 h, int offset_active, float* dx, float* dy)
{
    float wx = (float)w - 1280.0f, hy = (float)h - 720.0f;
    float ox = offset_active ? wx * 0.075f : 0.0f, oy = offset_active ? hy * 0.075f : 0.0f;
    *dx = 0;
    *dy = 0;
    if (!psu_ui_scaled_display(w, h))
        return 0;
    /* Bottom-left raw HUD family; no CSD update identity for these. */
    if (!update && !flags && (site == PSU_VA_59400E || site == PSU_VA_59407F || site == PSU_VA_5C19C5))
    {
        if (!offset_active)
            return 0;
        *dx = psu_uniform_fit_display(w, h) ? w * .075f : ox;
        *dy = psu_uniform_fit_display(w, h) ? h * .925f : hy - oy;
        return 3;
    }
    /* Bottom-right CSD windows, separately verified update/draw pairs. */
    if ((site == PSU_VA_56C5E4 && update == PSU_VA_56C464 && flags == 0x00100004) ||
        (site == PSU_VA_56F186 && update == PSU_VA_56EFDE && flags == 0x00100005) ||
        (site == PSU_VA_493707 && update == PSU_VA_56BC3E && flags == 0x00100005) ||
        (site == PSU_VA_570261 && update == PSU_VA_57019C && flags == 0x00100004) ||
        (site == PSU_VA_493707 && update == PSU_VA_5701B0 && flags == 0x00100004))
    {
        if (!offset_active)
            return 0;
        *dx = psu_uniform_fit_display(w, h) ? w * .925f : wx - ox;
        *dy = psu_uniform_fit_display(w, h) ? h * .925f : hy - oy;
        return 4;
    }
    /* Top-left CSD icon. */
    if (site == PSU_VA_590AF5 && update == PSU_VA_59083B && flags == 0x80000004)
    {
        if (!offset_active)
            return 0;
        *dx = psu_uniform_fit_display(w, h) ? w * .075f : ox;
        *dy = psu_uniform_fit_display(w, h) ? h * .075f : oy;
        return 5;
    }
    return 0;
}
/* Menu domain: both observed list families cache their origin from a CSD
   cast (785690 -> this+cc/d0). The common draw is 5aeba5. Keep the
   original safe-area layout until draw; transform all its outputs together. */
static int menu_delta(u32 w, u32 h, int active, float* dx, float* dy)
{
    if (!active || !psu_ui_scaled_display(w, h))
        return 0;
    *dx = ui_display_anchor_fraction(w, h, 1280.0f, .075f);
    *dy = ui_display_anchor_fraction(w, h, 720.0f, .075f);
    return 8;
}
static int menu_family(u32 site, u32 update, u32 flags)
{
    return site == PSU_LIST_WINDOW_DRAW_SITE && flags == 0 && (update == PSU_VA_5BBC4F || update == PSU_VA_5B3D7C);
}
/* New paths: verified CSD-position text producers, plus save list. The
   top-left mapping is restricted to the measured top-left coordinate domain. */
static int expanded_top_left(u32 w, u32 h, int active, float x, float y, float xx, float yy, float* dx, float* dy)
{
    if (!menu_delta(w, h, active, dx, dy))
        return 0;
    {
        float rx = ui_display_native_rebase(*dx, w, h, 1280.0f), ry = ui_display_native_rebase(*dy, w, h, 720.0f);
        if (x < rx - 8 || y < ry - 8 || xx > rx + 640 || yy > ry + 480)
            return 0;
    }
    return 8;
}
static int expanded_panel(u32 site, u32 update, u32 vt, u32 selectable)
{
    return (site == PSU_GENERIC_WINDOW_DRAW_SITE &&
            ((vt && selectable) || (update == PSU_VA_59C07D || update == PSU_VA_59BFAB))) ||
           (site == PSU_VA_581F65 && update == PSU_VA_581F09);
}
static int expanded_font(u32 origin, u32 outer)
{
    return origin == PSU_TEXT_WRAPPER_INNER_RETURN &&
           (outer == PSU_VA_5B1A39 || outer == PSU_VA_59C19D || outer == PSU_VA_58209E || outer == PSU_VA_5C8FE2 ||
            outer == PSU_VA_5C904B);
}
/* Startup loading panel and paired message: the original native 720p and
   4K capture show a fixed pixel extent centered at the physical midpoint. */
static int center_delta(u32 w, u32 h, float* dx, float* dy)
{
    if (!psu_ui_scaled_display(w, h))
        return 0;
    *dx = ui_display_anchor_fraction(w, h, 1280.0f, .5f);
    *dy = ui_display_anchor_fraction(w, h, 720.0f, .5f);
    return 10;
}
/* Centered window family: same mapping as the measured loading panel, across animation updates. */
static int centered_family(u32 site, u32 update, u32 vt, u32 selectable)
{
    if (site == PSU_CURSOR_DRAW_SITE && update == PSU_CURSOR_UPDATE_RETURN && selectable)
        return 1;
    return site == PSU_GENERIC_WINDOW_DRAW_SITE &&
           (update == PSU_VA_5736B6 || update == PSU_VA_573705 || update == PSU_VA_573736 || update == PSU_VA_573D1B) &&
           (vt == PSU_VA_8B7504 || vt == PSU_VA_8B78D4 || vt == PSU_VA_8B7F5C);
}
static int centered_bounds(u32 w, u32 h, float x, float y, float xx, float yy)
{
    return x > (float)w * .4f && xx < (float)w * .6f && y > (float)h * .4f && yy < (float)h * .6f;
}
/* At the shared wrapper return, the alignment helper has 8 local bytes,
   saved ESI, and the original caller return at +16. Exact verified parents only. */
static u32 alignment_parent(u32 outer, u32 parent)
{
    if (outer == PSU_VA_567333 && (parent == PSU_VA_5C9014 || parent == PSU_VA_5C908E || parent == PSU_VA_5821E1))
        return parent;
    if (outer == PSU_VA_56738B && (parent == PSU_VA_5C90F7 || parent == PSU_VA_5820E7))
        return parent;
    return outer;
}
/* A projected point must stay in physical screen coordinates. Scale only
   displacement from that point. The equivalent pre-scale rebase is A*(1-1/s). */
static int bubble_delta(u32 w, u32 h, float ax, float ay, float* dx, float* dy)
{
    if (!psu_ui_scaled_display(w, h))
        return 0;
    if (!(ax >= -(float)w && ax < 2.0f * w && ay >= -(float)h && ay < 2.0f * h))
        return 0;
    if (psu_uniform_fit_display(w, h))
    {
        *dx = ax;
        *dy = ay;
        return 11;
    }
    *dx = ax * (1.0f - 1280.0f / w);
    *dy = ay * (1.0f - 720.0f / h);
    return 11;
}
static int bubble_site(u32 site)
{
    switch (site)
    {
    case PSU_VA_58403F:
    case PSU_VA_584057:
    case PSU_VA_58406C:
    case PSU_VA_584098:
    case PSU_VA_5840B8:
    case PSU_VA_5840DF:
    case PSU_VA_584100:
    case PSU_VA_584120:
    case PSU_VA_584140:
    case PSU_VA_58416B:
    case PSU_VA_58418B:
    case PSU_VA_5841B2:
    case PSU_VA_5841D3:
    case PSU_VA_588B89:
    case PSU_VA_588BB4:
    case PSU_VA_588BD4:
    case PSU_VA_588C10:
    case PSU_VA_588C49:
    case PSU_VA_588C71:
    case PSU_VA_588C91:
    case PSU_VA_588CC2:
    case PSU_VA_588CEE:
    case PSU_VA_588D03:
    case PSU_VA_589855:
    case PSU_VA_589881:
    case PSU_VA_5898A1:
    case PSU_VA_5898C8:
    case PSU_VA_5898F1:
    case PSU_VA_58991C:
    case PSU_VA_58993C:
    case PSU_VA_589963:
    case PSU_VA_589983:
    case PSU_VA_589997:
        return 1;
    default:
        return 0;
    }
}
static int bubble_vtable(u32 vt)
{
    return vt == PSU_VA_8B91E4 || vt == PSU_VA_8B9384 || vt == PSU_VA_8B94A4 || vt == PSU_VA_8B95C4 ||
           vt == PSU_VA_8B96EC;
}
static int title_delta(u32 w, u32 h, int active, float x, float y, float xx, float yy, float* dx, float* dy)
{
    if (!menu_delta(w, h, active, dx, dy))
        return 0;
    {
        float rx = ui_display_native_rebase(*dx, w, h, 1280.0f), ry = ui_display_native_rebase(*dy, w, h, 720.0f);
        if (y < ry - 8 || yy > ry + 480 || x < (float)w - 640 - rx || xx > (float)w - rx + 8)
            return 0;
    }
    *dx = psu_uniform_fit_display(w, h) ? (float)w - *dx : (float)w - 1280 - *dx;
    return 12;
}
/* Shop title and currency use the same CSD cast position for their text.
   Map left and right safe-area coordinates independently, with explicit provenance. */
static int shop_header_delta(u32 side, u32 w, u32 h, int active, float x, float y, float xx, float yy, float* dx,
                             float* dy)
{
    if (side == 1)
        return expanded_top_left(w, h, active, x, y, xx, yy, dx, dy);
    if (side == 2)
        return title_delta(w, h, active, x, y, xx, yy, dx, dy);
    return 0;
}
static int shop_header_side(u32 site, u32 update, u32 flags)
{
    if (update != PSU_SHOP_HEADER_UPDATE_RETURN)
        return 0;
    if (site == PSU_VA_59F380 && flags == 0x80000004)
        return 1;
    if (site == PSU_VA_59EC2E && flags == 0x10000004)
        return 2;
    return 0;
}
static int shop_header_font(u32 origin, u32 outer)
{
    if (origin != PSU_TEXT_WRAPPER_INNER_RETURN)
        return 0;
    if (outer == PSU_VA_59F489)
        return 1;
    if (outer == PSU_VA_59ED4A || outer == PSU_VA_59EFEC)
        return 2;
    return 0;
}
/* Two character-edit producers use the cast position directly. Both other
   producers can pre-center text; recover their original cast locals. */
static int creation_text_kind(u32 parent)
{
    if (parent == PSU_CREATE_TEXT_RETURN_A || parent == PSU_CREATE_TEXT_RETURN_B)
        return 1;
    if (parent == PSU_CREATE_TEXT_RETURN_C || parent == PSU_CREATE_TEXT_RETURN_CENTERED)
        return 2;
    return 0;
}
/* Both constructor and regular edit updates submit through the same root
   drawing path. The project must also match the captured live owner. */
static int creation_project_matches(u32 site, u32 update, u32 flags)
{
    return site == PSU_CREATE_DRAW_SITE && (update == PSU_CREATE_UPDATE_RETURN || update == PSU_VA_493BFA) &&
           flags == 0x80000014;
}
static int creation_project_delta(u32 site, u32 update, u32 flags, u32 w, u32 h, float ax, float ay, float* dx,
                                  float* dy)
{
    if (!creation_project_matches(site, update, flags))
        return 0;
    return bubble_delta(w, h, ax, ay, dx, dy) ? 20 : 0;
}
static const u32 creation_input_returns[] = PSU_CREATE_INPUT_FONT_RETURNS;
static int creation_input_font(u32 origin)
{
    u32 i;
    for (i = 0; i < sizeof(creation_input_returns) / sizeof(creation_input_returns[0]); i++)
        if (origin == creation_input_returns[i])
            return 1;
    return 0;
}
/* Only a fixed-canvas project with a fresh matching update may consume
   a level-up anchor. Physical actor projection is never scaled itself. */
static int levelup_delta(u32 site, u32 update, u32 flags, u32 valid, u32 w, u32 h, u32 aw, u32 ah, float ax, float ay,
                         float* dx, float* dy)
{
    if (site != PSU_LEVELUP_DRAW_SITE || update != PSU_LEVELUP_UPDATE_RETURN || flags || !valid || w != aw || h != ah ||
        !(ax >= 0 && ax <= (float)w && ay >= 0 && ay <= (float)h))
        return 0;
    return bubble_delta(w, h, ax, ay, dx, dy) ? 22 : 0;
}
static int next_page_delta(u32 site, u32 update, u32 flags, u32 mode, u32 w, u32 h, float ax, float ay, float* dx,
                           float* dy)
{
    if (site != PSU_NEXT_PAGE_DRAW_SITE || update != PSU_NEXT_PAGE_UPDATE_RETURN || flags || !mode)
        return 0;
    if (mode == 3)
        return center_delta(w, h, dx, dy);
    return bubble_delta(w, h, ax, ay, dx, dy) ? 16 : 0;
}
static int bubble_anchor_current(float ax, float ay, float cx, float cy)
{
    return ax - cx >= -256 && ax - cx <= 256 && ay - cy >= -256 && ay - cy <= 256;
}
/* Use the continuous animated layout origin for world-attached bubbles
   with a valid projection; preserve the established fallback otherwise. */
#if WORLD_DIALOGUE
static int choose_dialogue_anchor(u32 w, u32 h, u32 kind, u32 flags, float px, float py, float cx, float cy, float ax,
                                  float ay, float* x, float* y)
{
    if (!(cx >= -(float)w && cx < 2.0f * w && cy >= -(float)h && cy < 2.0f * h))
        return 0;
    if (kind != 3 && !(flags & 2) && px >= 0 && px <= (float)w && py >= 0 && py <= (float)h)
    {
        /* +fc/+100 is the actual animated layout origin. Native geometry
           interpolates from the projected point to the resting origin.
           A distance threshold must not jump between those endpoints. */
        *x = cx;
        *y = cy;
        return 2;
    }
    if (!bubble_anchor_current(ax, ay, cx, cy))
    {
        ax = cx;
        ay = cy;
    }
    *x = ax;
    *y = ay;
    return 1;
}
#endif
static int mission_delta(u32 w, u32 h, int active, float x, float y, float xx, float yy, float* dx, float* dy)
{
    if (!menu_delta(w, h, active, dx, dy))
        return 0;
    if (x < (float)w * .70f || xx > (float)w || y < 0 || yy > (float)h * .5f)
        return 0;
    *dx = ui_display_anchor_fraction(w, h, 1280.0f, 591.0f / 640.0f - .075f);
    return 14;
}
static int mission_font(u32 outer)
{
    switch (outer)
    {
    case PSU_VA_5B0315:
    case PSU_VA_5B033E:
    case PSU_VA_5B8692:
    case PSU_VA_5B86BB:
    case PSU_VA_5B86E4:
    case PSU_VA_5B8793:
    case PSU_VA_5B87C8:
    case PSU_VA_5B87F1:
    case PSU_VA_5B8B7A:
        return 1;
    default:
        return 0;
    }
}
static int mission_project(u32 site, u32 update)
{
    return (site == PSU_VA_5AE875 && update == PSU_VA_5AE775) ||
           (site == PSU_LIST_WINDOW_DRAW_SITE && update == PSU_VA_5AEA8A) ||
           (site == PSU_VA_493707 && update == PSU_VA_6A9682);
}
static int move_site(u32 site)
{
    return site == PSU_MOVE_QUAD_SITE_1 || site == PSU_MOVE_QUAD_SITE_2 || site == PSU_MOVE_QUAD_SITE_3 ||
           site == PSU_MOVE_QUAD_SITE_4;
}
static float map_axis(float p, float rebase, float scale)
{
    return (p - rebase) * scale;
}
/* TQuestUnitTelop is already in the virtual 1280x720 canvas, not native
   physical coordinates. Preserve its native title centre/underline anchor
   (W/2, H*140/480) while scaling the entire animated text/line group.
   Keep the exact legacy multiplication at 100% for rendering parity. */
static float ui_submission_axis(u32 transform, float p, float d, float extent, float reference)
{
    float a;
    if (transform != 13)
        return ui_axis_map(p, d, extent, reference);
    if (ui_scale_percent == 100)
        return map_axis(p, d, extent / reference);
    a = reference == 1280.0f ? 640.0f : 210.0f;
    return (a + (p - d - a) * ui_scale_factor()) * (extent / reference);
}
/* Retain the virtual telop pivot, while other owners are physical. */
static float ui_display_submission_axis(u32 transform, float p, float d, u32 w, u32 h, float reference)
{
    if (!psu_uniform_fit_display(w, h))
        return ui_submission_axis(transform, p, d, ui_display_extent(w, h, reference), reference);
    if (transform == 13)
        return ui_affine_forward_axis(
            ui_display_virtual_axis(d, w, h, reference, reference == 1280.0f ? 640.0f : 210.0f), p);
    return ui_display_axis_map(p, d, w, h, reference);
}
/* The two admitted native vertex formats have 3 or 5 words. Map XY once,
   copy only the untouched payload, and leave the original buffer intact. */
static void ui_copy_submission(u32* dst, const u32* src, u32 count, u32 stride, u32 transform, float dx, float dy,
                               u32 w, u32 h)
{
    u32 i;
    union
    {
        u32 u;
        float f;
    } x, y;
    if (psu_uniform_fit_display(w, h))
    {
        UiAffineAxis ax = transform == 13 ? ui_display_virtual_axis(dx, w, h, 1280.0f, 640.0f)
                                          : ui_display_fit_axis(dx, w, h, 1280.0f);
        UiAffineAxis ay =
            transform == 13 ? ui_display_virtual_axis(dy, w, h, 720.0f, 210.0f) : ui_display_fit_axis(dy, w, h, 720.0f);
        for (i = 0; i < count; i++, src += stride, dst += stride)
        {
            x.u = src[0];
            y.u = src[1];
            x.f = ui_affine_forward_axis(ax, x.f);
            y.f = ui_affine_forward_axis(ay, y.f);
            dst[0] = x.u;
            dst[1] = y.u;
            dst[2] = src[2];
            if (stride == 5)
            {
                dst[3] = src[3];
                dst[4] = src[4];
            }
        }
        return;
    }
    for (i = 0; i < count; i++, src += stride, dst += stride)
    {
        x.u = src[0];
        y.u = src[1];
        x.f = ui_submission_axis(transform, x.f, dx, w, 1280.0f);
        y.f = ui_submission_axis(transform, y.f, dy, h, 720.0f);
        dst[0] = x.u;
        dst[1] = y.u;
        dst[2] = src[2];
        if (stride == 5)
        {
            dst[3] = src[3];
            dst[4] = src[4];
        }
    }
}
static const u32 menu_outer[] = {PSU_VA_5BC1D1, PSU_VA_5BC223, PSU_VA_5BC2CF, PSU_VA_5BC3AB, PSU_VA_5BC457,
                                 PSU_VA_5BC595, PSU_VA_5BC638, PSU_VA_5BC6DB, PSU_VA_5BC77E, PSU_VA_5BC821,
                                 PSU_VA_5BC8C4, PSU_VA_5BC967, PSU_VA_5BCA0A, PSU_VA_5BCAAA, PSU_VA_5BCB4D,
                                 PSU_VA_5BCBF0, PSU_VA_5B4211, PSU_VA_5B4249, PSU_VA_5B4276, PSU_VA_5B42A2,
                                 PSU_VA_5B42FC, PSU_VA_5B4348, PSU_VA_5B1829, PSU_VA_5B189A};
static const u32 menu_direct[] = {PSU_VA_5AF1E9, PSU_VA_5AF2B6, PSU_VA_5AF408, PSU_VA_5BCCFE, PSU_VA_5BCE36,
                                  PSU_VA_5BCF0E, PSU_VA_5BCFAD, PSU_VA_5BD088, PSU_VA_5BD14F, PSU_VA_5BD216,
                                  PSU_VA_5BD2DD, PSU_VA_5BD3A4, PSU_VA_5BD46B, PSU_VA_5BD532, PSU_VA_5BD608,
                                  PSU_VA_5BD70C, PSU_VA_5BD7D5};
static int menu_producer(u32 origin, u32 outer, int scoped)
{
    u32 i;
    if (scoped)
        return 1;
    if (origin == PSU_TEXT_WRAPPER_INNER_RETURN)
    {
        for (i = 0; i < COUNT(menu_outer); i++)
            if (outer == menu_outer[i])
                return 1;
    }
    else
    {
        for (i = 0; i < COUNT(menu_direct); i++)
            if (origin == menu_direct[i])
                return 1;
    }
    return 0;
}
/* One affine mapping for vertex output, deferred glyphs and icon clips.
   dx/dy store the physical pivot in fit mode, the native rebase in legacy
   mode. Resolution identifies the representation and prevents stale use. */
typedef struct
{
    u32 kind, w, h;
    float dx, dy;
} OwnerTransform;
static int make_owner_transform(OwnerTransform* t, u32 kind, u32 w, u32 h, float dx, float dy)
{
    t->kind = 0;
    if (!kind || !psu_ui_scaled_display(w, h))
        return 0;
    t->kind = kind;
    t->w = w;
    t->h = h;
    t->dx = dx;
    t->dy = dy;
    return 1;
}
static int owner_transform_delta(const OwnerTransform* t, u32 w, u32 h, float* dx, float* dy)
{
    if (!t->kind || t->w != w || t->h != h)
        return 0;
    *dx = t->dx;
    *dy = t->dy;
    return t->kind;
}
/* Forward and inverse are a matched pair for the same resolution snapshot.
   The inverse is useful for engine-side position queries and future hit
   testing, but must never be applied globally to physical world positions. */
static int owner_map_point(const OwnerTransform* t, u32 w, u32 h, float x, float y, float* ox, float* oy)
{
    float dx, dy;
    if (!owner_transform_delta(t, w, h, &dx, &dy))
        return 0;
    *ox = ui_display_axis_map(x, dx, w, h, 1280.0f);
    *oy = ui_display_axis_map(y, dy, w, h, 720.0f);
    return 1;
}
static int owner_unmap_point(const OwnerTransform* t, u32 w, u32 h, float x, float y, float* ox, float* oy)
{
    float dx, dy;
    if (!owner_transform_delta(t, w, h, &dx, &dy))
        return 0;
    *ox = ui_display_axis_inverse(x, dx, w, h, 1280.0f);
    *oy = ui_display_axis_inverse(y, dy, w, h, 720.0f);
    return 1;
}
static int physical_anchor_transform(OwnerTransform* t, u32 kind, u32 w, u32 h, float ax, float ay)
{
    float dx, dy;
    t->kind = 0;
    return bubble_delta(w, h, ax, ay, &dx, &dy) && make_owner_transform(t, kind, w, h, dx, dy);
}
static int safe_area_transform(OwnerTransform* t, u32 kind, u32 w, u32 h, int active)
{
    float dx, dy;
    t->kind = 0;
    return menu_delta(w, h, active, &dx, &dy) && make_owner_transform(t, kind, w, h, dx, dy);
}
/* Preserve the verified inventory icon ID domain, and transform positions,
   scale and clipping before the engine generates vertices. */
static int map_icon_record(u32* record, const OwnerTransform* t, u32 w, u32 h)
{
    float dx, dy, sx, sy;
    u32 i;
    union
    {
        u32 u;
        float f;
    } v;
    if (!owner_transform_delta(t, w, h, &dx, &dy))
        return 0;
    for (i = 2; i <= 9; i++)
    {
        v.u = record[i];
        if ((v.u & 0x7f800000) == 0x7f800000 || v.f > 100000.0f || v.f < -100000.0f)
            return 0;
    }
    sx = ui_display_axis_scale(w, h, 1280.0f);
    sy = ui_display_axis_scale(w, h, 720.0f);
    for (i = 2; i <= 9; i++)
    {
        v.u = record[i];
        if (i == 2 || i == 6)
            v.f = ui_display_axis_map(v.f, dx, w, h, 1280.0f);
        else if (i == 3 || i == 7)
            v.f = ui_display_axis_map(v.f, dy, w, h, 720.0f);
        else
            v.f *= i % 2 ? sy : sx;
        record[i] = v.u;
    }
    return 1;
}
static int map_owner_icon(u32* record, const OwnerTransform* t, u32 w, u32 h)
{
    if (record[0] < 1000 || record[0] >= 2000)
        return 0;
    return map_icon_record(record, t, w, h);
}
/* Job graphics uses the native high atlas for rank overlays. Keep the
   default clip sentinel intact; reject records outside that exact domain. */
static int map_job_high_icon(u32* record, const OwnerTransform* t, u32 w, u32 h)
{
    int sentinel = record[6] == 0 && record[7] == 0 && record[8] == 0x461c3c00 && record[9] == 0x461c3c00;
    if (t->kind != 30 || record[0] < 1095 || record[0] > 1099 || !map_icon_record(record, t, w, h))
        return 0;
    if (sentinel)
    {
        record[6] = record[7] = 0;
        record[8] = record[9] = 0x461c3c00;
    }
    return 1;
}
/* TRadarMapMainMenu appends exactly seven high-atlas records before its
   text pass. Match the owner's exact copied prefix, including mirrored
   map-edge arrows, and map only those records. The native object is read-only. */
static u32 map_large_icon_records(const u32* obj, u32* records, u32 start, u32 count, u32 w, u32 h, int safe)
{
    static const u32 ids[] = {1124, 1125, 1125, 1124, 1121, 1122, 1123};
    OwnerTransform t;
    u32 i, j, n, copy[7][12];
    if (!obj || obj[0] != PSU_MAP_ICON_VTABLE || !records || start >= 255 || count > 255 || count <= start ||
        !safe_area_transform(&t, 29, w, h, safe))
        return 0;
    n = count - start;
    if (n < 7 && count != 255)
        return 0;
    if (n > 7)
        n = 7;
    /* A full queue may accept only a prefix. Extra records cannot be claimed. */
    for (i = 0; i < n; i++)
    {
        const u32* src = obj + 0x48 / 4 + i * 12;
        u32* dst = records + (start + i) * 12;
        if (src[0] != ids[i])
            return 0;
        for (j = 0; j < 12; j++)
        {
            if (dst[j] != src[j])
                return 0;
            copy[i][j] = dst[j];
        }
        if (!map_owner_icon(copy[i], &t, w, h))
            return 0;
    }
    for (i = 0; i < n; i++)
        for (j = 0; j < 12; j++)
            ((volatile u32*)records)[(start + i) * 12 + j] = copy[i][j];
    return n;
}
static int map_menu_icon(u32* record, u32 w, u32 h, int active)
{
    OwnerTransform t;
    if (!safe_area_transform(&t, 8, w, h, active))
        return 0;
    return map_owner_icon(record, &t, w, h);
}

/* TRadarMapMainMenu constructs a 542x236 window at (49,69)+safe offset.
   Its native coordinates are fixed-size, not a physical-centred window.
   Require the complete rectangle, rather than classifying individual quads. */
static int large_map_rect(u32 w, u32 h, int active, float x, float y, float ww, float hh, float* dx, float* dy)
{
    float ox, oy;
    if (!menu_delta(w, h, active, dx, dy))
        return 0;
    ox = ui_display_native_rebase(*dx, w, h, 1280.0f) + 48 + 49;
    oy = ui_display_native_rebase(*dy, w, h, 720.0f) + 18 + 69;
    return ww > 541 && ww < 543 && hh > 235 && hh < 237 && x > ox - 2 && x < ox + 2 && y > oy - 2 && y < oy + 2;
}
static int large_map_font(u32 origin, u32 outer)
{
    return (origin == PSU_TEXT_WRAPPER_INNER_RETURN || origin == PSU_NESTED_TEXT_RETURN) &&
           (outer == PSU_VA_5D36A8 || outer == PSU_VA_5D3749 || outer == PSU_VA_5D37EB);
}
/* A renderer's own animation multiplier is independent of UI scale.
   Use the same factor for the native half-width anchor and glyph extent. */
static float combat_number_factor(u32 w, u32 h, float scale)
{
    if (psu_ui_scaled_display(w, h) && scale > 0 && scale <= 64)
        return ui_display_axis_scale(w, h, 720.0f);
    return 1.0f;
}
static float combat_number_scale(u32 w, u32 h, float scale)
{
    float factor = combat_number_factor(w, h, scale);
    return factor == 1.0f ? scale : scale * factor;
}
