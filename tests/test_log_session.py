"""Exercise the real per-session log path, rotation, header and area prefix on host.
No Windows game or file-sharing semantics are simulated beyond the mock API."""
from _repo import ROOT as _REPO_ROOT
from pathlib import Path
import os
import subprocess
import tempfile

ROOT = _REPO_ROOT

source = r'''
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
typedef uint32_t u32;
typedef void* HANDLE;
#define WIN
#define PSU_BUILD_COMMIT "abc1234"
#define PSU_PROFILE_NAME "aoti-offline-reference"
#define FORCE_PROFILE "unified"
static char module_file[512];
static u32 last_error, fail_move, pid_value;
static unsigned short now_values[8];
static FILE* open_files[8];
static unsigned char file_used[8];
static unsigned writes, closes;
static u32 GetLastError(void) { return last_error; }
static void SetLastError(u32 e) { last_error = e; }
static void OutputDebugStringA(const char* s) { (void)s; }
static void GetLocalTime(void* p)
{
    unsigned short* s = p;
    for (int i = 0; i < 8; i++)
        s[i] = now_values[i];
}
static u32 GetCurrentProcessId(void) { return pid_value; }
static u32 GetModuleFileNameA(HANDLE h, char* out, u32 cap)
{
    u32 n = (u32)strlen(module_file);
    (void)h;
    if (!n || n >= cap)
        return 0;
    memcpy(out, module_file, n + 1);
    return n;
}
static int CloseHandle(HANDLE h)
{
    FILE* f = (FILE*)h;
    for (int i = 0; i < 8; i++)
        if (file_used[i] && open_files[i] == f)
        {
            fclose(f);
            file_used[i] = 0;
            closes++;
            return 1;
        }
    return 0;
}
static HANDLE CreateFileA(const char* name, u32 access, u32 share, void* sa, u32 disp, u32 flags, HANDLE tmpl)
{
    (void)share;
    (void)sa;
    (void)flags;
    (void)tmpl;
    if (access == 0)
    {
        FILE* f = fopen(name, "rb");
        if (!f)
        {
            last_error = 2;
            return (HANDLE)-1;
        }
        fclose(f);
        return (HANDLE)1;
    }
    if (disp == 4)
    {
        FILE* f = fopen(name, "ab");
        if (!f)
            return (HANDLE)-1;
        for (int i = 0; i < 8; i++)
            if (!file_used[i])
            {
                file_used[i] = 1;
                open_files[i] = f;
                return f;
            }
        fclose(f);
        return (HANDLE)-1;
    }
    return (HANDLE)-1;
}
static int WriteFile(HANDLE h, const void* p, u32 n, u32* out, void* ov)
{
    FILE* f = (FILE*)h;
    (void)ov;
    if (fwrite(p, 1, n, f) != n)
    {
        *out = 0;
        return 0;
    }
    *out = n;
    writes++;
    return 1;
}
static int MoveFileA(const char* from, const char* to)
{
    if (fail_move)
    {
        last_error = 32;
        return 0;
    }
    return rename(from, to) == 0;
}
#include "<LOG_INC>"
#include "<LOG_SESSION_INC>"
'''

body = r'''
static void read_all(const char* path, char* out, size_t cap)
{
    FILE* f = fopen(path, "rb");
    HOST_CHECK(f != NULL);
    size_t n = fread(out, 1, cap - 1, f);
    fclose(f);
    out[n] = 0;
}
static void write_old(const char* path, const char* text)
{
    FILE* f = fopen(path, "wb");
    HOST_CHECK(f != NULL);
    fputs(text, f);
    fclose(f);
}
/* SYSTEMTIME has eight unsigned-short fields. */
typedef struct { unsigned short y, mo, dow, d, h, mi, s, ms; } ST;
static void set_now(u32 y, u32 mo, u32 d, u32 h, u32 mi, u32 s, u32 pid)
{
    ST st;
    st.y = (unsigned short)y; st.mo = (unsigned short)mo; st.dow = 0; st.d = (unsigned short)d;
    st.h = (unsigned short)h; st.mi = (unsigned short)mi; st.s = (unsigned short)s; st.ms = 0;
    memcpy(now_values, &st, sizeof(st));
    pid_value = pid;
}
int main(int argc, char** argv)
{
    char path[700], arch[700], text[4096];
    HOST_CHECK(argc == 2);
    snprintf(module_file, sizeof module_file, "%s/dinput8.dll", argv[1]);
    snprintf(path, sizeof path, "%s/psu-fix.log", argv[1]);

    /* First launch: no existing log, direct psu-fix.log with identity header. */
    set_now(2026, 12, 16, 11, 6, 3, 1234);
    last_error = 0x12345678;
    log_session_open((HANDLE)1);
    HOST_CHECK(last_error == 0x12345678);
    HOST_CHECK(!strcmp(log_current_path(), path));
    read_all(path, text, sizeof text);
    HOST_CHECK(strstr(text, "[session] session begin id=20261216-110603-1234 time=20261216-110603") != NULL);
    HOST_CHECK(strstr(text, " build=aoti-offline-reference profile=unified commit=abc1234 ") != NULL);
    HOST_CHECK(strstr(text, module_file) != NULL);
    {
        char l1[64], *p = l1;
        p = put(p, l1 + sizeof l1 - 3, "screen call=0x1");
        emit("ui", l1, p, sizeof l1);
        p = l1;
        p = put(p, l1 + sizeof l1 - 3, "highfps rate=120");
        emit("highfps", l1, p, sizeof l1);
    }
    read_all(path, text, sizeof text);
    HOST_CHECK(strstr(text, "\r\n[ui] screen call=0x1\r\n") != NULL);
    HOST_CHECK(strstr(text, "\r\n[highfps] highfps rate=120\r\n") != NULL);

    /* Second launch: prior psu-fix.log archived, fresh file starts with only
       the new session header. */
    set_now(2026, 12, 17, 1, 2, 3, 2345);
    log_session_open((HANDLE)1);
    snprintf(arch, sizeof arch, "%s/psu-fix-20261217-010203-2345.log", argv[1]);
    read_all(arch, text, sizeof text);
    HOST_CHECK(strstr(text, "session begin id=20261216-110603-1234") != NULL);
    HOST_CHECK(strstr(text, "[ui] screen call=0x1") != NULL);
    read_all(path, text, sizeof text);
    HOST_CHECK(strstr(text, "session begin id=20261217-010203-2345") != NULL);
    HOST_CHECK(strstr(text, "screen call=0x1") == NULL);
    HOST_CHECK(strstr(text, "[highfps]") == NULL);

    /* Blocked move: old file stays intact; this session uses a fresh unique
       name instead of appending to the old session. */
    write_old(path, "old session sentinel\r\n");
    fail_move = 1;
    set_now(2026, 12, 18, 2, 3, 4, 3456);
    log_session_open((HANDLE)1);
    snprintf(arch, sizeof arch, "%s/psu-fix-20261218-020304-3456.log", argv[1]);
    HOST_CHECK(!strcmp(log_current_path(), arch));
    read_all(path, text, sizeof text);
    HOST_CHECK(!strcmp(text, "old session sentinel\r\n"));
    read_all(arch, text, sizeof text);
    HOST_CHECK(strstr(text, "session begin id=20261218-020304-3456") != NULL);
    /* Writing now appends only to the fresh session file. */
    {
        char l1[64], *p = l1;
        p = put(p, l1 + sizeof l1 - 3, "after blocked move");
        emit("ui", l1, p, sizeof l1);
    }
    read_all(arch, text, sizeof text);
    HOST_CHECK(strstr(text, "[ui] after blocked move") != NULL);
    read_all(path, text, sizeof text);
    HOST_CHECK(!strcmp(text, "old session sentinel\r\n"));

    /* No module path: bounded fallback stays deterministic and does not fail. */
    module_file[0] = 0;
    log_session_open((HANDLE)1);
    HOST_CHECK(!strcmp(log_current_path(), "psu-fix.log"));
    HOST_CHECK(writes >= 3 && closes >= 3);
    puts("per-session log path, archive rotation, blocked-move split, session header and area prefix PASS");
    return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
    p = Path(d)
    c = p / 'session.c'
    c.write_text(source.replace('<LOG_INC>', str(ROOT / 'core/log.inc')).replace('<LOG_SESSION_INC>', str(ROOT / 'core/log_session.inc')) + body)
    exe = p / 'session'
    subprocess.run(['cc', '-O1', '-g', '-fsanitize=address,undefined', str(c), '-o', str(exe)], check=True)
    gamedir = p / 'game'
    gamedir.mkdir()
    # The final no-module-path fallback is relative to the working directory;
    # run inside the temporary game directory so no repository file is created.
    subprocess.run([str(exe), str(gamedir)], check=True, cwd=gamedir)
