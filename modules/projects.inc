#include "../core/trace_samples.h"
/* Project identity is ECX at draw and wrapper->project during update. */
typedef struct
{
    u32 project, flags, logical, update_site, owner, selectable, vtable, cursor;
#if WORLD_DIALOGUE
    u32 dialogue_arrow;
    float dialogue_x, dialogue_y;
    u32 levelup_valid, levelup_w, levelup_h;
    float levelup_x, levelup_y;
#endif
#if OWNER_SCOPE
    u32 choice_w, choice_h;
    float choice_dx, choice_dy;
#endif
} Project;
static Project projects[1024];
/* Stable slot indices: zero denotes an empty chain, links are index+1.
   Only insertion/retirement changes the chains; updates retain identity. */
static u32 project_count, project_free;
static u32 project_buckets[2048], project_links[COUNT(projects)];
static u32 project_bucket(u32 key)
{
    key ^= key >> 16;
    key *= 0x7feb352du;
    key ^= key >> 15;
    return key & (COUNT(project_buckets) - 1);
}
static Project* find_project(u32 key)
{
    u32 link;
    if (!key)
        return 0;
    for (link = project_buckets[project_bucket(key)]; link; link = project_links[link - 1])
        if (projects[link - 1].project == key)
            return &projects[link - 1];
    return 0;
}
static void forget_project(u32 key)
{
    u32 *link, i;
    if (!key)
        return;
    link = &project_buckets[project_bucket(key)];
    while (*link)
    {
        i = *link - 1;
        if (projects[i].project == key)
        {
            *link = project_links[i];
            /* Existing owner scans must not see a retired slot. */
            projects[i].project = projects[i].owner = projects[i].selectable = projects[i].cursor = 0;
            project_links[i] = project_free;
            project_free = i + 1;
            return;
        }
        link = &project_links[i];
    }
}
static void remember_project(u32 key, u32 flags, u32 logical, u32 site)
{
    Project* p;
    u32 i, b;
    if (!key)
        return;
    p = find_project(key);
    if (!p)
    {
        if (project_free)
        {
            i = project_free - 1;
            project_free = project_links[i];
        }
        else
        {
            if (project_count == COUNT(projects))
                return;
            i = project_count++;
        }
        p = &projects[i];
        p->project = key;
        b = project_bucket(key);
        project_links[i] = project_buckets[b];
        project_buckets[b] = i + 1;
    }
    p->flags = flags;
    p->logical = logical;
    p->update_site = site;
    p->owner = 0;
    p->selectable = 0;
    p->vtable = 0;
    p->cursor = 0;
#if WORLD_DIALOGUE
    p->dialogue_arrow = 0;
    p->levelup_valid = 0;
#endif
#if OWNER_SCOPE
    p->choice_w = 0;
#endif
}
/* Level-up projects can coexist for multiple actors. Capture the actual
   projected anchor at the cast setter; consume only at the immediately
   following matching update. Store it by project, not by last actor. */
#if WORLD_DIALOGUE
static struct
{
    u32 wrapper, project, w, h;
    float x, y;
} levelup_pending;
static u32 levelup_samples;
static int levelup_anchor_valid(u32 w, u32 h, float x, float y)
{
    return eligible(w, h) && x >= 0 && x <= (float)w && y >= 0 && y <= (float)h;
}
static void __cdecl capture_levelup_anchor(u32 wrapper, u32 cast, float x, float y)
{
    const u32* obj;
    const u32* ref;
    u32 w = *(volatile u32*)PSU_SCREEN_WIDTH, h = *(volatile u32*)PSU_SCREEN_HEIGHT;
    levelup_pending.wrapper = levelup_pending.project = 0;
    if (!wrapper || !cast || !levelup_anchor_valid(w, h, x, y))
        return;
    obj = (const u32*)(wrapper - PSU_LEVELUP_WRAPPER_OFFSET);
    if (obj[0] != PSU_LEVELUP_OWNER_VTABLE || obj[PSU_LEVELUP_WRAPPER_OFFSET / 4] != PSU_LEVELUP_WRAPPER_VTABLE ||
        obj[0x8c / 4] != 0 || !obj[0x90 / 4])
        return;
    ref = (const u32*)obj[PSU_LEVELUP_CAST_OFFSET / 4];
    if (!ref || ref[1] != cast)
        return;
    levelup_pending.wrapper = wrapper;
    levelup_pending.project = obj[0x90 / 4];
    levelup_pending.w = w;
    levelup_pending.h = h;
    levelup_pending.x = x;
    levelup_pending.y = y;
}
static void record_levelup(u32 project, u32 wrapper, u32 site, u32 flags, u32 w, u32 h)
{
    Project* q;
    if (site != PSU_LEVELUP_UPDATE_RETURN)
        return;
    q = find_project(project);
    if (q && flags == 0 && wrapper && wrapper == levelup_pending.wrapper && project == levelup_pending.project &&
        w == levelup_pending.w && h == levelup_pending.h)
    {
        q->levelup_valid = 1;
        q->levelup_w = w;
        q->levelup_h = h;
        q->levelup_x = levelup_pending.x;
        q->levelup_y = levelup_pending.y;
        if (levelup_samples < 12)
        {
            char line[180], *p = line;
            levelup_samples++;
            p = put(p, line + sizeof(line) - 3, "levelup anchor project=");
            p = hex(p, line + sizeof(line) - 3, project);
            p = put(p, line + sizeof(line) - 3, " anchor_bits=");
            p = hex(p, line + sizeof(line) - 3, floatbits(q->levelup_x));
            p = put_char(p, line + sizeof(line) - 3, ',');
            p = hex(p, line + sizeof(line) - 3, floatbits(q->levelup_y));
            emit("ui", line, p, sizeof(line));
        }
    }
    levelup_pending.wrapper = levelup_pending.project = 0;
}
static u32 levelup_anchor_target = PSU_CREATE_ANCHOR_TARGET;
static __declspec(naked) void hook_levelup_anchor(void)
{
    __asm {
    pushfd
    pushad
    mov ebp,esp
    sub esp,528
    and esp,-16
    fxsave [esp]
    push dword ptr [ebp+44] /* y */
    push dword ptr [ebp+40] /* x */
    push dword ptr [ebp+24] /* saved ECX: cast */
    push dword ptr [ebp+16] /* saved EBX: wrapper */
    call capture_levelup_anchor
    add esp,16
    fxrstor [esp]
    mov esp,ebp
    popad
    popfd
    jmp dword ptr [levelup_anchor_target]
    }
}
#endif
/* The creator's background supplies a resolution-dependent edit_pos, then
   the constructor positions the editor's oya cast there. Keep this physical
   anchor for every child, including deferred glyphs. No per-row pivot. */
static u32 creation_owner, creation_project, creation_w, creation_h;
static float creation_ax, creation_ay;
static void __cdecl capture_creation_anchor(u32 owner, float x, float y)
{
    const u32* obj = (const u32*)owner;
    u32 w = *(volatile u32*)PSU_SCREEN_WIDTH, h = *(volatile u32*)PSU_SCREEN_HEIGHT;
    creation_owner = creation_project = 0;
    if (!obj || obj[0] != PSU_CREATE_OWNER_VTABLE || obj[PSU_CREATE_WRAPPER_OFFSET / 4] != PSU_CREATE_WRAPPER_VTABLE ||
        !obj[PSU_CREATE_PROJECT_OFFSET / 4] || !eligible(w, h) || !(x >= 0 && x <= (float)w && y >= 0 && y <= (float)h))
        return;
    creation_owner = owner;
    creation_project = obj[PSU_CREATE_PROJECT_OFFSET / 4];
    creation_w = w;
    creation_h = h;
    creation_ax = x;
    creation_ay = y;
    {
        char line[200], *p = line;
        p = put(p, line + sizeof(line) - 3, "creation anchor owner=");
        p = hex(p, line + sizeof(line) - 3, owner);
        p = put(p, line + sizeof(line) - 3, " project=");
        p = hex(p, line + sizeof(line) - 3, creation_project);
        p = put(p, line + sizeof(line) - 3, " anchor_bits=");
        p = hex(p, line + sizeof(line) - 3, floatbits(x));
        p = put_char(p, line + sizeof(line) - 3, ',');
        p = hex(p, line + sizeof(line) - 3, floatbits(y));
        emit("ui", line, p, sizeof(line));
    }
}
static int creation_current_anchor(u32 project, float* x, float* y)
{
    const u32* obj = (const u32*)*(volatile u32*)PSU_CREATE_OWNER_GLOBAL;
    if (!obj || (u32)obj != creation_owner || !creation_project || (project && project != creation_project) ||
        obj[0] != PSU_CREATE_OWNER_VTABLE || obj[PSU_CREATE_WRAPPER_OFFSET / 4] != PSU_CREATE_WRAPPER_VTABLE ||
        obj[PSU_CREATE_PROJECT_OFFSET / 4] != creation_project || creation_w != *(volatile u32*)PSU_SCREEN_WIDTH ||
        creation_h != *(volatile u32*)PSU_SCREEN_HEIGHT)
        return 0;
    *x = creation_ax;
    *y = creation_ay;
    return 1;
}
/* CProject deleting destructor calls the complete destructor with ECX=this,
   no stack arguments. Retire before the native teardown can free storage. */
static void __fastcall hook_project_destroy(u32 key, u32 edx)
{
    forget_project(key);
    if (creation_project == key)
    {
        creation_owner = creation_project = 0;
    }
#if WORLD_DIALOGUE
    if (levelup_pending.project == key)
        levelup_pending.wrapper = levelup_pending.project = 0;
#endif
    ((void(__fastcall*)(u32, u32))PSU_CSD_PROJECT_DESTRUCT)(key, edx);
}
/* Text input is global and reused by other screens. Match BOTH callbacks
   and the same visibility/state guards as its original render methods. */
static int creation_input_owner(const u32* obj)
{
    const u8* bytes = (const u8*)obj;
    return obj && obj[PSU_CREATE_INPUT_ACCEPT_OFFSET / 4] == PSU_CREATE_INPUT_ACCEPT &&
           obj[PSU_CREATE_INPUT_CANCEL_OFFSET / 4] == PSU_CREATE_INPUT_CANCEL &&
           bytes[PSU_CREATE_INPUT_VISIBLE_OFFSET] && bytes[PSU_CREATE_INPUT_READY_OFFSET] &&
           obj[PSU_CREATE_INPUT_STATE_OFFSET / 4] >= 1 && obj[PSU_CREATE_INPUT_STATE_OFFSET / 4] <= 2;
}
static int creation_input_anchor(float* x, float* y)
{
    const u32* obj = (const u32*)*(volatile u32*)PSU_CREATE_INPUT_GLOBAL;
    return creation_input_owner(obj) && creation_current_anchor(0, x, y);
}
static u32 creation_anchor_target = PSU_CREATE_ANCHOR_TARGET;
static __declspec(naked) void hook_creation_anchor(void)
{
    __asm {
    pushfd
    pushad
    mov ebp,esp
    sub esp,528
    and esp,-16
    fxsave [esp]
    push dword ptr [ebp+44]
    push dword ptr [ebp+40]
    push dword ptr [ebp+4]
    call capture_creation_anchor
    add esp,12
    fxrstor [esp]
    mov esp,ebp
    popad
    popfd
    jmp dword ptr [creation_anchor_target]
    }
}
/* Generic selectable windows use +88 CSD wrapper, +ac anchor and
   +a4 bit 5 bypass. Only the +/+ safe-area anchor (enum 1) qualifies. */
static int selectable_window(u32 vt, u32 anchor, u32 attr)
{
    return anchor == 1 && !(attr & 0x20) &&
           (vt == PSU_VA_8B769C || vt == PSU_VA_8B7F5C || vt == PSU_VA_8B85F4 || vt == PSU_VA_8B8784 ||
            vt == PSU_VA_8BBD0C || vt == PSU_VA_8BBEC4);
}
static int selectable_stack_owner(const u32* stack, u32 off, u32 outer, u32* owner)
{
    /* 5763a0: sub esp,dc; push ebx,ebp,esi,edi. At wrapper CALL,
       saved caller ESI is return+8, parent's return is +f0.
       Only inspect the two observed calls with identical stack depth. */
    u32 i = (off + 0x9c) / 4;
    if (outer != PSU_VA_5764FC && outer != PSU_VA_57668F)
        return 0;
    if (stack[i + 0xf0 / 4] != PSU_VA_57DE98)
        return 0;
    *owner = stack[i + 2];
    return *owner != 0;
}
static u32 selectable_seen[256][3], selectable_count;
#if WORLD_DIALOGUE
static int read_dialogue_anchor(const u32* obj, float* x, float* y);
#if OWNER_SCOPE
static int message_anchor(const u32* obj, u32 w, u32 h, float* ax, float* ay);
#endif
static u32 dialogue_arrow_seen[128][3], dialogue_arrow_samples;
static void record_dialogue_arrow(u32 project, u32 wrapper)
{
    Project* q = find_project(project);
    const u32 *obj, *parent;
    u32 mode = 0, i, vt;
    if (!q || !wrapper)
        return;
    obj = (const u32*)(wrapper - 0x88);
    if (obj[0] != PSU_NEXT_PAGE_VTABLE)
        return;
    parent = (const u32*)obj[PSU_NEXT_PAGE_PARENT_OFFSET / 4];
    if (parent)
        mode = read_dialogue_anchor(parent, &q->dialogue_x, &q->dialogue_y);
#if OWNER_SCOPE
    /* Same parent anchor as the shared message render passes. Mode 3 is
       display centre, mode 4 is an off-centre fixed-pixel window. */
    if (!mode && parent)
        mode = message_anchor(parent, *(volatile u32*)PSU_SCREEN_WIDTH, *(volatile u32*)PSU_SCREEN_HEIGHT,
                              &q->dialogue_x, &q->dialogue_y);
#else
    /* Ordinary centered dialogs have no world anchor, but their page
       indicator must follow the same centered-window mapping. */
    if (!mode && parent && parent[0] == PSU_VA_8B7504)
    {
        Project* pq = find_project(parent[0x90 / 4]);
        union
        {
            u32 u;
            float f;
        } x, y;
        u32 w = *(volatile u32*)PSU_SCREEN_WIDTH, h = *(volatile u32*)PSU_SCREEN_HEIGHT;
        x.u = parent[0x38 / 4];
        y.u = parent[0x3c / 4];
        if (pq && pq->owner == (u32)parent && pq->vtable == parent[0] && !pq->flags && eligible(w, h) &&
            (pq->update_site == PSU_VA_5736B6 || pq->update_site == PSU_VA_573705 || pq->update_site == PSU_VA_573736 ||
             pq->update_site == PSU_VA_573D1B) &&
            x.f > (float)w * .4f && x.f < (float)w * .6f && y.f > (float)h * .4f && y.f < (float)h * .6f)
        {
            mode = 3;
            q->dialogue_x = (float)w * .5f;
            q->dialogue_y = (float)h * .5f;
        }
    }
#endif
    q->dialogue_arrow = mode;
    vt = parent ? parent[0] : 0;
    for (i = 0; i < dialogue_arrow_samples; i++)
        if (dialogue_arrow_seen[i][0] == project && dialogue_arrow_seen[i][1] == vt &&
            dialogue_arrow_seen[i][2] == mode)
            return;
    if (dialogue_arrow_samples < COUNT(dialogue_arrow_seen))
    {
        char line[240], *p = line;
        dialogue_arrow_seen[dialogue_arrow_samples][0] = project;
        dialogue_arrow_seen[dialogue_arrow_samples][1] = vt;
        dialogue_arrow_seen[dialogue_arrow_samples++][2] = mode;
        p = put(p, line + sizeof(line) - 3, "dialogue arrow project=");
        p = hex(p, line + sizeof(line) - 3, project);
        p = put(p, line + sizeof(line) - 3, " parent_vtable=");
        p = hex(p, line + sizeof(line) - 3, parent ? parent[0] : 0);
        p = put(p, line + sizeof(line) - 3, " anchor_mode=");
        p = dec(p, line + sizeof(line) - 3, mode);
        if (mode)
        {
            p = put(p, line + sizeof(line) - 3, " anchor_bits=");
            p = hex(p, line + sizeof(line) - 3, floatbits(q->dialogue_x));
            p = put_char(p, line + sizeof(line) - 3, ',');
            p = hex(p, line + sizeof(line) - 3, floatbits(q->dialogue_y));
        }
        emit("ui", line, p, sizeof(line));
    }
}
#endif
#if OWNER_SCOPE
/* Only the six verified top-left status classes share this receipt. */
static void record_aux_status_project(Project* q, const u32* obj, u32 project)
{
    if (!q || !obj || !project || q->project != project || q->flags || q->logical ||
        !PSU_AUX_STATUS_UPDATE(obj[0]) || q->update_site != PSU_AUX_STATUS_UPDATE(obj[0]) ||
        obj[0x88 / 4] != PSU_AUX_STATUS_WRAPPER(obj[0]) || obj[0x90 / 4] != project ||
        obj[0xac / 4] != 1 || (obj[0xa4 / 4] & 0x20))
        return;
    q->owner = (u32)obj;
    q->vtable = obj[0];
}
/* Job status uses the common CSD graphics dispatcher but its own update.
   Admit only its actual top-left, nonlogical cast receipt. */
static void record_job_project(Project* q, const u32* obj, u32 project)
{
    if (!q || !obj || q->project != project || q->flags || q->logical ||
        q->update_site != PSU_JOB_STATUS_UPDATE_RETURN || obj[0] != PSU_JOB_STATUS_VTABLE ||
        obj[0x88 / 4] != PSU_JOB_STATUS_WRAPPER || obj[0x90 / 4] != project ||
        obj[0xac / 4] != 1 || (obj[0xa4 / 4] & 0x20))
        return;
    q->owner = (u32)obj;
    q->vtable = obj[0];
}
/* CompareItem is positioned by its native parent before this update.
   Record only a verified attached item/equipment panel; do not retain the
   parent pointer for subsequent glyph or CSD drawing. */
static void record_compare_project(Project* q, const u32* obj, u32 project)
{
    const u32* parent;
    Project* pq;
    union { u32 u; float f; } x, y, px, py, pw;
    if (!q || !obj || q->project != project || q->flags || q->logical || q->update_site != PSU_COMPARE_UPDATE_RETURN ||
        obj[0] != PSU_COMPARE_VTABLE || obj[0x88 / 4] != PSU_COMPARE_WRAPPER_VTABLE ||
        obj[0x90 / 4] != project || obj[0xac / 4] != 1 || (obj[0xa4 / 4] & 0x20))
        return;
    parent = (const u32*)obj[0x14 / 4];
    if (!parent || (parent[0] != PSU_ITEM_STATUS_VTABLE && parent[0] != PSU_EQUIP_STATUS_VTABLE) ||
        parent[0xec / 4] != (u32)obj)
        return;
    pq = find_project(parent[0x90 / 4]);
    if (!pq || pq == q || pq->owner != (u32)parent || pq->vtable != parent[0] || pq->flags || pq->logical ||
        pq->update_site != PSU_VA_5B3D7C)
        return;
    x.u = obj[0x38 / 4]; y.u = obj[0x3c / 4];
    px.u = parent[0x38 / 4]; py.u = parent[0x3c / 4]; pw.u = parent[0x40 / 4];
    /* Native +60 returns parent edge +2 minus safe offset; child +54
       adds the safe offset again. Reject unattached/closing coordinates. */
    if (!(pw.f > 0 && pw.f <= 1280 && x.f >= px.f + pw.f + 1.95f &&
          x.f <= px.f + pw.f + 2.05f && y.f >= py.f - .05f && y.f <= py.f + .05f &&
          x.f >= -16384 && x.f <= 32768 && y.f >= -16384 && y.f <= 32768))
        return;
    q->owner = (u32)obj;
    q->vtable = obj[0];
}
#endif
static void record_selectable(u32 project, u32 wrapper, u32 site)
{
    Project* q;
    const u32* obj;
    u32 vt, anchor, attr, i;
    char line[320], *p = line;
#if WORLD_DIALOGUE
    if (site == PSU_NEXT_PAGE_UPDATE_RETURN)
    {
        record_dialogue_arrow(project, wrapper);
        return;
    }
#endif
#if OWNER_SCOPE
    if (site == PSU_AUX_STATUS_UPDATE_RETURN || site == PSU_AUX_DETAIL_UPDATE_RETURN)
    {
        if (wrapper)
            record_aux_status_project(find_project(project), (const u32*)(wrapper - 0x88), project);
        return;
    }
    if (site == PSU_JOB_STATUS_UPDATE_RETURN)
    {
        if (wrapper)
            record_job_project(find_project(project), (const u32*)(wrapper - 0x88), project);
        return;
    }
    if (site == PSU_COMPARE_UPDATE_RETURN)
    {
        if (wrapper)
            record_compare_project(find_project(project), (const u32*)(wrapper - 0x88), project);
        return;
    }
    if (site == PSU_VA_5BBC4F || site == PSU_VA_5B3D7C)
    {
        q = find_project(project);
        if (!q || !wrapper || q->flags)
            return;
        obj = (const u32*)(wrapper - 0x88);
        if (obj[0] && obj[0x90 / 4] == project)
        {
            q->owner = (u32)obj;
            q->vtable = obj[0];
        }
        return;
    }
    if (site == PSU_RANK_UPDATE_RETURN)
    {
        q = find_project(project);
        if (!q || !wrapper || q->flags)
            return;
        obj = (const u32*)(wrapper - 0x88);
        if (obj[0] == PSU_RANK_OWNER_VTABLE && obj[0x88 / 4] == PSU_RANK_WRAPPER_VTABLE && obj[0x90 / 4] == project &&
            obj[0xac / 4] == 1 && !(obj[0xa4 / 4] & 0x20))
        {
            q->owner = (u32)obj;
            q->vtable = obj[0];
        }
        return;
    }
#endif
    if (!wrapper || (site != PSU_VA_573D1B && site != PSU_VA_5736B6 && site != PSU_VA_573705 && site != PSU_VA_573736 &&
                     site != PSU_VA_5734D0 && site != PSU_CURSOR_UPDATE_RETURN))
        return;
    q = find_project(project);
    if (!q)
        return;
    obj = (const u32*)(wrapper - 0x88);
    vt = obj[0];
    if (site == PSU_CURSOR_UPDATE_RETURN)
    {
        if (EXPERIMENT == 13)
        {
            q->owner = (u32)obj;
            q->vtable = vt;
            for (i = 0; i < project_count; i++)
                if (projects[i].cursor == q->owner && projects[i].selectable)
                {
                    q->selectable = projects[i].selectable;
                    break;
                }
        }
        return;
    }
    anchor = obj[0xac / 4];
    attr = obj[0xa4 / 4];
    q->owner = (u32)obj;
    q->vtable = vt;
    q->selectable = selectable_window(vt, anchor, attr);
    if ((EXPERIMENT == 12 || EXPERIMENT == 13) && vt == PSU_VT_SAVE_WINDOW && anchor == 1 && !(attr & 0x20))
        q->selectable = 1;
    if (EXPERIMENT == 13 && q->selectable && vt != PSU_VT_SAVE_WINDOW)
    {
        q->cursor = obj[0xf0 / 4];
        /* Distinguish the right/bottom owner and its cursor from ordinary lists. */
        if (vt == PSU_LOBBY_ACTION_VTABLE && obj[0x88 / 4] == PSU_LOBBY_ACTION_WRAPPER)
            q->selectable = 2;
    }
    for (i = 0; i < selectable_count; i++)
        if (selectable_seen[i][0] == q->owner && selectable_seen[i][1] == vt && selectable_seen[i][2] == site)
            return;
    if (selectable_count == COUNT(selectable_seen))
        return;
    selectable_seen[selectable_count][0] = q->owner;
    selectable_seen[selectable_count][1] = vt;
    selectable_seen[selectable_count++][2] = site;
    p = put(p, line + sizeof(line) - 3, "selectable window vtable=");
    p = hex(p, line + sizeof(line) - 3, vt);
    p = put(p, line + sizeof(line) - 3, " owner=");
    p = hex(p, line + sizeof(line) - 3, q->owner);
    p = put(p, line + sizeof(line) - 3, " project=");
    p = hex(p, line + sizeof(line) - 3, project);
    p = put(p, line + sizeof(line) - 3, " anchor=");
    p = dec(p, line + sizeof(line) - 3, anchor);
    p = put(p, line + sizeof(line) - 3, " attributes=");
    p = hex(p, line + sizeof(line) - 3, attr);
    p = put(p, line + sizeof(line) - 3, " eligible=");
    p = dec(p, line + sizeof(line) - 3, q->selectable);
    p = put(p, line + sizeof(line) - 3, " update=");
    p = hex(p, line + sizeof(line) - 3, site);
    p = put(p, line + sizeof(line) - 3, " origin_bits=");
    p = hex(p, line + sizeof(line) - 3, obj[0x38 / 4]);
    p = put_char(p, line + sizeof(line) - 3, ',');
    p = hex(p, line + sizeof(line) - 3, obj[0x3c / 4]);
    emit("ui", line, p, sizeof(line));
}
static int selectable_owner(u32 owner)
{
    u32 i;
    for (i = 0; i < project_count; i++)
        if (projects[i].owner == owner && projects[i].selectable && projects[i].vtable != PSU_VT_SAVE_WINDOW)
            return 1;
    return 0;
}
#if OWNER_SCOPE
static void capture_choice_cursor(Project* q, const u32* obj, u32 w, u32 h);
#endif
static u32 canvas_seen[128][4], canvas_count;
static __declspec(noinline) void __cdecl log_canvas(u32* args, u32 root_ret, u32 flags, u32 project, u32 wrapper)
{
    u32 w = *(volatile u32*)PSU_SCREEN_WIDTH, h = *(volatile u32*)PSU_SCREEN_HEIGHT, x = args[0], y = args[1], i;
    char line[240], *p = line;
    if ((EXPERIMENT == 2 || EXPERIMENT == 4 || EXPERIMENT == 6) && eligible(w, h) && x == floatbits((float)w) &&
        y == floatbits((float)h))
    {
        args[0] = floatbits(1280.0f);
        args[1] = floatbits(720.0f);
    }
    remember_project(project, flags, args[0] != x || args[1] != y, root_ret);
    record_selectable(project, wrapper, root_ret);
#if OWNER_SCOPE
    if (root_ret == PSU_CURSOR_UPDATE_RETURN && wrapper)
        capture_choice_cursor(find_project(project), (const u32*)(wrapper - 0x88), w, h);
#endif
#if WORLD_DIALOGUE
    record_levelup(project, wrapper, root_ret, flags, w, h);
#endif
    for (i = 0; i < canvas_count; i++)
        if (canvas_seen[i][0] == root_ret && canvas_seen[i][1] == flags && canvas_seen[i][2] == x &&
            canvas_seen[i][3] == y)
            return;
    if (canvas_count == COUNT(canvas_seen))
        return;
    canvas_seen[i][0] = root_ret;
    canvas_seen[i][1] = flags;
    canvas_seen[i][2] = x;
    canvas_seen[i][3] = y;
    canvas_count++;
    announce();
    p = put(p, line + sizeof(line) - 3, "CSD canvas caller_return=");
    p = hex(p, line + sizeof(line) - 3, root_ret);
    p = put(p, line + sizeof(line) - 3, " flags=");
    p = hex(p, line + sizeof(line) - 3, flags);
    p = put(p, line + sizeof(line) - 3, " requested_bits=");
    p = hex(p, line + sizeof(line) - 3, x);
    p = put_char(p, line + sizeof(line) - 3, ',');
    p = hex(p, line + sizeof(line) - 3, y);
    p = put(p, line + sizeof(line) - 3, " effective_bits=");
    p = hex(p, line + sizeof(line) - 3, args[0]);
    p = put_char(p, line + sizeof(line) - 3, ',');
    p = hex(p, line + sizeof(line) - 3, args[1]);
    emit("ui", line, p, sizeof(line));
}
/* All verified direct project draw callers. Match project identity, never
   infer a wrapper layout from ESI at arbitrary call sites. */
static volatile u32 g_draw_flags, g_draw_project, g_draw_site, g_draw_logical;
static u32 g_draw_root = PSU_CSD_DRAW_PROJECT;
static u32 root_seen[COUNT(root_sites)][3];
/* CSD diagnostics use the same bounded exact-key sampler as glyph traces.
   No geometry decision depends on a successful sample reservation. */
static unsigned csd_samples[4096 * 6], csd_sample_count;
static int csd_sample_take(u32 site, u32 update, u32 flags, u32 cat, u32 project)
{
    unsigned key[5] = {site, update, flags, cat, project};
    return trace_sample_take(csd_samples, 4096, 5, key, 2048, &csd_sample_count, 4);
}
static u32 root_index(u32 site)
{
    return ui_site_index(root_sites, COUNT(root_sites), site);
}
static __declspec(noinline) void __cdecl enter_draw(u32 project, u32 ret)
{
    Project* q = find_project(project);
    u32 i = root_index(ret - 5), cat = q ? (q->logical ? 2 : 1) : 0;
    char line[256], *p = line;
    g_draw_project = project;
    g_draw_site = ret - 5;
    g_draw_flags = q ? q->flags : 0;
    g_draw_logical = q ? q->logical : 0;
    if (i >= COUNT(root_sites) || root_seen[i][cat])
        return;
    root_seen[i][cat] = 1;
    p = put(p, line + sizeof(line) - 3, "project draw site=");
    p = hex(p, line + sizeof(line) - 3, g_draw_site);
    p = put(p, line + sizeof(line) - 3, " project=");
    p = hex(p, line + sizeof(line) - 3, project);
    p = put(p, line + sizeof(line) - 3, " matched=");
    p = dec(p, line + sizeof(line) - 3, q != 0);
    p = put(p, line + sizeof(line) - 3, " flags=");
    p = hex(p, line + sizeof(line) - 3, g_draw_flags);
    p = put(p, line + sizeof(line) - 3, " logical=");
    p = dec(p, line + sizeof(line) - 3, g_draw_logical);
    p = put(p, line + sizeof(line) - 3, " update_return=");
    p = hex(p, line + sizeof(line) - 3, q ? q->update_site : 0);
    emit("ui", line, p, sizeof(line));
}
static __declspec(naked) void hook_draw_root(void)
{
    __asm {
    push dword ptr [g_draw_flags]
    push dword ptr [g_draw_project]
    push dword ptr [g_draw_site]
    push dword ptr [g_draw_logical]
    pushfd
    pushad
    mov ebp,esp
    sub esp,528
    and esp,-16
    fxsave [esp]
    push dword ptr [ebp+52]
    push dword ptr [ebp+24]
    call enter_draw
    add esp,8
    fxrstor [esp]
    mov esp,ebp
    popad
    popfd
    call dword ptr [g_draw_root]
    pop dword ptr [g_draw_logical]
    pop dword ptr [g_draw_site]
    pop dword ptr [g_draw_project]
    pop dword ptr [g_draw_flags]
    ret
    }
}
typedef void(__cdecl* DRAW)(u32, const void*, u32, float);
static DRAW real_draw = (DRAW)PSU_DRAW_2D_VERTICES;
