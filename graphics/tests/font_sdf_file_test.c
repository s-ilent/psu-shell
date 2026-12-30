#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
typedef uint32_t u32;
typedef uint8_t u8;
typedef void* HANDLE;
#define WIN
#define COUNT(x) (sizeof(x) / sizeof((x)[0]))
static u8 file[16 + 2 * (32 + 12544)];
static u32 length = 16 + 2 * (32 + 6400), pos, opened, allocs, fail, short_reads;
static const unsigned short expected[] = {'C', ':', '\\', 0x65e5, '\\', 'p', 's', 'u', '-',
                                          'f', 'o', 'n',  't',    '.',  's', 'd', 'f', 0};
static u32 seek(HANDLE f, u32 offset, void* hi, u32 method)
{
    HOST_CHECK(f == file && opened && !hi);
    if (fail == 4)
        return 0xffffffffu;
    pos = method == 2 ? length + offset : offset;
    return pos;
}
static u32 GetModuleFileNameW(HANDLE m, unsigned short* p, u32 cap)
{
    static const unsigned short name[] = {'C', ':', '\\', 0x65e5, '\\', 'd', 'i', 'n', 'p',
                                          'u', 't', '8',  '.',    'd',  'l', 'l', 0};
    if (fail == 1)
        return cap;
    HOST_CHECK(cap > COUNT(name));
    memcpy(p, name, sizeof name);
    return COUNT(name) - 1;
}
static HANDLE GetModuleHandleA(const char* s)
{
    HOST_CHECK(!strcmp(s, "kernel32.dll"));
    return (HANDLE)1;
}
static void* GetProcAddress(HANDLE m, const char* s)
{
    HOST_CHECK(m && (strcmp(s, "SetFilePointer") == 0));
    return fail == 2 ? 0 : (void*)seek;
}
static HANDLE CreateFileW(const unsigned short* p, u32 access, u32 share, void* sec, u32 mode, u32 attr,
                          HANDLE template)
{
    HOST_CHECK(!memcmp(p, expected, sizeof expected) && access == 0x80000000u && share == 1 && mode == 3);
    if (fail == 3)
        return (HANDLE)-1;
    HOST_CHECK(!opened);
    opened = 1;
    pos = 0;
    return file;
}
static int CloseHandle(HANDLE f)
{
    HOST_CHECK(f == file && opened == 1);
    opened = 0;
    return 1;
}
static int ReadFile(HANDLE f, void* p, u32 n, u32* got, void* o)
{
    HOST_CHECK(f == file && opened);
    if (fail == 5)
        return 0;
    if (pos > length)
    {
        *got = 0;
        return 1;
    }
    if (n > length - pos)
        n = length - pos;
    if (short_reads && n > 17)
        n = 17;
    memcpy(p, file + pos, n);
    pos += n;
    *got = n;
    return 1;
}
static HANDLE GetProcessHeap(void)
{
    return (HANDLE)1;
}
static void* HeapAlloc(HANDLE h, u32 flags, u32 n)
{
    if (fail == 6)
        return 0;
    allocs++;
    return malloc(n);
}
static int HeapFree(HANDLE h, u32 flags, void* p)
{
    HOST_CHECK(allocs);
    allocs--;
    free(p);
    return 1;
}
static void g_msg(const char* s)
{
    (void)s;
}
#include "font_sdf_pack.inc"
#include "font_sdf_file.inc"
int main(void)
{
    u8 header[] = {'P', 'S', 'U', 'S', 'D', 'F', '1', 0, 2, 0, 0, 0, 0, 25, 0, 0};
    u8 tile[6400];
    memcpy(file, header, 16);
    file[48] = 1;
    memset(file + 80, 42, 6400);
    memset(file + 6480, 199, 6400);
    short_reads = 1;
    HOST_CHECK(fs_pack_open((HANDLE)1) && fs_pack_count == 2 && opened == 1 && allocs == 1);
    HOST_CHECK(fs_pack_read_tile(0, tile) && tile[0] == 42 && tile[6399] == 42);
    HOST_CHECK(fs_pack_read_tile(1, tile) && tile[0] == 199 && tile[6399] == 199);
    HOST_CHECK(!fs_pack_read_tile(2, tile));
    HOST_CHECK(fs_pack_open((HANDLE)1) && opened == 1 && allocs == 1);
    fail = 5;
    HOST_CHECK(!fs_pack_read_tile(0, tile));
    fail = 0;
    fs_pack_close();
    HOST_CHECK(!opened && !allocs && !fs_pack_count);
    for (fail = 1; fail <= 6; fail++)
    {
        HOST_CHECK(!fs_pack_open((HANDLE)1));
        HOST_CHECK(!opened && !allocs && !fs_pack_count);
    }
    fail = 0;
    length--;
    HOST_CHECK(!fs_pack_open((HANDLE)1));
    length++;
    file[48] = 0;
    HOST_CHECK(!fs_pack_open((HANDLE)1));
    file[48] = 1;
    file[0] = 'x';
    HOST_CHECK(!fs_pack_open((HANDLE)1));
    HOST_CHECK(!opened && !allocs);
    /* Version 3 changes only the tile byte count and native identity prefix. */
    length = sizeof(file);
    memset(file, 0, sizeof file);
    header[6] = '3';
    header[12] = 0;
    header[13] = 49;
    memcpy(file, header, 16);
    file[48] = 1;
    memset(file + 80, 37, 12544);
    memset(file + 80 + 12544, 211, 12544);
    u8 wide[12544];
    HOST_CHECK(fs_pack_open((HANDLE)1) && fs_pack_version == 3 && fs_pack_count == 2);
    HOST_CHECK(fs_pack_read_tile(0, wide) && wide[0] == 37 && wide[12543] == 37);
    HOST_CHECK(fs_pack_read_tile(1, wide) && wide[0] == 211 && wide[12543] == 211);
    HOST_CHECK(!fs_pack_read_tile(2, wide));
    fs_pack_close();
    length--;
    HOST_CHECK(!fs_pack_open((HANDLE)1));
    length++;
    file[13] = 25;
    HOST_CHECK(!fs_pack_open((HANDLE)1));
    HOST_CHECK(!opened && !allocs);
    puts("file-backed pack: Unicode sibling path, short reads, reopen/close, malformed header/index/length, six "
         "injected API failures, tile bounds PASS");
    return 0;
}
