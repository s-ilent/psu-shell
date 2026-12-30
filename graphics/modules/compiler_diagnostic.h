#ifndef PSU_GRAPHICS_COMPILER_DIAGNOSTIC_H
#define PSU_GRAPHICS_COMPILER_DIAGNOSTIC_H

/* D3DCompile returns a sized blob, not a guaranteed C string. Keep the
   existing 700-byte diagnostic budget and reserve CRLF/NUL for g_emit. */
static void gp_compiler_diagnostic(void* error, const char* prefix)
{
    if (!error)
        return;

    const char* message = (const char*)GM(error, 3, GBPointer)(error);
    u32 size = GM(error, 4, GU0)(error);
    char line[800];
    char* end = line;
    const char* limit = line + sizeof(line) - 3;
    while (end < limit && *prefix)
        *end++ = *prefix++;
    for (u32 i = 0; message && i < size && i < 700 && end < limit && message[i]; ++i)
        *end++ = message[i];
    g_emit(line, end);
}

#endif
