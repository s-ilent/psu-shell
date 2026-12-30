#include <stdint.h>
#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
typedef uint32_t u32;
typedef uint8_t u8;
typedef void* HANDLE;
#define WIN
#define __cdecl
#define COUNT(x) (sizeof(x) / sizeof(*(x)))
typedef int (*InputEnumCallback)(const void*, void*);
static int input_has_focus(HANDLE w)
{
    return 1;
}
static u32 GetModuleFileNameW(HANDLE m, unsigned short* p, u32 n)
{
    return 0;
}
static HANDLE LoadLibraryW(const unsigned short* p)
{
    return 0;
}
static HANDLE GetModuleHandleA(const char* n)
{
    return 0;
}
static int FreeLibrary(HANDLE h)
{
    return 1;
}
static int exists = 1, convert_ok = 1, add_ok = 1, missing_add = 0, loads = 0;
static const unsigned short expected[] = {'C', ':', '\\', 0x65e5, '\\', 'p', 's', 'u', '-', 'c', 'o',
                                          'n', 't', 'r',  'o',    'l',  'l', 'e', 'r', '-', 'm', 'a',
                                          'p', 'p', 'i',  'n',    'g',  's', '.', 't', 'x', 't', 0};
static u32 attr(const unsigned short* path)
{
    HOST_CHECK(!memcmp(path, expected, sizeof(expected)));
    return exists ? 0x80 : 0xffffffffu;
}
static int convert(u32 cp, u32 flags, const unsigned short* p, int n, char* out, int cap, const char* def, int* used)
{
    HOST_CHECK(cp == 65001 && flags == 0x80 && n == -1 && cap >= 64 && !def && !used &&
           !memcmp(p, expected, sizeof(expected)));
    if (!convert_ok)
        return 0;
    strcpy(out, "C:\\\xe6\x97\xa5\\psu-controller-mappings.txt");
    return (int)strlen(out) + 1;
}
static int add(const char* path)
{
    HOST_CHECK(!strcmp(path, "C:\\\xe6\x97\xa5\\psu-controller-mappings.txt"));
    loads++;
    return add_ok ? 2 : -1;
}
static void* GetProcAddress(HANDLE h, const char* n)
{
    if (!strcmp(n, "GetFileAttributesW"))
        return attr;
    if (!strcmp(n, "WideCharToMultiByte"))
        return convert;
    if (!strcmp(n, "SDL_AddGamepadMappingsFromFile") && !missing_add)
        return add;
    return 0;
}
static void* ca_allocate(u32 n)
{
    return malloc(n);
}
static void ca_release(void* p)
{
    free(p);
}
#include "../modules/modern_controller.inc"
int main(void)
{
    unsigned short p[128] = {'C', ':', '\\', 0x65e5, '\\', 0};
    HOST_CHECK(mc_load_mappings((void*)1, p, 5, 128) == 2 && loads == 1);
    exists = 0;
    HOST_CHECK(!mc_load_mappings((void*)1, p, 5, 128) && loads == 1);
    exists = 1;
    convert_ok = 0;
    HOST_CHECK(mc_load_mappings((void*)1, p, 5, 128) == -1 && loads == 1);
    convert_ok = 1;
    missing_add = 1;
    HOST_CHECK(mc_load_mappings((void*)1, p, 5, 128) == -1 && loads == 1);
    missing_add = 0;
    add_ok = 0;
    HOST_CHECK(mc_load_mappings((void*)1, p, 5, 128) == -1 && loads == 2);
    HOST_CHECK(mc_load_mappings((void*)1, p, 5, 12) == -1);
    puts("Unicode mapping path, absent database, conversion/export failure and SDL error PASS");
}
