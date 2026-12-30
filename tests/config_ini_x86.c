typedef unsigned long u32;
typedef unsigned char u8;
typedef void* HANDLE;
#define COUNT(x) (sizeof(x) / sizeof(*(x)))
extern HANDLE __stdcall GetProcessHeap(void);
extern void* __stdcall HeapAlloc(HANDLE, u32, u32);
extern int __stdcall HeapFree(HANDLE, u32, void*);
extern u32 __stdcall GetModuleFileNameW(HANDLE, unsigned short*, u32);
extern HANDLE __stdcall CreateFileW(const unsigned short*, u32, u32, void*, u32, u32, HANDLE);
extern u32 __stdcall GetLastError(void);
extern int __stdcall ReadFile(HANDLE, void*, u32, u32*, void*);
extern int __stdcall CloseHandle(HANDLE);
#include "../core/config.inc"
int parse_test(const char* data, u32 len, u32* out)
{
    PsuStartupConfig values;
    if (!psu_config_parse(data, len, &values, &ca_config, &ca_profiles, ca_allocate, ca_release))
        return 0;
    publish_config(&values, out);
    return 1;
}
void load_test(HANDLE dll)
{
    read_config(dll);
}
