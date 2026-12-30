/* PSU UI diagnostic proxy, x86 Windows. No runtime libraries required. */
typedef unsigned char u8;
typedef unsigned long u32;
typedef int BOOL;
typedef void* HANDLE;
#define WIN __stdcall
#define API __declspec(dllimport)
API HANDLE WIN GetModuleHandleA(const char*);
API BOOL WIN VirtualProtect(void*, u32, u32, u32*);
API BOOL WIN FlushInstructionCache(HANDLE, const void*, u32);
API HANDLE WIN GetCurrentProcess(void);
API void WIN OutputDebugStringA(const char*);
API u32 WIN GetSystemDirectoryA(char*, u32);
API HANDLE WIN LoadLibraryA(const char*);
API void* WIN GetProcAddress(HANDLE, const char*);
API HANDLE WIN CreateFileA(const char*, u32, u32, void*, u32, u32, HANDLE);
API BOOL WIN WriteFile(HANDLE, const void*, u32, u32*, void*);
API BOOL WIN CloseHandle(HANDLE);
API BOOL WIN DisableThreadLibraryCalls(HANDLE);
API u32 WIN GetLastError(void);
API void WIN SetLastError(u32);
API HANDLE WIN GetProcessHeap(void);
API void* WIN HeapAlloc(HANDLE, u32, u32);
API BOOL WIN HeapFree(HANDLE, u32, void*);

API u32 WIN GetModuleFileNameW(HANDLE, unsigned short*, u32);
API HANDLE WIN CreateFileW(const unsigned short*, u32, u32, void*, u32, u32, HANDLE);
API BOOL WIN ReadFile(HANDLE, void*, u32, u32*, void*);

API u32 WIN GetSystemDirectoryW(unsigned short*, u32);
API HANDLE WIN LoadLibraryW(const unsigned short*);
API BOOL WIN FreeLibrary(HANDLE);

API u32 WIN GetModuleFileNameA(HANDLE, char*, u32);
API BOOL WIN DeleteFileA(const char*);
API BOOL WIN CreateDirectoryA(const char*, void*);
API void WIN GetLocalTime(void*);
API BOOL WIN MoveFileA(const char*, const char*);
API u32 WIN GetCurrentProcessId(void);
