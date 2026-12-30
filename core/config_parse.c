/* Startup settings parser and file reader. No native feature state or
   executable bindings; the caller publishes a validated result. */
#include "../modules/win32_abi.inc"
#include "controller_actions.h"
#include "controller_profiles.h"
#include "display_domain.h"
#include "config_parse.h"
#define COUNT(x) (sizeof(x) / sizeof((x)[0]))
#include "config_parse_impl.inc"

int psu_config_load(HANDLE dll, PsuStartupConfig* out, CaConfig* controller, CaProfiles* profiles,
                    CaAlloc allocate, CaFree release)
{
    unsigned short path[1024];
    static char buf[PSU_INI_CAP + 1];
    static const unsigned short filename[] = {'p', 's', 'u', '-', 'f', 'i', 'x', '.', 'i', 'n', 'i', 0};
    u32 n = GetModuleFileNameW(dll, path, COUNT(path)), i, got, total = 0;
    HANDLE h;
    int ok = 1;
    if (!n || n >= COUNT(path))
        return -1;
    while (n && path[n - 1] != '\\' && path[n - 1] != '/')
        n--;
    if (!n || n + COUNT(filename) > COUNT(path))
        return -1;
    for (i = 0; i < COUNT(filename); i++)
        path[n + i] = filename[i];
    h = CreateFileW(path, 0x80000000u, 1, 0, 3, 0x80, 0);
    if (h == (HANDLE)-1)
    {
        if (GetLastError() == 2 || GetLastError() == 3)
            return 0;
        return -1;
    }
    while (total < sizeof(buf))
    {
        if (!ReadFile(h, buf + total, sizeof(buf) - total, &got, 0))
        {
            ok = 0;
            break;
        }
        if (!got)
            break;
        total += got;
    }
    CloseHandle(h);
    return ok && total <= PSU_INI_CAP && psu_config_parse(buf, total, out, controller, profiles, allocate, release) ? 1 : -1;
}
