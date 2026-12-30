/* A window's layout coordinate space is inherited by all output produced
   within its verified render scope. Snapshot it at enqueue, not draw time.
   Ranking, the creator and the two verified list families use explicit owner policies. */
#if OWNER_SCOPE
static OwnerTransform owner_scope;
static int job_status_graphics;
static int detail_item_graphics;
static int owner_aux_status_transform(const Project* q, u32 w, u32 h, OwnerTransform* t)
{
    t->kind = 0;
    if (!q || !q->owner || !PSU_AUX_STATUS_UPDATE(q->vtable) ||
        q->update_site != PSU_AUX_STATUS_UPDATE(q->vtable) || q->flags || q->logical || !anchor_offset_known)
        return 0;
    return safe_area_transform(t, 30, w, h, anchor_offset_active);
}
static int aux_status_panel_delta(const Project* q, u32 site, u32 flags, u32 w, u32 h, float* dx, float* dy)
{
    OwnerTransform t;
    if (!q || flags || (q->update_site == PSU_AUX_STATUS_UPDATE_RETURN ? site != PSU_LIST_WINDOW_DRAW_SITE :
                         site != PSU_VA_5969A5) || !owner_aux_status_transform(q, w, h, &t))
        return 0;
    return owner_transform_delta(&t, w, h, dx, dy);
}
static int detail_item_delta(u32 site, u32 primitive, u32 count, u32 format, u32 w, u32 h, float* dx, float* dy)
{
    if (!detail_item_graphics || owner_scope.kind != 30 || primitive != 1 || count != 4 || format != 1 ||
        (site != PSU_VA_597F45 && site != PSU_VA_597F57 && site != PSU_VA_597F66))
        return 0;
    return owner_transform_delta(&owner_scope, w, h, dx, dy);
}
static void begin_aux_status(const u32* obj, u32 w, u32 h)
{
    Project* q;
    owner_scope.kind = 0;
    if (!obj || !PSU_AUX_STATUS_UPDATE(obj[0]) || obj[0x88 / 4] != PSU_AUX_STATUS_WRAPPER(obj[0]) ||
        !obj[0x90 / 4] || obj[0xac / 4] != 1 || (obj[0xa4 / 4] & 0x20))
        return;
    q = find_project(obj[0x90 / 4]);
    if (q && q->owner == (u32)obj && q->vtable == obj[0])
        owner_aux_status_transform(q, w, h, &owner_scope);
}
static int owner_job_transform(const Project* q, u32 w, u32 h, OwnerTransform* t)
{
    t->kind = 0;
    if (!q || !q->owner || q->vtable != PSU_JOB_STATUS_VTABLE || q->update_site != PSU_JOB_STATUS_UPDATE_RETURN ||
        q->flags || q->logical || !anchor_offset_known)
        return 0;
    return safe_area_transform(t, 30, w, h, anchor_offset_active);
}
/* The bar helper is shared by unrelated native callers. Only the verified
   synchronous Job draw owns these three solid-colour quad submissions. */
static int job_bar_delta(u32 site, u32 primitive, u32 count, u32 format, u32 w, u32 h, float* dx, float* dy)
{
    if (!job_status_graphics || owner_scope.kind != 30 || primitive != 1 || count != 4 || format != 1 ||
        (site != PSU_VA_5759E3 && site != PSU_VA_575A86 && site != PSU_VA_575B26))
        return 0;
    return owner_transform_delta(&owner_scope, w, h, dx, dy);
}
static int owner_project_transform(const Project* q, u32 w, u32 h, OwnerTransform* out)
{
    out->kind = 0;
    if (!q || !q->owner || q->vtable != PSU_RANK_OWNER_VTABLE || q->update_site != PSU_RANK_UPDATE_RETURN || q->flags ||
        !anchor_offset_known)
        return 0;
    return safe_area_transform(out, 23, w, h, anchor_offset_active);
}
/* List windows have a verified common draw method. The class is checked
   against the actual project owner recorded by the matching update. */
static int owner_list_transform(const Project* q, u32 w, u32 h, OwnerTransform* out)
{
    out->kind = 0;
    if (!q || !q->owner || !q->vtable || !menu_family(PSU_LIST_WINDOW_DRAW_SITE, q->update_site, q->flags) ||
        !anchor_offset_known)
        return 0;
    return safe_area_transform(out, 8, w, h, anchor_offset_active);
}
static int owner_list_scope(const Project* q, u32 owner, u32 vt, u32 w, u32 h, OwnerTransform* out)
{
    out->kind = 0;
    if (!q || q->owner != owner || q->vtable != vt)
        return 0;
    return owner_list_transform(q, w, h, out);
}
/* The legacy path still applies when ownership was not recovered. In a
   migrated list scope preserve specialized overrides (e.g. world text),
   and decline a stale snapshot rather than applying the new screen scale. */
/* The lobby selector constructor uses screen extent minus safe offsets,
   unlike other generic lists. Both panel and cursor use this same domain. */
static int owner_lobby_transform(const Project* q, u32 site, u32 w, u32 h, OwnerTransform* out)
{
    out->kind = 0;
    if (!q || !q->owner || q->flags || q->selectable != 2 || !anchor_offset_known)
        return 0;
    if (site == PSU_GENERIC_WINDOW_DRAW_SITE)
    {
        if (q->vtable != PSU_LOBBY_ACTION_VTABLE ||
            !(q->update_site == PSU_VA_5736B6 || q->update_site == PSU_VA_573705 || q->update_site == PSU_VA_573736 ||
              q->update_site == PSU_VA_573D1B))
            return 0;
    }
    else if (site != PSU_CURSOR_DRAW_SITE || q->update_site != PSU_CURSOR_UPDATE_RETURN)
        return 0;
    if (!safe_area_transform(out, 24, w, h, anchor_offset_active))
        return 0;
    if (psu_uniform_fit_display(w, h))
    {
        out->dx = (float)w - out->dx;
        out->dy = (float)h - out->dy;
        return 1;
    }
    out->dx = (float)w - 1280.0f - out->dx;
    out->dy = (float)h - 720.0f - out->dy;
    return 1;
}
static void begin_lobby_text(const u32* obj, u32 w, u32 h)
{
    Project* q;
    owner_scope.kind = 0;
    if (!obj || obj[0] != PSU_LOBBY_ACTION_VTABLE || obj[0x88 / 4] != PSU_LOBBY_ACTION_WRAPPER || !obj[0x90 / 4])
        return;
    q = find_project(obj[0x90 / 4]);
    if (!q || q->owner != (u32)obj)
        return;
    owner_lobby_transform(q, PSU_GENERIC_WINDOW_DRAW_SITE, w, h, &owner_scope);
}
/* Six classes already verified by the generic selectable installer checks.
   The +8 virtual method is text; +10 is panel and icon drawing. */
static const u32 selectable_text_classes[] = {PSU_VA_8B769C, PSU_VA_8B7F5C, PSU_VA_8B85F4,
                                              PSU_VA_8B8784, PSU_VA_8BBD0C, PSU_LOBBY_ACTION_VTABLE};
static u32 selectable_text_method(u32 vt)
{
    u32 i;
    for (i = 0; i < COUNT(selectable_text_classes); i++)
        if (selectable_text_classes[i] == vt)
            return (i == 0 || i == 5) ? PSU_SELECT_TEXT_LIST : PSU_SELECT_TEXT_BASE;
    return 0;
}
/* Choose the nearest pivot inside the native rectangle that keeps the
   full-scale extent on-screen. It is independent of live ScalePercent:
   all smaller positive scales remain inside the full-scale bounds or
   between those bounds and the pivot. No parent-window guess is needed. */
static float choice_fit_anchor(float origin, float size, float screen, float reference)
{
    float scale = screen / reference, overflow = origin + size * scale - screen, shift;
    if (scale <= 1.0f || overflow <= 0.0f)
        return origin;
    shift = overflow / (scale - 1.0f);
    if (shift > size)
        shift = size;
    return origin + shift;
}
static int choice_transform(const u32* obj, u32 w, u32 h, OwnerTransform* t)
{
    union
    {
        u32 u;
        float f;
    } x, y, ww, hh;
    t->kind = 0;
    if (!obj || obj[0] != PSU_VA_8B85F4 || obj[0xac / 4] != 0 || obj[0xa4 / 4] != 0x18 || obj[0x8c / 4] ||
        !obj[0x90 / 4])
        return 0;
    x.u = obj[0x38 / 4];
    y.u = obj[0x3c / 4];
    ww.u = obj[0x40 / 4];
    hh.u = obj[0x44 / 4];
    if (!(ww.f > 0 && ww.f <= 640 && hh.f > 0 && hh.f <= 480 && x.f >= 0 && x.f + ww.f <= w && y.f >= 0 &&
          y.f + hh.f <= h))
        return 0;
    /* The script supplies an already-physical origin. Preserve it if the
       enlarged rectangle fits, otherwise shift only the overflowing axis.
       Unknown CSD identities retain the historical centre policy. */
    if (obj[0x88 / 4] == PSU_SCRIPT_SELECT_CSD_VTABLE)
        return physical_anchor_transform(
            t, 28, w, h,
            choice_fit_anchor(x.f, ww.f, (float)w,
                              psu_uniform_fit_display(w, h) ? w / ui_affine_fit_scale(w, h, 100) : 1280.0f),
            choice_fit_anchor(y.f, hh.f, (float)h,
                              psu_uniform_fit_display(w, h) ? h / ui_affine_fit_scale(w, h, 100) : 720.0f));
    return physical_anchor_transform(t, 28, w, h, x.f + ww.f * .5f, y.f + hh.f * .5f);
}
static void begin_selectable_text(const u32* obj, u32 w, u32 h)
{
    Project* q;
    OwnerTransform t;
    union
    {
        u32 u;
        float f;
    } x, y;
    owner_scope.kind = 0;
    if (!obj || !selectable_text_method(obj[0]))
        return;
    if (obj[0] == PSU_LOBBY_ACTION_VTABLE)
    {
        begin_lobby_text(obj, w, h);
        return;
    }
    if (choice_transform(obj, w, h, &owner_scope))
        return;
    if (obj[0xac / 4] != 1 || (obj[0xa4 / 4] & 0x20) || !obj[0x90 / 4] || !anchor_offset_known)
        return;
    q = find_project(obj[0x90 / 4]);
    if (!q || q->owner != (u32)obj || q->vtable != obj[0] || q->flags || q->selectable != 1 ||
        !(q->update_site == PSU_VA_5736B6 || q->update_site == PSU_VA_573705 || q->update_site == PSU_VA_573736 ||
          q->update_site == PSU_VA_573D1B))
        return;
    if (!safe_area_transform(&t, 25, w, h, anchor_offset_active))
        return;
    /* Keep the established top-left domain. A generic class can also be
       centered or positioned elsewhere; class identity alone is insufficient. */
    x.u = obj[0x38 / 4];
    y.u = obj[0x3c / 4];
    {
        float rx = ui_display_native_rebase(t.dx, w, h, 1280.0f), ry = ui_display_native_rebase(t.dy, w, h, 720.0f);
        if (!(x.f >= rx - 8 && x.f <= rx + 640 && y.f >= ry - 8 && y.f <= ry + 480))
            return;
    }
    owner_scope = t;
}
/* Whole-window message domain. Never classify each glyph or CSD quad by
   its own location. Keep the established central mapping for a complete
   central window; otherwise enlarge around its own physical centre.
   The latter is a conservative placement policy pending native comparison. */
static const u32 message_classes[] = PSU_MESSAGE_CLASSES;
static u32 message_scope_project, choice_text_cursor;
/* Wide reward messages have a physical width but native-pixel text and height. */
static float wide_message_left, wide_message_width;
static int wide_message_rect(const u32* obj, u32 w, u32 h, float* x, float* y, float* width, float* height)
{
    union { u32 u; float f; } a,b,c,d;
    if (!obj || obj[0] != 0x8b7a64u || (obj[0xa4 / 4] & 0x30u) != 0x30u ||
        obj[0x8c / 4] || !obj[0x90 / 4] || !eligible(w,h))
        return 0;
    a.u=obj[0x38/4]; b.u=obj[0x3c/4]; c.u=obj[0x40/4]; d.u=obj[0x44/4];
    if (!(a.f >= 0 && b.f >= 0 && c.f > 640 && a.f+c.f <= w+8 && d.f > 0 && d.f <= 480 &&
          b.f+d.f*ui_display_axis_scale(w,h,720.0f) <= h+8))
        return 0;
    *x=a.f; *y=b.f; *width=c.f; *height=d.f;
    return 1;
}
/* Preserve the physical outer width, enlarge both native-pixel borders,
 * and redistribute the remaining centre. Works on the original XY only. */
static float wide_message_map_x(float x, float left, float width, float scale)
{
    float local=x-left, border=16.0f, enlarged=border*scale;
    if (local <= border) return left+local*scale;
    if (local >= width-border) return left+width+(local-width)*scale;
    return left+enlarged+(local-border)*(width-2*enlarged)/(width-2*border);
}
static void wide_message_map_panel(u32* dst, const u32* src, u32 count, u32 stride, u32 w, u32 h)
{
    float scale=ui_display_axis_scale(w,h,1280.0f);
    union {u32 u;float f;} x;
    if (wide_message_width <= 32*scale) return;
    for(u32 i=0;i<count;i++)
    {
        x.u=src[i*stride];x.f=wide_message_map_x(x.f,wide_message_left,wide_message_width,scale);
        dst[i*stride]=x.u;
    }
}
/* TWindowSelect's text method updates its separate TWindowCursor object.
   The scheduler may render that child after the owner's scope has ended.
   Store the exact current transform on the cursor project at update time,
   never dereference a cached parent pointer during drawing. */
static void capture_choice_cursor(Project* q, const u32* obj, u32 w, u32 h)
{
    float dx, dy;
    if (!q)
        return;
    q->choice_w = 0;
    if (!obj || !choice_text_cursor || (u32)obj != choice_text_cursor || q->owner != (u32)obj ||
        q->vtable != PSU_CURSOR_VTABLE || obj[0] != PSU_CURSOR_VTABLE || !q->project || obj[0x90 / 4] != q->project ||
        q->flags || q->update_site != PSU_CURSOR_UPDATE_RETURN)
        return;
    if (owner_scope.kind != 28 || !owner_transform_delta(&owner_scope, w, h, &dx, &dy))
        return;
    q->choice_w = w;
    q->choice_h = h;
    q->choice_dx = dx;
    q->choice_dy = dy;
}
static int choice_cursor_delta(const Project* q, u32 site, u32 flags, u32 w, u32 h, float* dx, float* dy)
{
    if (!q || site != PSU_CURSOR_DRAW_SITE || flags || q->flags || !q->owner || q->vtable != PSU_CURSOR_VTABLE ||
        q->update_site != PSU_CURSOR_UPDATE_RETURN || !q->choice_w || q->choice_w != w || q->choice_h != h)
        return 0;
    *dx = q->choice_dx;
    *dy = q->choice_dy;
    return 28;
}
static int message_class(u32 vt)
{
    u32 i;
    for (i = 0; i < COUNT(message_classes); i++)
        if (vt == message_classes[i])
            return 1;
    return 0;
}
static int message_anchor(const u32* obj, u32 w, u32 h, float* ax, float* ay)
{
    union
    {
        u32 u;
        float f;
    } x, y, ww, hh;
    if (!obj || !message_class(obj[0]) || obj[0x8c / 4] || !obj[0x90 / 4])
        return 0;
    {float width,height;
     if (wide_message_rect(obj,w,h,ax,ay,&width,&height)) { *ax += width; return 5; }}
    x.u = obj[0x38 / 4];
    y.u = obj[0x3c / 4];
    ww.u = obj[0x40 / 4];
    hh.u = obj[0x44 / 4];
    if (!(ww.f > 0 && ww.f <= 640 && hh.f > 0 && hh.f <= 480 && x.f >= -(float)w && y.f >= -(float)h &&
          x.f + ww.f < 2.0f * w && y.f + hh.f < 2.0f * h))
        return 0;
    if (centered_bounds(w, h, x.f, y.f, x.f + ww.f, y.f + hh.f))
    {
        *ax = (float)w * .5f;
        *ay = (float)h * .5f;
        return 3;
    }
    *ax = x.f + ww.f * .5f;
    *ay = y.f + hh.f * .5f;
    return 4;
}
static int message_transform(const u32* obj, u32 w, u32 h, OwnerTransform* t)
{
    float ax, ay, dx, dy;
    int mode;
    t->kind = 0;
    if (obj && obj[0] == PSU_VA_8B78D4 && obj[0xac / 4] == 1 && !obj[0xa4 / 4] && !obj[0x8c / 4] && obj[0x90 / 4] &&
        anchor_offset_known)
    {
        union
        {
            u32 u;
            float f;
        } x, y, ww, hh;
        x.u = obj[0x38 / 4];
        y.u = obj[0x3c / 4];
        ww.u = obj[0x40 / 4];
        hh.u = obj[0x44 / 4];
        if (large_map_rect(w, h, anchor_offset_active, x.f, y.f, ww.f, hh.f, &dx, &dy))
            return make_owner_transform(t, 26, w, h, dx, dy);
    }
    {float width,height;
     if (wide_message_rect(obj,w,h,&ax,&ay,&width,&height))
         return physical_anchor_transform(t,33,w,h,ax,ay);}
    mode = message_anchor(obj, w, h, &ax, &ay);
    if (mode == 3)
        return center_delta(w, h, &dx, &dy) && make_owner_transform(t, 26, w, h, dx, dy);
    return mode == 4 && physical_anchor_transform(t, 26, w, h, ax, ay);
}
/* TFukidasiWindow uses a CSD cast, not the projected TFukidasiBase anchor. */
static int window_bubble_transform(OwnerTransform* t, u32 w, u32 h, float x, float y)
{
    return physical_anchor_transform(t, 26, w, h, x, y);
}
static void begin_message_scope(const u32* obj, u32 w, u32 h)
{
    owner_scope.kind = 0;
    message_scope_project = 0;
    if (message_transform(obj, w, h, &owner_scope))
    {
        message_scope_project = obj[0x90 / 4];
        if (owner_scope.kind==33)
        {
            float y,height;
            wide_message_rect(obj,w,h,&wide_message_left,&y,&wide_message_width,&height);
        }
    }
}
/* Common-family fixed-size windows: use the native owner rectangle, never
 * individual glyph bounds. Use the native signed safe-area anchor enum,
 * then move the pivot only as far as required to fit a fully visible window. */
static const ExtraWindowClass* extra_window_class(u32 vt)
{
    for (u32 i=0;i<COUNT(extra_window_classes);i++)
        if(extra_window_classes[i].vt==vt) return &extra_window_classes[i];
    return 0;
}
static float extra_window_pivot(float x,float extent,float screen,float scale,float fraction)
{
    float pivot=x+extent*fraction;
    if (scale>1 && x>=0 && x+extent<=screen && extent*scale<=screen)
    {
        float lo=((x+extent)*scale-screen)/(scale-1), hi=x*scale/(scale-1);
        if(pivot<lo) pivot=lo;
        if(pivot>hi) pivot=hi;
    }
    return pivot;
}
static int extra_window_transform(const u32* obj,u32 w,u32 h,OwnerTransform* t)
{
    const ExtraWindowClass* c;
    Project* q;
    union {u32 u;float f;} x,y,ww,hh;
    float fx,fy;
    u32 anchor;
    t->kind=0;
    if(!obj || !(c=extra_window_class(obj[0])) || obj[0x88/4]!=c->wrapper || obj[0x8c/4] ||
       !obj[0x90/4] || !eligible(w,h)) return 0;
    q=find_project(obj[0x90/4]);
    if(!q || q->flags || q->logical || (q->owner && q->owner!=(u32)obj) ||
       (q->vtable && q->vtable!=obj[0])) return 0;
    x.u=obj[0x38/4];y.u=obj[0x3c/4];ww.u=obj[0x40/4];hh.u=obj[0x44/4];
    if(!(ww.f>0 && ww.f<=640 && hh.f>0 && hh.f<=480 && x.f>=0 && y.f>=0 &&
         x.f+ww.f<=w+8 && y.f+hh.f<=h+8)) return 0;
    anchor=obj[0xac/4];
    if(anchor>4) return 0;
    if(!anchor || (obj[0xa4/4]&0x20)) fx=fy=.5f;
    else {fx=(anchor==2||anchor==4)?1.0f:0.0f; fy=(anchor==3||anchor==4)?1.0f:0.0f;}
    return physical_anchor_transform(t,34,w,h,
        extra_window_pivot(x.f,ww.f,(float)w,ui_display_axis_scale(w,h,1280.0f),fx),
        extra_window_pivot(y.f,hh.f,(float)h,ui_display_axis_scale(w,h,720.0f),fy));
}
/* The traversal supplies the current window, not a guessed text producer. */
static const TaskWindowClass* task_window_class(u32 vt)
{
    for (u32 i=0;i<COUNT(task_window_classes);i++)
        if(task_window_classes[i].vt==vt) return &task_window_classes[i];
    return 0;
}
static u32 task_scope_vt;
static int task_window_transform(const TaskWindowClass* c,const u32* obj,u32 w,u32 h,
                                 float cast_x,float cast_y,OwnerTransform* t)
{
    union {u32 u;float f;} x,y;
    t->kind=0;
    if(!c || !obj || obj[0]!=c->vt || !eligible(w,h)) return 0;
    if(c->anchor==0xa8) {x.f=cast_x;y.f=cast_y;}
    else if(!c->anchor) {x.f=w*.5f;y.f=h*.5f;}
    else {x.u=obj[c->anchor/4];y.u=obj[c->anchor/4+1];}
    if(!(x.f>=-(float)w && x.f<=2.0f*w && y.f>=-(float)h && y.f<=2.0f*h)) return 0;
    return physical_anchor_transform(t,35,w,h,x.f,y.f);
}
static int task_project_matches(u32 vt,u32 project,u32 root,u32 flags,u32 logical)
{
    const TaskWindowClass* c=task_window_class(vt);
    if(!c || !project || flags || logical) return 0;
    if(c->project) return project==message_scope_project;
    return root && (root==c->root_a || root==c->root_b);
}
static int task_raw_matches(u32 vt,u32 site)
{
    return (vt==0x8b9f14u && (site==0x58ef2du || site==0x58f04fu || site==0x58f171u)) ||
           (vt==0x8bc36cu && site==0x5a6147u);
}
static int line_class(u32 vt)
{
    return vt==PSU_LINE_VTABLE || vt==0x8b6adcu || vt==0x8b6bbcu || vt==0x8b6c9cu;
}
/* For ordinary selectable windows preserve the existing bounded mapping and
   specialized policies, while allowing additional text producers in that scope. */
static int resolve_selectable_glyph(const OwnerTransform* t, int legacy, u32 w, u32 h, float minx, float miny,
                                    float maxx, float maxy, float* dx, float* dy)
{
    float tx, ty;
    if (t->kind != 25 || (legacy && legacy != 8))
        return legacy;
    if (!owner_transform_delta(t, w, h, &tx, &ty))
        return 0;
    {
        float rx = ui_display_native_rebase(tx, w, h, 1280.0f), ry = ui_display_native_rebase(ty, w, h, 720.0f);
        if (!(minx >= rx - 8 && miny >= ry - 8 && maxx <= rx + 640 && maxy <= ry + 480))
            return legacy;
    }
    *dx = tx;
    *dy = ty;
    return 25;
}
/* Legacy physical-anchor producers now use the same deferred owner
   snapshot as scoped windows. Scripted text retains its special bounds gate. */
static int snapshot_anchored_glyph(OwnerTransform* t, u32 bubble, u32 w, u32 h, float x, float y)
{
    u32 kind = bubble == 1 ? 11 : bubble == 2 ? 15 : bubble == 4 ? 19 : bubble == 5 ? 21 : 0;
    if (!kind || t->kind)
        return 0;
    return physical_anchor_transform(t, kind, w, h, x, y);
}
static int resolve_owner_glyph(const OwnerTransform* t, int legacy, u32 w, u32 h, float* dx, float* dy)
{
    if (t->kind == 35 || t->kind == 34 || t->kind == 33 || t->kind == 32 || t->kind == 31 || t->kind == 30 || t->kind == 28 || t->kind == 27 || t->kind == 26 || t->kind == 24 ||
        t->kind == 23 || t->kind == 19 || t->kind == 11 || t->kind == 15 || t->kind == 21 ||
        (t->kind == 8 && legacy == 8))
        return owner_transform_delta(t, w, h, dx, dy);
    return legacy;
}
/* Item/equipment/ability/main-menu status text is a separate virtual pass from the scoped panel
   and icon draw. Reuse the verified list project transform, but tag this
   whole text pass (including nested and tail-called layout helpers). */
/* Both compare sinks consume the same project receipt as captured at update.
   Parent attachment uses the existing status-window safe-area mapping. */
static int owner_compare_transform(const Project* q, u32 w, u32 h, OwnerTransform* t)
{
    t->kind = 0;
    if (!q || !q->owner || q->vtable != PSU_COMPARE_VTABLE || q->update_site != PSU_COMPARE_UPDATE_RETURN ||
        q->flags || q->logical || !anchor_offset_known)
        return 0;
    return safe_area_transform(t, 30, w, h, anchor_offset_active);
}
static void begin_compare_text(const u32* obj, u32 w, u32 h)
{
    Project* q;
    owner_scope.kind = 0;
    if (!obj || obj[0] != PSU_COMPARE_VTABLE || obj[0x88 / 4] != PSU_COMPARE_WRAPPER_VTABLE || !obj[0x90 / 4])
        return;
    q = find_project(obj[0x90 / 4]);
    if (q && q->owner == (u32)obj)
        owner_compare_transform(q, w, h, &owner_scope);
}
static void begin_status_text(const u32* obj, u32 w, u32 h)
{
    Project* q;
    owner_scope.kind = 0;
    if (obj && PSU_AUX_STATUS_UPDATE(obj[0]))
    {
        begin_aux_status(obj, w, h);
        return;
    }
    if (obj && obj[0] == PSU_JOB_STATUS_VTABLE)
    {
        if (obj[0x88 / 4] != PSU_JOB_STATUS_WRAPPER || !obj[0x90 / 4])
            return;
        q = find_project(obj[0x90 / 4]);
        if (q && q->owner == (u32)obj)
            owner_job_transform(q, w, h, &owner_scope);
        return;
    }
    if (!obj || (obj[0] != PSU_ITEM_STATUS_VTABLE && obj[0] != PSU_EQUIP_STATUS_VTABLE &&
                 obj[0] != PSU_ABILITY_STATUS_VTABLE && obj[0] != PSU_MAIN_RIGHT_STATUS_VTABLE) || !obj[0x90 / 4])
        return;
    q = find_project(obj[0x90 / 4]);
    if (!q || q->update_site != PSU_VA_5B3D7C || !owner_list_scope(q, (u32)obj, obj[0], w, h, &owner_scope))
        return;
    owner_scope.kind = 30;
}
static void begin_owner_text(const u32* obj, u32 w, u32 h)
{
    Project* q;
    owner_scope.kind = 0;
    if (!obj || obj[0] != PSU_RANK_OWNER_VTABLE || obj[0x88 / 4] != PSU_RANK_WRAPPER_VTABLE || obj[0x8c / 4] ||
        obj[0xac / 4] != 1 || (obj[0xa4 / 4] & 0x20) || !obj[0x90 / 4])
        return;
    q = find_project(obj[0x90 / 4]);
    if (!q || q->owner != (u32)obj)
        return;
    owner_project_transform(q, w, h, &owner_scope);
}
/* TLineWindow uses a display-relative X position and an already physical
   screen width; its fixed 18px text and vertical bar offsets are local.
   Share the horizontal window centre and its vertical layout origin. */
static void begin_line_scope(const u32* obj, u32 w, u32 h)
{
    union
    {
        u32 u;
        float f;
    } x, y, width;
    owner_scope.kind = 0;
    if (!obj || !line_class(obj[0]))
        return;
    x.u = obj[0x38 / 4];
    y.u = obj[0x3c / 4];
    width.u = obj[0x40 / 4];
    if (!(width.f > 0 && width.f <= w + 1 && x.f >= -(float)w && x.f + width.f <= 2.0f * w && y.f >= 0 && y.f <= h))
        return;
    physical_anchor_transform(&owner_scope, 27, w, h, x.f + width.f * .5f, y.f);
}
/* One creator scope covers all direct and nested label producers. The
   existing captured parent pivot also feeds CSD geometry. */
static int owner_creation_transform(u32 project, u32 kind, u32 w, u32 h, OwnerTransform* out)
{
    float ax, ay;
    out->kind = 0;
    return creation_current_anchor(project, &ax, &ay) && physical_anchor_transform(out, kind, w, h, ax, ay);
}
static void begin_creator_text(const u32* obj, u32 w, u32 h)
{
    owner_scope.kind = 0;
    if (!obj || (u32)obj != creation_owner || obj[0] != PSU_CREATE_OWNER_VTABLE || !obj[PSU_CREATE_PROJECT_OFFSET / 4])
        return;
    owner_creation_transform(obj[PSU_CREATE_PROJECT_OFFSET / 4], 19, w, h, &owner_scope);
}
#if ICON_QUEUE_SCOPE
typedef struct
{
    OwnerTransform t;
    u32 queue, buffer, start, epoch, status_variant;
} IconBatch;
#ifndef HOST_TEST
static void begin_live_icon_batch(IconBatch* b);
static void end_live_icon_batch(const IconBatch* b);
#endif
#endif
#ifndef HOST_TEST
#if ICON_QUEUE_SCOPE
static u32 call_line_pass(const u32* obj, u32 edx, u32 target, int graphics)
{
    OwnerTransform prev = owner_scope;
    IconBatch batch;
    u32 result;
    begin_line_scope(obj, *(volatile u32*)PSU_SCREEN_WIDTH, *(volatile u32*)PSU_SCREEN_HEIGHT);
    if (graphics)
        begin_live_icon_batch(&batch);
    result = ((u32(__fastcall*)(const u32*, u32))target)(obj, edx);
    if (graphics)
        end_live_icon_batch(&batch);
    owner_scope = prev;
    return result;
}
static u32 __fastcall hook_line_text(const u32* obj, u32 edx)
{
    return call_line_pass(obj, edx, PSU_LINE_TEXT, 0);
}
static u32 __fastcall hook_line_draw(const u32* obj, u32 edx)
{
    return call_line_pass(obj, edx, PSU_LINE_DRAW, 1);
}
#endif
/* Generic selectable draw: ECX owner, no stack args, ordinary RET. */
static u32 __fastcall hook_lobby_graphics(const u32* obj, u32 edx)
{
    OwnerTransform prev = owner_scope;
    u32 result;
#if ICON_QUEUE_SCOPE
    IconBatch batch;
#endif
    begin_lobby_text(obj, *(volatile u32*)PSU_SCREEN_WIDTH, *(volatile u32*)PSU_SCREEN_HEIGHT);
#if ICON_QUEUE_SCOPE
    begin_live_icon_batch(&batch);
#endif
    result = ((u32(__fastcall*)(const u32*, u32))PSU_LOBBY_ACTION_DRAW_METHOD)(obj, edx);
#if ICON_QUEUE_SCOPE
    end_live_icon_batch(&batch);
#endif
    owner_scope = prev;
    return result;
}
/* Scope the actual text pass (including the list extension and its nested
   base call), independent of the graphics pass order. Both methods RET. */
static u32 call_selectable_text(const u32* obj, u32 edx, u32 target)
{
    OwnerTransform prev = owner_scope;
    u32 cursor = choice_text_cursor, result;
    begin_selectable_text(obj, *(volatile u32*)PSU_SCREEN_WIDTH, *(volatile u32*)PSU_SCREEN_HEIGHT);
    choice_text_cursor = owner_scope.kind == 28 ? obj[0xf0 / 4] : 0;
    result = ((u32(__fastcall*)(const u32*, u32))target)(obj, edx);
    choice_text_cursor = cursor;
    owner_scope = prev;
    return result;
}
/* Forward to the verified original method even if the live object fails
   classification; never derive the callable address from mutable state. */
static u32 __fastcall hook_selectable_base_text(const u32* obj, u32 edx)
{
    return call_selectable_text(obj, edx, PSU_SELECT_TEXT_BASE);
}
static u32 __fastcall hook_selectable_list_text(const u32* obj, u32 edx)
{
    return call_selectable_text(obj, edx, PSU_SELECT_TEXT_LIST);
}
static u32 __fastcall hook_choice_graphics(const u32* obj, u32 edx)
{
    OwnerTransform prev = owner_scope;
    u32 old = message_scope_project, result;
    message_scope_project = 0;
    owner_scope.kind = 0;
    if (choice_transform(obj, *(volatile u32*)PSU_SCREEN_WIDTH, *(volatile u32*)PSU_SCREEN_HEIGHT, &owner_scope))
        message_scope_project = obj[0x90 / 4];
    result = ((u32(__fastcall*)(const u32*, u32))PSU_LOBBY_ACTION_DRAW_METHOD)(obj, edx);
    owner_scope = prev;
    message_scope_project = old;
    return result;
}
/* Native +154 text methods use ECX=this, no stack arguments, RET.
   Dispatch through the original fixed address even if classification fails. */
static u32 call_status_text(const u32* obj, u32 edx, u32 target)
{
    OwnerTransform prev = owner_scope;
    u32 result;
    begin_status_text(obj, *(volatile u32*)PSU_SCREEN_WIDTH, *(volatile u32*)PSU_SCREEN_HEIGHT);
    result = ((u32(__fastcall*)(const u32*, u32))target)(obj, edx);
    owner_scope = prev;
    return result;
}
static u32 __fastcall hook_compare_text(const u32* obj, u32 edx)
{
    OwnerTransform prev = owner_scope;
    u32 result;
    begin_compare_text(obj, *(volatile u32*)PSU_SCREEN_WIDTH, *(volatile u32*)PSU_SCREEN_HEIGHT);
    result = ((u32(__fastcall*)(const u32*, u32))PSU_COMPARE_TEXT_METHOD)(obj, edx);
    owner_scope = prev;
    return result;
}
static __declspec(noinline) u32 __fastcall status_text_scoped(const u32* obj, u32 edx)
{
    return call_status_text(obj, edx, ((const u32*)obj[0])[0x154 / 4]);
}
static __declspec(naked) void hook_status_text_dispatch(void)
{
    __asm {
    pushfd
    cmp eax, PSU_AUX_PCARD_VTABLE
    je scoped
    cmp eax, PSU_AUX_SHOP_VTABLE
    je scoped
    cmp eax, PSU_AUX_TERMINAL_VTABLE
    je scoped
    cmp eax, PSU_JOB_STATUS_VTABLE
    je scoped
    cmp eax, PSU_ITEM_STATUS_VTABLE
    je scoped
    cmp eax, PSU_EQUIP_STATUS_VTABLE
    je scoped
    cmp eax, PSU_ABILITY_STATUS_VTABLE
    je scoped
    cmp eax, PSU_MAIN_RIGHT_STATUS_VTABLE
    je scoped
    popfd
    jmp dword ptr [eax+0x154]
    scoped:
    popfd
    jmp status_text_scoped
    }
}
static u32 __fastcall hook_aux_detail_text(const u32* obj, u32 edx)
{
    return call_status_text(obj, edx, PSU_AUX_DETAIL_TEXT);
}
#if ICON_QUEUE_SCOPE
/* Native +158 graphics methods append their own low-atlas stars after
   the common CSD panel draw. Share the existing status text policy. */
static u32 call_status_draw(const u32* obj, u32 edx, u32 target)
{
    OwnerTransform prev = owner_scope;
    IconBatch batch;
    u32 result;
    begin_status_text(obj, *(volatile u32*)PSU_SCREEN_WIDTH, *(volatile u32*)PSU_SCREEN_HEIGHT);
    begin_live_icon_batch(&batch);
    batch.status_variant = target == PSU_ABILITY_STATUS_DRAW && obj && obj[0] == PSU_ABILITY_STATUS_VTABLE ? 1 :
                           target == PSU_JOB_STATUS_DRAW && obj && obj[0] == PSU_JOB_STATUS_VTABLE ? 2 :
                           target == PSU_AUX_DETAIL_DRAW && obj && obj[0] == PSU_AUX_PRODUCT_VTABLE ? 3 :
                           target == PSU_AUX_SHOP_DRAW && obj && obj[0] == PSU_AUX_SHOP_VTABLE ? 4 : 0;
    {
        int previous_job = job_status_graphics, previous_item = detail_item_graphics;
        job_status_graphics = batch.status_variant == 2 && owner_scope.kind == 30;
        detail_item_graphics = target == PSU_AUX_DETAIL_DRAW && obj && obj[0] == PSU_AUX_ITEM_VTABLE &&
                               owner_scope.kind == 30;
        result = ((u32(__fastcall*)(const u32*, u32))target)(obj, edx);
        job_status_graphics = previous_job;
        detail_item_graphics = previous_item;
    }
    end_live_icon_batch(&batch);
    owner_scope = prev;
    return result;
}
static __declspec(noinline) u32 __fastcall status_draw_scoped(const u32* obj, u32 edx)
{
    return call_status_draw(obj, edx, ((const u32*)obj[0])[0x158 / 4]);
}
static __declspec(naked) void hook_status_draw_dispatch(void)
{
    __asm {
    pushfd
    cmp edx, PSU_AUX_SHOP_VTABLE
    je scoped
    cmp edx, PSU_JOB_STATUS_VTABLE
    je scoped
    cmp edx, PSU_ITEM_STATUS_VTABLE
    je scoped
    cmp edx, PSU_EQUIP_STATUS_VTABLE
    je scoped
    cmp edx, PSU_ABILITY_STATUS_VTABLE
    je scoped
    cmp edx, PSU_MAIN_RIGHT_STATUS_VTABLE
    je scoped
    popfd
    jmp dword ptr [edx+0x158]
    scoped:
    popfd
    jmp status_draw_scoped
    }
}
static u32 __fastcall hook_aux_detail_draw(const u32* obj, u32 edx)
{
    return call_status_draw(obj, edx, PSU_AUX_DETAIL_DRAW);
}
#endif
/* Original pass targets are fixed in the profile, not read through patched
 * vtable slots. Scope is synchronous; glyph enqueue copies it by value. */
/* Intercept the original traversal's virtual dispatch without changing its
 * ordering, visibility tests, child recursion or update policy. Non-window
 * tasks and already specialized windows take the exact native dispatch. */
static int __cdecl task_text_admitted(const u32* obj)
{
    const TaskWindowClass* c=task_window_class(obj[0]);
    return c && c->text!=0x5e9310u && c->vt!=0x8bc36cu && c->vt!=0x8bff0cu &&
           ((const u32*)c->vt)[2]==c->text;
}
static int __cdecl task_draw_admitted(const u32* obj)
{
    const TaskWindowClass* c=task_window_class(obj[0]);
    return c && c->draw!=0x5e9310u && ((const u32*)c->vt)[4]==c->draw;
}
static u32 call_task_window_pass(const u32* obj,u32 edx,int draw)
{
    const TaskWindowClass* c=task_window_class(obj[0]);
    OwnerTransform old=owner_scope;
    u32 old_project=message_scope_project,old_vt=task_scope_vt,result;
    u32 w=*(volatile u32*)PSU_SCREEN_WIDTH,h=*(volatile u32*)PSU_SCREEN_HEIGHT;
    float xy[2]={-1.0e20f,-1.0e20f};
#if ICON_QUEUE_SCOPE
    IconBatch batch;
#endif
    owner_scope.kind=0;message_scope_project=0;task_scope_vt=0;
    if(c->anchor==0xa8 && obj[0x88/4]==0x8b9a4cu && obj[0xa8/4])
    {
        const u32* ref=(const u32*)obj[0xa8/4];
        if(ref[1]) ((void*(__thiscall*)(void*,float*))0x785690u)((void*)ref[1],xy);
    }
    if(task_window_transform(c,obj,w,h,xy[0],xy[1],&owner_scope))
    {
        task_scope_vt=c->vt;
        if(c->project) message_scope_project=obj[c->project/4];
    }
#if ICON_QUEUE_SCOPE
    begin_live_icon_batch(&batch);
#endif
    result=((u32(__fastcall*)(const u32*,u32))(draw?c->draw:c->text))(obj,edx);
#if ICON_QUEUE_SCOPE
    end_live_icon_batch(&batch);
#endif
    task_scope_vt=old_vt;message_scope_project=old_project;owner_scope=old;
    return result;
}
static u32 __fastcall task_text_pass(const u32* obj,u32 edx)
{ return call_task_window_pass(obj,edx,0); }
static u32 __fastcall task_draw_pass(const u32* obj,u32 edx)
{ return call_task_window_pass(obj,edx,1); }
static __declspec(naked) void task_draw_dispatch(void)
{
    __asm {
    pushfd
    pushad
    push ecx
    call task_draw_admitted
    add esp,4
    test eax,eax
    jz native_draw
    popad
    popfd
    jmp task_draw_pass
native_draw:
    popad
    popfd
    jmp dword ptr [edx+10h]
    }
}
static __declspec(naked) void hook_task_text(void)
{
    __asm {
    mov eax,[esi]
    mov ecx,esi
    pushfd
    pushad
    push ecx
    call task_text_admitted
    add esp,4
    test eax,eax
    jz native_text
    popad
    popfd
    jmp task_text_pass
native_text:
    popad
    popfd
    jmp dword ptr [eax+8]
    }
}
static __declspec(naked) void hook_task_draw(void)
{
    __asm { mov edx,[esi] }
    __asm { mov ecx,esi }
    __asm { jmp task_draw_dispatch }
}
static __declspec(naked) void hook_task_draw_tail(void)
{
    __asm { mov edx,[esi] }
    __asm { mov ecx,esi }
    __asm { pop esi }
    __asm { jmp task_draw_dispatch }
}
static u32 call_extra_window_pass(const u32* obj,u32 edx,int draw)
{
    const ExtraWindowClass* c=extra_window_class(obj[0]);
    OwnerTransform previous=owner_scope;
    u32 old=message_scope_project,result,target=draw?c->draw:c->text;
#if ICON_QUEUE_SCOPE
    IconBatch batch;
#endif
    owner_scope.kind=0; message_scope_project=0;
    if(extra_window_transform(obj,*(volatile u32*)PSU_SCREEN_WIDTH,*(volatile u32*)PSU_SCREEN_HEIGHT,&owner_scope))
        message_scope_project=obj[0x90/4];
#if ICON_QUEUE_SCOPE
    begin_live_icon_batch(&batch);
#endif
    result=((u32(__fastcall*)(const u32*,u32))target)(obj,edx);
#if ICON_QUEUE_SCOPE
    end_live_icon_batch(&batch);
#endif
    owner_scope=previous;message_scope_project=old;
    return result;
}
static u32 __fastcall hook_extra_window_text(const u32* obj,u32 edx)
{ return call_extra_window_pass(obj,edx,0); }
static u32 __fastcall hook_extra_window_draw(const u32* obj,u32 edx)
{ return call_extra_window_pass(obj,edx,1); }
/* Both message passes have the same owner layout and no stack arguments. */
static u32 call_message_pass(const u32* obj, u32 edx, u32 target)
{
    OwnerTransform prev = owner_scope;
    u32 old_project = message_scope_project, result;
    float old_left=wide_message_left, old_width=wide_message_width;
    u32 w=*(volatile u32*)PSU_SCREEN_WIDTH,h=*(volatile u32*)PSU_SCREEN_HEIGHT;
    begin_message_scope(obj,w,h);
    /* Native message layout uses +40 as its clipping/wrapping extent.
     * Limit that extent in the source domain, restoring before panel draw. */
    if(owner_scope.kind==33 && target==PSU_MESSAGE_TEXT_METHOD)
    {
        union {u32 u;float f;} width;
        u32 saved=obj[0x40/4];
        width.f=wide_message_width/ui_display_axis_scale(w,h,1280.0f);
        ((u32*)obj)[0x40/4]=width.u;
        result=((u32(__fastcall*)(const u32*,u32))target)(obj,edx);
        ((u32*)obj)[0x40/4]=saved;
    }
    else result = ((u32(__fastcall*)(const u32*, u32))target)(obj, edx);
    owner_scope = prev;
    message_scope_project = old_project;
    wide_message_left=old_left;wide_message_width=old_width;
    return result;
}
static u32 __fastcall hook_message_text(const u32* obj, u32 edx)
{
    return call_message_pass(obj, edx, PSU_MESSAGE_TEXT_METHOD);
}
static u32 __fastcall hook_message_draw(const u32* obj, u32 edx)
{
    return call_message_pass(obj, edx, PSU_MESSAGE_DRAW_METHOD);
}
/* Both Window bubble passes query the same native cast position. Borrow
   its pointer only within the synchronous pass; preserve the outer scope. */
static u32 call_window_bubble_pass(const u32* obj, u32 edx, u32 target)
{
    OwnerTransform prev = owner_scope;
    u32 old_project = message_scope_project, result;
    u32 w = *(volatile u32*)PSU_SCREEN_WIDTH, h = *(volatile u32*)PSU_SCREEN_HEIGHT;
    const u32* ref;
    float xy[2];
    owner_scope.kind = 0;
    message_scope_project = 0;
    if (obj && obj[0] == 0x8b981cu && obj[0x88 / 4] == 0x8b9810u && obj[0x90 / 4] &&
        !obj[0x8c / 4] && eligible(w, h) && ((obj[0x20 / 4] >> 8) & 255u) != 3 &&
        (ref = (const u32*)obj[0xa8 / 4]) && ref[1])
    {
        ((void*(__thiscall*)(void*, float*))0x785690u)((void*)ref[1], xy);
        if (window_bubble_transform(&owner_scope, w, h, xy[0], xy[1]))
            message_scope_project = obj[0x90 / 4];
    }
    result = ((u32(__fastcall*)(const u32*, u32))target)(obj, edx);
    owner_scope = prev;
    message_scope_project = old_project;
    return result;
}
static u32 __fastcall hook_window_bubble_text(const u32* obj, u32 edx)
{
    return call_window_bubble_pass(obj, edx, 0x58a2b0u);
}
static u32 __fastcall hook_window_bubble_draw(const u32* obj, u32 edx)
{
    return call_window_bubble_pass(obj, edx, 0x58a4c0u);
}
/* The original virtual method consumes ECX, has no stack arguments and
   ends in RET. Fastcall passes ECX/EDX without adding stack arguments;
   preserve the original EAX return, and restore scope on normal return. */
static u32 __fastcall hook_creator_text(const u32* obj, u32 edx)
{
    OwnerTransform prev = owner_scope;
    u32 result;
    begin_creator_text(obj, *(volatile u32*)PSU_SCREEN_WIDTH, *(volatile u32*)PSU_SCREEN_HEIGHT);
    result = ((u32(__fastcall*)(const u32*, u32))PSU_CREATE_TEXT_METHOD)(obj, edx);
    owner_scope = prev;
    return result;
}
/* The original takes exactly one stack argument and returns with RET 4.
   Its caller immediately returns, and no volatile register result is used.
   Save and restore the context even for nested calls. */
static void __stdcall hook_rank_text(const u32* obj)
{
    OwnerTransform prev = owner_scope;
    begin_owner_text(obj, *(volatile u32*)PSU_SCREEN_WIDTH, *(volatile u32*)PSU_SCREEN_HEIGHT);
    ((void(__stdcall*)(const u32*))PSU_RANK_TEXT_METHOD)(obj);
    owner_scope = prev;
}
#endif
#endif
