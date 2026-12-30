/* Ordered callback lists are distinct from the recursive task scheduler.
 * Native site: call [esi+10h]; add esp,4. The sole cdecl argument has
 * already been pushed on both incoming paths. Wrapper consumes it via ret 4.
 * EDI is the category and ESI the list node at the call site. */
typedef struct
{
    u32 node, method, category, owner, draws_before, replaced;
} GRCallback;
static GRCallback gr_stack[64];
static u32 gr_depth, gr_enabled;
static void gp_opaque_boundary(void* d, u32 category);
static void fw_barrier(void* d);
static int gp_dof_callback(void* d, u32 category, u32 method, u32 owner);
static void gp_dof_post_boundary(void* d, u32 category);
static void gp_post_boundary(void* d, u32 category);
static int __cdecl gr_enter(u32 node, u32 method, u32 category, u32 owner)
{
    if (gr_depth < COUNT(gr_stack))
    {
        GRCallback* t = &gr_stack[gr_depth];
        t->node = node;
        t->method = method;
        t->category = category;
        t->owner = owner;
    }
    ++gr_depth;
    if (gr_depth != 1) {
        if(category!=5&&category!=12&&category!=13)fw_barrier(render_device);
        return 0;
    }
    if(category!=5&&category!=12&&category!=13&&!(category>=14&&category<=39))fw_barrier(render_device);
    /* Before later post effects and the existing pre-UI grade boundary. */
    gp_dof_post_boundary(render_device, category);
    if (category >= 14 && category <= 39)
        gp_opaque_boundary(render_device, category);
    else if (category >= 57 && category <= 59)
        gp_post_boundary(render_device, category);
    gr_stack[0].draws_before = g_draws;
    gr_stack[0].replaced = gp_dof_callback(render_device, category, method, owner);
    return gr_stack[0].replaced;
}
static void __cdecl gr_leave(void)
{
    if (gr_depth == 1 && df_mode)
        dof_boundary_leave(&df_boundary, gr_stack[0].category, gr_stack[0].replaced,
                           gr_stack[0].draws_before, g_draws);
    if (gr_depth)
        --gr_depth;
}
static __declspec(naked) void gr_dispatch(void)
{
    __asm {
    pushfd
    cmp dword ptr [gr_enabled],0
    jne gr_trace
    popfd
    push dword ptr [esp+4]
    call dword ptr [esi+16]
    add esp,4
    ret 4
 gr_trace:
    popfd
    pushfd
    pushad
                // saved registers + flags = 36 bytes, then wrapper return and original arg
    push dword ptr [esp+40]
    push edi
    push dword ptr [esi+16]
    push esi
    call gr_enter
    add esp,16
    test eax,eax
    jnz gr_replaced
    popad
    popfd
    push dword ptr [esp+4]
    call dword ptr [esi+16]
    add esp,4
    pushfd
    pushad
    call gr_leave
    popad
    popfd
    ret 4
 gr_replaced:
    call gr_leave
    popad
    popfd
    ret 4
    }
}
static char* gr_append(char* p)
{
    if (!gr_enabled)
        return p;
    p = g_num(p, " native_bucket=", *(volatile u32*)0x96d1c0u);
    p = g_num(p, " render_depth=", gr_depth);
    if (gr_depth && gr_depth <= COUNT(gr_stack))
    {
        GRCallback* t = &gr_stack[gr_depth - 1];
        p = g_num(p, " render_bucket=", t->category);
        p = g_hex(p, " render_node=", t->node);
        p = g_hex(p, " render_method=", t->method);
        p = g_hex(p, " render_owner=", t->owner);
        if (t->owner && (t->method == 0x554190u || t->method == 0x5541c0u))
        {
            u32 vt = *(u32*)t->owner; /* native wrapper already dereferenced this live owner */
            p = g_hex(p, " owner_vtable=", vt);
            p = g_hex(p, " owner_flags9=", *(u8*)(t->owner + 9));
            if (vt)
                p = g_hex(p, " owner_draw_method=", ((u32*)vt)[t->method == 0x554190u ? 4 : 5]);
        }
    }
    return p;
}

static u32 gp_bucket(void)
{
    if (!gr_depth || gr_depth > COUNT(gr_stack))
        return 0xffffffffu;
    u32 c = gr_stack[gr_depth - 1].category;
    return c == *(volatile u32*)0x96d1c0u ? c : 0xffffffffu;
}
