/* Derived from vendored inih r63 ini.c (BSD-3-Clause, Ben Hoyt, 2009-2025).
   Memory-only adapter. Regenerate with tools/generate_ini_memory.py. */
/* Strip whitespace chars off end of given string, in place. end must be a
   pointer to the NUL terminator at the end of the string. Return s. */
static char* psu_ini_rstrip(char* s, char* end)
{
    while (end > s && psu_ini_space((unsigned char)(*--end)))
        *end = '\0';
    return s;
}

/* Return pointer to first non-whitespace char in given string. */
static char* psu_ini_lskip(const char* s)
{
    while (*s && psu_ini_space((unsigned char)(*s)))
        s++;
    return (char*)s;
}

/* Return pointer to first char (of chars) or inline comment in given string,
   or pointer to NUL at end of string if neither found. Inline comment must
   be prefixed by a whitespace character to register as a comment. */
static char* psu_ini_find_chars_or_comment(const char* s, const char* chars)
{
#if INI_ALLOW_INLINE_COMMENTS
    int was_space = 0;
    while (*s && (!chars || !psu_ini_char(chars, *s)) &&
           !(was_space && psu_ini_char(INI_INLINE_COMMENT_PREFIXES, *s))) {
        was_space = psu_ini_space((unsigned char)(*s));
        s++;
    }
#else
    while (*s && (!chars || !psu_ini_char(chars, *s))) {
        s++;
    }
#endif
    return (char*)s;
}

/* Similar to strncpy, but ensures dest (size bytes) is
   NUL-terminated, and doesn't pad with NULs. */
static char* psu_ini_strncpy0(char* dest, const char* src, u32 size)
{
    /* Could use strncpy internally, but it causes gcc warnings (see issue #91) */
    u32 i;
    for (i = 0; i < size - 1 && src[i]; i++)
        dest[i] = src[i];
    dest[i] = '\0';
    return dest;
}

/* See documentation in header file. */
static int psu_ini_parse_stream(PsuIniReader reader, void* stream, PsuIniLocatedHandler handler,
                     void* user, char* line, char* section, u32 max_line)
{
    *section = '\0';

    u32 offset;
    char* start;
    char* end;
    char* name;
    char* value;
    int lineno = 0;
    int error = 0;
    char abyss[16];  /* Used to consume input when a line is too long. */
    u32 abyss_len;


#if !INI_USE_STACK
    line = (char*)psu_ini_malloc(INI_INITIAL_ALLOC);
    if (!line) {
        return -2;
    }
#endif

#if INI_HANDLER_LINENO
#define HANDLER(u, s, n, v) handler(u, s, n, v, lineno)
#else
#define HANDLER(u, s, n, v) handler(u, s, n, v)
#endif

    /* Scan through stream line by line */
    while (reader(line, (int)max_line, stream) != 0) {
        offset = psu_ini_length(line);

#if INI_ALLOW_REALLOC && !INI_USE_STACK
        while (max_line < INI_MAX_LINE &&
               offset == max_line - 1 && line[offset - 1] != '\n') {
            max_line *= 2;
            if (max_line > INI_MAX_LINE)
                max_line = INI_MAX_LINE;
            new_line = psu_ini_realloc(line, max_line);
            if (!new_line) {
                psu_ini_free(line);
                return -2;
            }
            line = new_line;
            if (reader(line + offset, (int)(max_line - offset), stream) == 0)
                break;
            offset += psu_ini_length(line + offset);
        }
#endif

        lineno++;

        /* If line exceeded INI_MAX_LINE bytes, discard till end of line. */
        if (offset == max_line - 1 && line[offset - 1] != '\n') {
            while (reader(abyss, sizeof(abyss), stream) != 0) {
                if (!error)
                    error = lineno;
                abyss_len = psu_ini_length(abyss);
                if (abyss_len > 0 && abyss[abyss_len - 1] == '\n')
                    break;
            }
        }

        start = line;
#if INI_ALLOW_BOM
        if (lineno == 1 && (unsigned char)start[0] == 0xEF &&
                           (unsigned char)start[1] == 0xBB &&
                           (unsigned char)start[2] == 0xBF) {
            start += 3;
        }
#endif
        start = psu_ini_rstrip(psu_ini_lskip(start), line + offset);

        if (psu_ini_char(INI_START_COMMENT_PREFIXES, *start)) {
            /* Start-of-line comment */
        }
#if INI_ALLOW_MULTILINE
        else if (*prev_name && *start && start > line) {
#if INI_ALLOW_INLINE_COMMENTS
            end = psu_ini_find_chars_or_comment(start, 0);
            *end = '\0';
            psu_ini_rstrip(start, end);
#endif
            /* Non-blank line with leading whitespace, treat as continuation
               of previous name's value (as per Python configparser). */
            if (!HANDLER(user, section, prev_name, start) && !error)
                error = lineno;
        }
#endif
        else if (*start == '[') {
            /* A "[section]" line */
            end = psu_ini_find_chars_or_comment(start + 1, "]");
            if (*end == ']' && !end[1]) {
                *end = '\0';
                psu_ini_strncpy0(section, start + 1, max_line);
#if INI_ALLOW_MULTILINE
                *prev_name = '\0';
#endif
#if INI_CALL_HANDLER_ON_NEW_SECTION
                if (!HANDLER(user, section, 0, 0) && !error)
                    error = lineno;
#endif
            }
            else if (!error) {
                /* No ']' found on section line */
                error = lineno;
            }
        }
        else if (*start) {
            /* Not a comment, must be a name[=:]value pair */
            end = psu_ini_find_chars_or_comment(start, "=");
            if (*end == '=') {
                *end = '\0';
                name = psu_ini_rstrip(start, end);
                value = end + 1;
#if INI_ALLOW_INLINE_COMMENTS
                end = psu_ini_find_chars_or_comment(value, 0);
                *end = '\0';
#endif
                value = psu_ini_lskip(value);
                psu_ini_rstrip(value, end);

#if INI_ALLOW_MULTILINE
                psu_ini_strncpy0(prev_name, name, sizeof(prev_name));
#endif
                /* Valid name[=:]value pair found, call handler */
                if (!HANDLER(user, section, name, value) && !error)
                    error = lineno;
            }
            else {
                /* No '=' or ':' found on name[=:]value line */
#if INI_ALLOW_NO_VALUE
                *end = '\0';
                name = psu_ini_rstrip(start, end);
#if INI_ALLOW_MULTILINE
                psu_ini_strncpy0(prev_name, name, sizeof(prev_name));
#endif
                if (!HANDLER(user, section, name, 0) && !error)
                    error = lineno;
#else
                if (!error)
                    error = lineno;
#endif
            }
        }

#if INI_STOP_ON_FIRST_ERROR
        if (error)
            break;
#endif
    }

#if !INI_USE_STACK
    psu_ini_free(line);
#endif

    return error;
}

/* An PsuIniReader function to read the next line from a string buffer. This
   is the fgets() equivalent used by psu_ini_parse_string(). */
static char* psu_ini_reader_string(char* str, int num, void* stream) {
    PsuIniStringContext* ctx = (PsuIniStringContext*)stream;
    const char* ctx_ptr = ctx->ptr;
    u32 ctx_num_left = ctx->num_left;
    char* strp = str;
    char c;

    if (ctx_num_left == 0 || num < 2)
        return 0;

    while (num > 1 && ctx_num_left != 0) {
        c = *ctx_ptr++;
        ctx_num_left--;
        *strp++ = c;
        if (c == '\n')
            break;
        num--;
    }

    *strp = '\0';
    ctx->ptr = ctx_ptr;
    ctx->num_left = ctx_num_left;
    return str;
}

