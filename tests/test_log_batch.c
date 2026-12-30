#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t u32;
typedef void* HANDLE;
static char disk[65536], debug[65536], reference[65536];
static u32 disk_n, debug_n, opens, writes, closes, messages, last_error, fail_open, fail_write, short_write;
static u32 GetLastError(void)
{
    return last_error;
}
static void SetLastError(u32 v)
{
    last_error = v;
}
static void OutputDebugStringA(const char* s)
{
    u32 n = (u32)strlen(s);
    HOST_CHECK(debug_n + n <= sizeof debug);
    memcpy(debug + debug_n, s, n);
    debug_n += n;
    ++messages;
    last_error = 1;
}
static HANDLE CreateFileA(const char* name, u32 access, u32 share, void* sa, u32 disposition, u32 flags, HANDLE tmpl)
{
    HOST_CHECK(!strcmp(name, "psu-fix.log") && access == 4 && share == 3 && !sa && disposition == 4 && flags == 0x80 &&
           !tmpl);
    ++opens;
    last_error = 2;
    return fail_open ? (HANDLE)-1 : (HANDLE)1;
}
static int WriteFile(HANDLE h, const void* p, u32 n, u32* written, void* overlap)
{
    HOST_CHECK(h == (HANDLE)1 && !overlap);
    ++writes;
    last_error = 3;
    if (fail_write)
    {
        *written = 0;
        return 0;
    }
    if (short_write)
        n /= 2;
    HOST_CHECK(disk_n + n <= sizeof disk);
    memcpy(disk + disk_n, p, n);
    disk_n += n;
    *written = n;
    return 1;
}
static int CloseHandle(HANDLE h)
{
    HOST_CHECK(h == (HANDLE)1);
    ++closes;
    last_error = 4;
    return 1;
}
#include "../core/log.inc"
static void reset(void)
{
    disk_n = debug_n = opens = writes = closes = messages = 0;
    last_error = 0x12345678;
    fail_open = fail_write = short_write = 0;
}
static void fill(char* s, u32 n, u32 seed)
{
    for (u32 i = 0; i < n; i++)
        s[i] = (char)('A' + (i + seed) % 26);
}
static u32 run(u32 count, u32 length, u32 mode)
{
    LogBatch b;
    char line[4096];
    u32 size;
    b.used = 0;
    reset();
    for (u32 i = 0; i < count; i++)
    {
        u32 n = mode ? (i * 37 + length) % 3000 : length;
        fill(line, n, i);
        emit("highfps", line, line + n, sizeof line);
        HOST_CHECK(last_error == 0x12345678);
    }
    size = disk_n;
    HOST_CHECK(size <= sizeof reference && debug_n == size && !memcmp(disk, debug, size));
    memcpy(reference, disk, size);
    reset();
    for (u32 i = 0; i < count; i++)
    {
        u32 n = mode ? (i * 37 + length) % 3000 : length;
        fill(line, n, i);
        log_batch_line("highfps", &b, line, line + n, sizeof line);
        HOST_CHECK(b.used < LOG_BATCH_CAP && last_error == 0x12345678);
    }
    log_batch_flush(&b);
    HOST_CHECK(!b.used && last_error == 0x12345678);
    HOST_CHECK(disk_n == size && debug_n == size && !memcmp(disk, reference, size) && !memcmp(debug, reference, size));
    HOST_CHECK(opens == writes && writes == closes && closes == messages && opens <= count);
    return opens;
}
int main(void)
{
    HOST_CHECK(run(18, 100, 0) == 1);
    HOST_CHECK(run(18, 237, 0) == 3);
    HOST_CHECK(run(1, 0, 0) == 1);
    HOST_CHECK(run(1, 2045, 0) == 1);
    HOST_CHECK(run(2, 2046, 0) == 2);
    for (u32 i = 0; i < 1000; i++)
        run(1 + i % 19, i * 13 % 3000, 1);
    LogBatch b;
    char line[32];
    b.used = 0;
    reset();
    fill(line, 12, 0);
    log_batch_flush(&b);
    log_batch_line("ui", &b, line, line + 30, sizeof line);
    log_batch_line("ui", &b, line, line + 1, 2);
    HOST_CHECK(!b.used && !opens);
    log_batch_line("ui", &b, line, line + 12, sizeof line);
    fail_open = 1;
    log_batch_flush(&b);
    HOST_CHECK(!b.used && opens == 1 && !writes && !closes && debug_n == 19 && last_error == 0x12345678);
    reset();
    log_batch_line("ui", &b, line, line + 12, sizeof line);
    fail_write = 1;
    log_batch_flush(&b);
    HOST_CHECK(!b.used && opens == 1 && writes == 1 && closes == 1 && !disk_n && debug_n == 19 && last_error == 0x12345678);
    reset();
    log_batch_line("ui", &b, line, line + 12, sizeof line);
    short_write = 1;
    log_batch_flush(&b);
    HOST_CHECK(!b.used && disk_n == 9 && debug_n == 19 && last_error == 0x12345678);
    reset();
    log_batch_line("ui", &b, line, line + 12, sizeof line);
    log_batch_flush(&b);
    emit("ui", line, line + 12, sizeof line);
    HOST_CHECK(opens == 2 && disk_n == 38 && last_error == 0x12345678);
    puts("1005 byte-equivalent log batches; capacity, oversized lines, invalid inputs, failure and LastError PASS; 18 "
         "normal lines -> 1 append");
    return 0;
}
