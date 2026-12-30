/* PSU's inih memory-only integration. Deliberately local to the including
   runtime/editor namespace. No FILE, locale, CRT allocator, or fixed line/section
   truncation. Callers own the temporary scratch allocation. */
#define PSU_INI_CAP (256u * 1024u)
typedef int (*PsuIniHandler)(void*, const char*, const char*, const char*);
typedef int (*PsuIniLocatedHandler)(void*, const char*, const char*, const char*, int);
typedef char* (*PsuIniReader)(char*, int, void*);
typedef struct
{
    const char* ptr;
    u32 num_left;
} PsuIniStringContext;
typedef void* (*PsuIniAlloc)(u32);
typedef void (*PsuIniFree)(void*);
static u32 psu_ini_length(const char* s)
{
    u32 n = 0;
    while (s[n])
        ++n;
    return n;
}
static int psu_ini_space(unsigned char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}
static const char* psu_ini_char(const char* s, int c)
{
    do
    {
        if ((unsigned char)*s == (unsigned char)c)
            return s;
    } while (*s++);
    return 0;
}
#define INI_USE_STACK 1 /* caller supplies both buffers */
#define INI_ALLOW_REALLOC 0
#define INI_ALLOW_INLINE_COMMENTS 0
#define INI_ALLOW_MULTILINE 0
#define INI_ALLOW_BOM 1
#define INI_HANDLER_LINENO 1
#define INI_CALL_HANDLER_ON_NEW_SECTION 1
#define INI_ALLOW_NO_VALUE 0
#define INI_STOP_ON_FIRST_ERROR 1
#define INI_START_COMMENT_PREFIXES ";#"
#include "../third_party/inih/psu_memory.inc"
#undef HANDLER
#undef INI_USE_STACK
#undef INI_ALLOW_REALLOC
#undef INI_ALLOW_INLINE_COMMENTS
#undef INI_ALLOW_MULTILINE
#undef INI_ALLOW_BOM
#undef INI_HANDLER_LINENO
#undef INI_CALL_HANDLER_ON_NEW_SECTION
#undef INI_ALLOW_NO_VALUE
#undef INI_STOP_ON_FIRST_ERROR
#undef INI_START_COMMENT_PREFIXES
/* 0 is success, positive is line number, -2 allocation failure, -3 invalid
   buffer (embedded NUL or file cap). Scratch is exactly sized to longest line. */
static int psu_ini_parse_located(const char* buf, u32 len, PsuIniLocatedHandler handler, void* user,
                                 PsuIniAlloc allocate, PsuIniFree release)
{
    u32 i, line = 0, longest = 0, cap;
    char* scratch;
    int result;
    PsuIniStringContext stream;
    if (len > PSU_INI_CAP || (!buf && len))
        return -3;
    for (i = 0; i < len; i++)
    {
        if (!buf[i])
            return -3;
        ++line;
        if (line > longest)
            longest = line;
        if (buf[i] == '\n')
            line = 0;
    }
    cap = longest + 3;
    scratch = (char*)allocate(cap * 2);
    if (!scratch)
        return -2;
    stream.ptr = buf;
    stream.num_left = len;
    result = psu_ini_parse_stream(psu_ini_reader_string, &stream, handler, user, scratch, scratch + cap, cap);
    release(scratch);
    return result;
}
typedef struct
{
    PsuIniHandler handler;
    void* user;
} PsuIniPlain;
static int psu_ini_plain_event(void* p, const char* s, const char* k, const char* v, int line)
{
    PsuIniPlain* plain = (PsuIniPlain*)p;
    (void)line;
    return plain->handler(plain->user, s, k, v);
}
static int psu_ini_parse(const char* buf, u32 len, PsuIniHandler handler, void* user, PsuIniAlloc allocate,
                         PsuIniFree release)
{
    PsuIniPlain plain;
    plain.handler = handler;
    plain.user = user;
    return psu_ini_parse_located(buf, len, psu_ini_plain_event, &plain, allocate, release);
}
