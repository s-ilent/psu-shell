/* Per-session routine log next to the owned proxy and psu-fix.ini.
   The current session writes <proxy dir>\psu-fix.log. A previous
   psu-fix.log is moved to psu-fix-<timestamp>-<pid>.log before the new
   session starts, so launches never share a file. If the move is blocked,
   this session takes a fresh unique name rather than appending to the old
   session. Capture files and bundles remain separate capture-only output.
   Included after core/log.inc in the same translation unit. */
#ifndef PSU_BUILD_COMMIT
#define PSU_BUILD_COMMIT "unknown"
#endif
#ifndef PSU_PROFILE_NAME
#define PSU_PROFILE_NAME "unknown"
#endif
#ifndef FORCE_PROFILE
#define FORCE_PROFILE "unknown"
#endif
typedef struct
{
    unsigned short wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds;
} PsuLogSystemTime;
static u32 log_append(char* dst, u32 used, u32 capacity, const char* s)
{
    const volatile char* src = s;
    while (*src)
    {
        if (used + 1 >= capacity)
            return 0;
        ((volatile char*)dst)[used++] = *src++;
    }
    dst[used] = 0;
    return used;
}
static u32 log_append_u32(char* dst, u32 used, u32 capacity, u32 v, u32 width)
{
    char digits[10];
    u32 n = 0, i;
    do
    {
        digits[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v && n < 10);
    while (n < width && n < 10)
        digits[n++] = '0';
    if (used + n >= capacity)
        return 0;
    for (i = 0; i < n; ++i)
        ((volatile char*)dst)[used + i] = digits[n - 1 - i];
    used += n;
    dst[used] = 0;
    return used;
}
static void log_fixed(char* dst, u32 v, u32 width)
{
    u32 i;
    for (i = 0; i < width; ++i)
    {
        ((volatile char*)dst)[width - 1 - i] = (char)('0' + v % 10);
        v /= 10;
    }
}
static void log_session_stamp(char* out, const PsuLogSystemTime* t)
{
    log_fixed(out, t->wYear, 4);
    log_fixed(out + 4, t->wMonth, 2);
    log_fixed(out + 6, t->wDay, 2);
    out[8] = '-';
    log_fixed(out + 9, t->wHour, 2);
    log_fixed(out + 11, t->wMinute, 2);
    log_fixed(out + 13, t->wSecond, 2);
    out[15] = 0;
}
/* 1 exists, 0 absent, -1 probe failed for another reason. */
static int log_file_exists(const char* path)
{
    HANDLE h = CreateFileA(path, 0, 7, 0, 3, 0x80, 0);
    u32 error;
    if (h != (HANDLE)-1)
    {
        CloseHandle(h);
        return 1;
    }
    error = GetLastError();
    return error == 2 || error == 3 ? 0 : -1;
}
static u32 log_session_path(char* out, u32 capacity, const char* dir, const char* stamp, u32 pid, u32 suffix)
{
    u32 used = 0;
    used = log_append(out, used, capacity, dir);
    if (used)
        used = log_append(out, used, capacity, "psu-fix-");
    if (used)
        used = log_append(out, used, capacity, stamp);
    if (used)
        used = log_append(out, used, capacity, "-");
    if (used)
        used = log_append_u32(out, used, capacity, pid, 1);
    if (used && suffix)
    {
        used = log_append(out, used, capacity, "-");
        if (used)
            used = log_append_u32(out, used, capacity, suffix, 1);
    }
    if (used)
        used = log_append(out, used, capacity, ".log");
    return used;
}
static void log_session_open(HANDLE module)
{
    u32 saved = GetLastError();
    char module_path[260], dir[270], stamp[32], base[340], archive[340], chosen[340];
    char session_id[80];
    char line[1024], *p, *limit;
    PsuLogSystemTime now;
    u32 n, cut, i, used, pid = 0, suffix;
    log_path[0] = 0;
    module_path[0] = 0;
    stamp[0] = 0;
    chosen[0] = 0;
    base[0] = 0;
    archive[0] = 0;
    now.wYear = now.wMonth = now.wDay = now.wHour = now.wMinute = now.wSecond = 0;
    n = GetModuleFileNameA(module, module_path, sizeof(module_path));
    if (n && n < sizeof(module_path))
    {
        cut = n;
        while (cut && module_path[cut - 1] != '\\' && module_path[cut - 1] != '/')
            --cut;
        if (cut && cut < sizeof(dir))
        {
            for (i = 0; i < cut; ++i)
                ((volatile char*)dir)[i] = module_path[i];
            dir[i] = 0;
            GetLocalTime(&now);
            pid = GetCurrentProcessId();
            log_session_stamp(stamp, &now);
            used = 0;
            used = log_append(base, used, sizeof(base), dir);
            if (used)
                used = log_append(base, used, sizeof(base), "psu-fix.log");
            if (!used)
                base[0] = 0;
            if (base[0] && log_file_exists(base) == 0)
            {
                used = log_append(chosen, 0, sizeof(chosen), base);
            }
            else if (base[0])
            {
                used = log_session_path(archive, sizeof(archive), dir, stamp, pid, 0);
                if (used && MoveFileA(base, archive))
                {
                    used = log_append(chosen, 0, sizeof(chosen), base);
                }
                else
                {
                    /* Move blocked or archive name collided: keep this
                       session out of the previous file. */
                    for (suffix = 0; suffix < 16; ++suffix)
                    {
                        char candidate[340];
                        if (log_session_path(candidate, sizeof(candidate), dir, stamp, pid, suffix) &&
                            !log_file_exists(candidate))
                        {
                            used = log_append(chosen, 0, sizeof(chosen), candidate);
                            break;
                        }
                    }
                }
            }
        }
    }
    if (chosen[0])
        (void)log_append(log_path, 0, sizeof(log_path), chosen);
    else
        (void)log_append(log_path, 0, sizeof(log_path), "psu-fix.log");
    used = log_append(session_id, 0, sizeof(session_id), stamp);
    if (stamp[0])
    {
        used = log_append(session_id, used, sizeof(session_id), "-");
        if (used)
            (void)log_append_u32(session_id, used, sizeof(session_id), pid, 1);
    }
    p = line;
    limit = line + sizeof(line) - 3;
    p = put(p, limit, "session begin id=");
    p = put(p, limit, session_id[0] ? session_id : "unknown");
    p = put(p, limit, " time=");
    p = put(p, limit, stamp[0] ? stamp : "unknown");
    p = put(p, limit, " build=");
    p = put(p, limit, PSU_PROFILE_NAME);
    p = put(p, limit, " profile=");
    p = put(p, limit, FORCE_PROFILE);
    p = put(p, limit, " commit=");
    p = put(p, limit, PSU_BUILD_COMMIT);
    p = put(p, limit, " log=");
    p = put(p, limit, log_path);
    p = put(p, limit, " module=");
    p = put(p, limit, module_path[0] ? module_path : "unknown");
    emit("session", line, p, sizeof(line));
    SetLastError(saved);
}
