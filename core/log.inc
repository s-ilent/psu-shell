/* Shared bounded log sink. Routine diagnostics use one area-tagged format:
   "[area] payload\r\n". The filename is supplied by log_session_open; the
   default keeps host fixtures and pre-session calls bounded and deterministic. */
/* All appenders stop before the reserved CRLF/NUL space. No write can
   escape its local buffer, even if a future diagnostic grows. */
static char* put(char* p, const char* limit, const char* s)
{
    while (p < limit && *s)
        *p++ = *s++;
    return p;
}
static char* put_char(char* p, const char* limit, char c)
{
    if (p < limit)
        *p++ = c;
    return p;
}
static char* hex(char* p, const char* limit, u32 n)
{
    int i;
    p = put(p, limit, "0x");
    for (i = 28; i >= 0; i -= 4)
        p = put_char(p, limit, "0123456789ABCDEF"[(n >> i) & 15]);
    return p;
}
static char* dec(char* p, const char* limit, u32 n)
{
    char b[10];
    int i = 0;
    do
    {
        b[i++] = (char)('0' + n % 10);
        n /= 10;
    } while (n);
    while (i)
        p = put_char(p, limit, b[--i]);
    return p;
}
static char log_path[340];
static u32 log_area_len(const char* area)
{
    const volatile char* s = area;
    u32 n = 0;
    while (s[n])
        ++n;
    return n;
}
/* Write the "[area] " prefix (brackets plus trailing space) into out. */
static u32 log_area_write(char* out, const char* area, u32 n)
{
    const volatile char* s = area;
    volatile char* d = out;
    u32 i;
    d[0] = '[';
    for (i = 0; i < n; ++i)
        d[1 + i] = s[i];
    d[1 + n] = ']';
    d[2 + n] = ' ';
    return n + 3;
}
/* A complete NUL-terminated message, with the file length excluding NUL. */
static void log_write(const char* line, u32 bytes)
{
    u32 written, saved = GetLastError();
    HANDLE h;
    OutputDebugStringA(line);
    h = CreateFileA(log_path[0] ? log_path : "psu-fix.log", 4, 3, 0, 4, 0x80, 0); /* FILE_APPEND_DATA, OPEN_ALWAYS */
    if (h != (HANDLE)-1)
    {
        WriteFile(h, line, bytes, &written, 0);
        CloseHandle(h);
    }
    SetLastError(saved);
}
/* Prefix and emit in the caller's bounded buffer, truncating the payload
   only when the area tag and reserved CRLF/NUL space require it. */
static void emit(const char* area, char* line, char* end, u32 capacity)
{
    u32 n, alen = log_area_len(area), tag = alen + 3u, i;
    if (capacity < 3 || end < line || end > line + capacity - 3)
        return;
    if (capacity < tag + 3u)
        return;
    n = (u32)(end - line);
    if (n > capacity - 3u - tag)
        n = capacity - 3u - tag;
    for (i = n; i; --i)
        ((volatile char*)line)[tag + i - 1] = line[i - 1];
    log_area_write(line, area, alen);
    end = line + tag + n;
    *end++ = '\r';
    *end++ = '\n';
    *end = 0;
    log_write(line, (u32)(end - line));
}
/* Build a tagged record in a fresh buffer; used by routers that own another
   destination (graphics capture files) as well as the shared sink. */
#define LOG_RECORD_CAP 2400u
static u32 log_record(char* out, u32 capacity, const char* area, const char* payload, u32 bytes)
{
    u32 alen = log_area_len(area), i;
    if (capacity < 3u + alen + 3u)
        return 0;
    if (bytes > capacity - 3u - alen - 3u)
        bytes = capacity - 3u - alen - 3u;
    log_area_write(out, area, alen);
    for (i = 0; i < bytes; ++i)
        ((volatile char*)out)[alen + 3u + i] = payload[i];
    out[alen + 3u + bytes] = '\r';
    out[alen + 3u + bytes + 1] = '\n';
    out[alen + 3u + bytes + 2] = 0;
    return 3u + alen + bytes + 2u;
}
static const char* log_current_path(void)
{
    return log_path[0] ? log_path : "psu-fix.log";
}
/* Stack-local, explicitly scoped batches for periodic reports only. No
   shared mutable log state or deferred I/O. Preserve whole CRLF records. */
#define LOG_BATCH_CAP 2048u
typedef struct
{
    u32 used;
    char bytes[LOG_BATCH_CAP];
} LogBatch;
static void log_batch_flush(LogBatch* b)
{
    if (!b->used)
        return;
    b->bytes[b->used] = 0;
    log_write(b->bytes, b->used);
    b->used = 0;
}
static void log_batch_line(const char* area, LogBatch* b, char* line, char* end, u32 capacity)
{
    u32 n, alen = log_area_len(area), tag = alen + 3u, record, i;
    if (capacity < 3 || end < line || end > line + capacity - 3)
        return;
    if (capacity < tag + 3u)
        return;
    n = (u32)(end - line);
    if (n > capacity - 3u - tag)
        n = capacity - 3u - tag;
    record = tag + n + 2u;
    if (record >= LOG_BATCH_CAP)
    {
        log_batch_flush(b);
        emit(area, line, end, capacity);
        return;
    }
    if (b->used > LOG_BATCH_CAP - 1u - record)
        log_batch_flush(b);
    log_area_write((char*)b->bytes + b->used, area, alen);
    for (i = 0; i < n; ++i)
        ((volatile char*)b->bytes)[b->used + tag + i] = line[i];
    b->bytes[b->used + tag + n] = '\r';
    b->bytes[b->used + tag + n + 1] = '\n';
    b->used += record;
}
