static u32 screen_last[COUNT(screen_sites)][2], offset_last[COUNT(offset_sites)][4];
static u8 screen_seen[COUNT(screen_sites)], offset_seen[COUNT(offset_sites)], lookup_seen[COUNT(lookup_sites)];
static u32 secondary_last[COUNT(secondary_sites)][2];
static u8 secondary_seen[COUNT(secondary_sites)];
static int status; /* 1=installed, negative=refused/failed */
static int announced;
#ifdef HOST_TEST
static u32 failed_address;
#endif
static u32 mode_last = 0xffffffff;
/* Size the banner from the actual literals, not a guessed byte budget.
   Include room for the longest possible failure address and CRLF/NUL.
   Keep the version/profile/build tokens stable for the audit parser. */
static void announce(void)
{
    static const char prefix[] = "PSU UI trace v0.46: ";
    static const char ok[] = "hooks installed; profile=" FORCE_PROFILE;
    static const char unsupported[] = "installation refused; see typed install diagnostic; no hooks installed";
    static const char incomplete[] = "hook installation failed; rollback incomplete";
    static const char rolled_back[] = "hook installation failed; rolled back";
    static const char build[] = "; build=" PSU_PROFILE_NAME;
    static const char failure[] = " failure_address=";
    /* Sum is a conservative compile-time bound for any selected status. */
    char line[sizeof("[install] ") - 1 + sizeof(prefix) + sizeof(ok) + sizeof(unsupported) + sizeof(incomplete) +
              sizeof(rolled_back) + sizeof(build) + sizeof(failure) + sizeof("0xFFFFFFFF\r\n")],
        *p = line;
    if (announced)
        return;
    announced = 1;
    p = put(p, line + sizeof(line) - 3, prefix);
    p = put(p, line + sizeof(line) - 3,
            status == 1    ? ok
            : status == -1 ? unsupported
            : status == -3 ? incomplete
                           : rolled_back);
    p = put(p, line + sizeof(line) - 3, build);
    if (plan_failure_address())
    {
        p = put(p, line + sizeof(line) - 3, failure);
        p = hex(p, line + sizeof(line) - 3, plan_failure_address());
    }
    emit("install", line, p, sizeof(line));
}
static __declspec(noinline) void __cdecl log_screen(u32 ret)
{
    u32 i, w = *(volatile u32*)PSU_SCREEN_WIDTH, h = *(volatile u32*)PSU_SCREEN_HEIGHT;
    char line[160], *p = line;
    for (i = 0; i < COUNT(screen_sites); ++i)
        if (screen_sites[i] + 5 == ret)
            break;
    if (i == COUNT(screen_sites))
        return;
    if (screen_seen[i] && screen_last[i][0] == w && screen_last[i][1] == h)
        return;
    screen_seen[i] = 1;
    screen_last[i][0] = w;
    screen_last[i][1] = h;
    announce();
    p = put(p, line + sizeof(line) - 3, "screen call=");
    p = hex(p, line + sizeof(line) - 3, ret - 5);
    p = put(p, line + sizeof(line) - 3, " size=");
    p = dec(p, line + sizeof(line) - 3, w);
    p = put_char(p, line + sizeof(line) - 3, 'x');
    p = dec(p, line + sizeof(line) - 3, h);
    emit("ui", line, p, sizeof(line));
}
static __declspec(noinline) void __cdecl log_secondary(u32 ret)
{
    u32 i, w = *(volatile u32*)PSU_SCREEN_WIDTH, h = *(volatile u32*)PSU_SCREEN_HEIGHT;
    char line[160], *p = line;
    for (i = 0; i < COUNT(secondary_sites); ++i)
        if (secondary_sites[i] + 5 == ret)
            break;
    if (i == COUNT(secondary_sites))
        return;
    if (secondary_seen[i] && secondary_last[i][0] == w && secondary_last[i][1] == h)
        return;
    secondary_seen[i] = 1;
    secondary_last[i][0] = w;
    secondary_last[i][1] = h;
    announce();
    p = put(p, line + sizeof(line) - 3, "screen wrapper call=");
    p = hex(p, line + sizeof(line) - 3, ret - 5);
    p = put(p, line + sizeof(line) - 3, " size=");
    p = dec(p, line + sizeof(line) - 3, w);
    p = put_char(p, line + sizeof(line) - 3, 'x');
    p = dec(p, line + sizeof(line) - 3, h);
    emit("ui", line, p, sizeof(line));
}
static u32 anchor_offset_known, anchor_offset_active;
static __declspec(noinline) void __cdecl log_offset(u32 ret, const u32* result)
{
    u32 i, w = *(volatile u32*)PSU_SCREEN_WIDTH, h = *(volatile u32*)PSU_SCREEN_HEIGHT, x = result[0], y = result[1];
    char line[180], *p = line;
    if (ret == PSU_VA_493C40 || ret == PSU_VA_572B64)
    {
        anchor_offset_known = 1;
        anchor_offset_active = (x != 0 || y != 0);
    }
    for (i = 0; i < COUNT(offset_sites); ++i)
        if (offset_sites[i] + 5 == ret)
            break;
    if (i == COUNT(offset_sites))
        return;
    if (offset_seen[i] && offset_last[i][0] == w && offset_last[i][1] == h && offset_last[i][2] == x &&
        offset_last[i][3] == y)
        return;
    offset_seen[i] = 1;
    offset_last[i][0] = w;
    offset_last[i][1] = h;
    offset_last[i][2] = x;
    offset_last[i][3] = y;
    announce();
    p = put(p, line + sizeof(line) - 3, "UI offset call=");
    p = hex(p, line + sizeof(line) - 3, ret - 5);
    p = put(p, line + sizeof(line) - 3, " size=");
    p = dec(p, line + sizeof(line) - 3, w);
    p = put_char(p, line + sizeof(line) - 3, 'x');
    p = dec(p, line + sizeof(line) - 3, h);
    p = put(p, line + sizeof(line) - 3, " x_float_bits=");
    p = hex(p, line + sizeof(line) - 3, x);
    p = put(p, line + sizeof(line) - 3, " y_float_bits=");
    p = hex(p, line + sizeof(line) - 3, y);
    emit("ui", line, p, sizeof(line));
}
static __declspec(noinline) void __cdecl log_lookup(u32 ret)
{
    u32 i;
    char line[110], *p = line;
    for (i = 0; i < COUNT(lookup_sites); ++i)
        if (lookup_sites[i] + 5 == ret)
            break;
    if (i == COUNT(lookup_sites) || lookup_seen[i])
        return;
    lookup_seen[i] = 1;
    announce();
    p = put(p, line + sizeof(line) - 3, "radar lookup call=");
    p = hex(p, line + sizeof(line) - 3, ret - 5);
    p = put(p, line + sizeof(line) - 3, i == 0 ? " name=hari" : " name=direction");
    emit("ui", line, p, sizeof(line));
}
static int eligible(u32 w, u32 h)
{
    return psu_ui_scaled_display(w, h);
}
static u32 floatbits(float f)
{
    union
    {
        float f;
        u32 u;
    } v;
    v.f = f;
    return v.u;
}
static u32 table_last_w, table_last_h;
static int patch_tables(u32 w, u32 h)
{
    volatile u32 *a = (volatile u32*)(PSU_MODE_SCALE_TABLE + 28 * 8),
                 *b = (volatile u32*)(PSU_MODE_INVERSE_TABLE + 28 * 8);
    u32 pa, pb, tmp;
    char line[200], *p = line;
    u32 olda0 = floatbits(table_last_w ? (float)table_last_w / 640.0f : 2.0f),
        olda1 = floatbits(table_last_h ? (float)table_last_h / 480.0f : 1.5f);
    u32 oldb0 = floatbits(table_last_w ? 640.0f / (float)table_last_w : 0.5f),
        oldb1 = floatbits(table_last_h ? 480.0f / (float)table_last_h : 0.6666666667f);
    if (table_last_w == w && table_last_h == h)
        return 1;
    if (a[0] != olda0 || a[1] != olda1 || b[0] != oldb0 || b[1] != oldb1)
    {
        p = put(p, line + sizeof(line) - 3, "table patch refused: original values differ");
        emit("ui", line, p, sizeof(line));
        return 0;
    }
    if (!VirtualProtect((void*)a, 8, 0x40, &pa))
    {
        p = put(p, line + sizeof(line) - 3, "table patch refused: protection A");
        emit("ui", line, p, sizeof(line));
        return 0;
    }
    if (!VirtualProtect((void*)b, 8, 0x40, &pb))
    {
        VirtualProtect((void*)a, 8, pa, &tmp);
        p = put(p, line + sizeof(line) - 3, "table patch refused: protection B");
        emit("ui", line, p, sizeof(line));
        return 0;
    }
    a[0] = floatbits((float)w / 640.0f);
    a[1] = floatbits((float)h / 480.0f);
    b[0] = floatbits(640.0f / (float)w);
    b[1] = floatbits(480.0f / (float)h);
    if (!VirtualProtect((void*)b, 8, pb, &tmp))
        OutputDebugStringA("PSU trace: protection restore B failed");
    if (!VirtualProtect((void*)a, 8, pa, &tmp))
        OutputDebugStringA("PSU trace: protection restore A failed");
    table_last_w = w;
    table_last_h = h;
    p = put(p, line + sizeof(line) - 3, "table mode=28 scale_bits=");
    p = hex(p, line + sizeof(line) - 3, a[0]);
    p = put_char(p, line + sizeof(line) - 3, ',');
    p = hex(p, line + sizeof(line) - 3, a[1]);
    p = put(p, line + sizeof(line) - 3, " inverse_bits=");
    p = hex(p, line + sizeof(line) - 3, b[0]);
    p = put_char(p, line + sizeof(line) - 3, ',');
    p = hex(p, line + sizeof(line) - 3, b[1]);
    emit("ui", line, p, sizeof(line));
    return 1;
}
