/* Resolve the system DirectInput factory outside DllMain. The game invokes
   this on its startup thread. The successful module reference is retained
   for process lifetime; unsuccessful export resolution releases it. */
typedef long(WIN* DI_CREATE)(HANDLE, u32, const void*, void**, void*);
static DI_CREATE system_dinput_factory(void)
{
    static DI_CREATE real;
    static const unsigned short suffix[] = {'\\', 'd', 'i', 'n', 'p', 'u', 't', '8', '.', 'd', 'l', 'l', 0};
    unsigned short path[1024];
    u32 n, i;
    HANDLE lib;
    if (real)
        return real;
    n = GetSystemDirectoryW(path, COUNT(path));
    if (!n || n >= COUNT(path) || COUNT(suffix) > COUNT(path) - n)
        return 0;
    for (i = 0; i < COUNT(suffix); i++)
        path[n + i] = suffix[i];
    lib = LoadLibraryW(path);
    if (!lib)
        return 0;
    real = (DI_CREATE)GetProcAddress(lib, "DirectInput8Create");
    if (!real)
        FreeLibrary(lib);
    return real;
}
