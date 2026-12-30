/* Standalone diagnostic: never installs or modifies a backend. */
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#define DIRECTSOUND_VERSION 0x0800
#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>
#include <stdio.h>
#include <wchar.h>
#include <math.h>
#include <stdint.h>
#include "../../core/audio_speakers.h"

_Static_assert(sizeof(void*) == 4, "AOTI needs x86");
_Static_assert(sizeof(DSBUFFERDESC) == 36, "native descriptor ABI");
static const GUID iid3d = {0x279afa86, 0x4981, 0x11ce, {0xa5, 0x21, 0, 0x20, 0xaf, 0x0b, 0xe5, 0x60}};
typedef HRESULT(WINAPI* create8_fn)(LPCGUID, LPDIRECTSOUND8*, LPUNKNOWN);
static unsigned failures;
static void receipt(const char* name, HRESULT hr, int required)
{
    printf("  %-28s 0x%08lx %s\n", name, (unsigned long)hr, SUCCEEDED(hr) ? "OK" : "FAIL");
    if (required && FAILED(hr))
        ++failures;
}
static WAVEFORMATEX pcm(WORD channels, DWORD rate)
{
    WAVEFORMATEX f = {0};
    f.wFormatTag = WAVE_FORMAT_PCM;
    f.nChannels = channels;
    f.nSamplesPerSec = rate;
    f.wBitsPerSample = 16;
    f.nBlockAlign = (WORD)(channels * 2);
    f.nAvgBytesPerSec = rate * f.nBlockAlign;
    return f;
}
static IDirectSoundBuffer* primary(IDirectSound8* ds, int modern)
{
    DWORD cfg = 0;
    HRESULT h = IDirectSound8_GetSpeakerConfig(ds, &cfg);
    receipt("GetSpeakerConfig", h, 0);
    printf("  raw=0x%08lx layout=%lu geometry=%lu corrected_channels=%u\n", (unsigned long)cfg,
           (unsigned long)(cfg & 0xff), (unsigned long)((cfg >> 16) & 0xff), psu_audio_speaker_channels(cfg, 1));
    DSBUFFERDESC d = {0};
    d.dwSize = sizeof(d);
    d.dwFlags = DSBCAPS_PRIMARYBUFFER;
    IDirectSoundBuffer* b = NULL;
    h = IDirectSound8_CreateSoundBuffer(ds, &d, &b, NULL);
    receipt("Create primary", h, 1);
    if (FAILED(h) || !b)
    {
        if (SUCCEEDED(h))
            ++failures;
        return NULL;
    }
    unsigned legacy = psu_audio_speaker_channels(cfg, 0);
    printf("  requested channels=%u (%s mapping)\n", modern ? psu_audio_speaker_channels(cfg, 1) : legacy,
           modern ? "modern" : "native");
    WAVEFORMATEX f = pcm((WORD)(modern ? psu_audio_speaker_channels(cfg, 1) : legacy), 48000);
    h = IDirectSoundBuffer_SetFormat(b, &f);
    receipt("SetFormat 48000", h, 0);
    unsigned char bytes[128] = {0};
    DWORD got = 0;
    h = IDirectSoundBuffer_GetFormat(b, (WAVEFORMATEX*)bytes, sizeof(bytes), &got);
    receipt("GetFormat", h, 0);
    if (SUCCEEDED(h) && got >= 16)
    {
        WAVEFORMATEX* a = (WAVEFORMATEX*)bytes;
        printf("  primary reported: tag=%u channels=%u rate=%lu bits=%u bytes=%lu\n", a->wFormatTag, a->nChannels,
               (unsigned long)a->nSamplesPerSec, a->wBitsPerSample, (unsigned long)got);
        if (a->nSamplesPerSec != 48000)
        {
            f = pcm(f.nChannels, 44100);
            receipt("SetFormat 44100 fallback", IDirectSoundBuffer_SetFormat(b, &f), 0);
        }
    }
    return b; /* native root keeps its primary buffer alive until shutdown */
}
static void tone(void* ptr, DWORD bytes, DWORD* frame, WORD channels, int audible)
{
    int16_t* s = (int16_t*)ptr;
    for (DWORD i = 0; i < bytes / (channels * 2); ++i, ++*frame)
    {
        double v = audible ? 1800.0 * sin(2.0 * 3.141592653589793 * 440.0 * (*frame) / 48000.0) : 0;
        for (WORD c = 0; c < channels; ++c)
            *s++ = (int16_t)v;
    }
}
static void secondary(IDirectSound8* ds, DWORD mode, int focus, int spatial, int listen)
{
    int required = mode == 0 && focus == 0; /* default mode only is baseline gate */
    WAVEFORMATEX f = pcm(spatial ? 1 : 2, 48000);
    DSBUFFERDESC d = {0};
    d.dwSize = sizeof(d);
    d.dwFlags = mode | (focus ? 0x8000 : 0) | (spatial ? 0x100b0 : 0x100e0);
    d.dwBufferBytes = f.nAvgBytesPerSec / 2;
    d.lpwfxFormat = &f;
    printf("case flags=0x%08lx channels=%u\n", (unsigned long)d.dwFlags, f.nChannels);
    IDirectSoundBuffer* b = NULL;
    IDirectSound3DBuffer* s = NULL;
    HRESULT h = IDirectSound8_CreateSoundBuffer(ds, &d, &b, NULL);
    receipt("Create secondary", h, required);
    if (FAILED(h) || !b)
    {
        if (SUCCEEDED(h))
            ++failures;
        return;
    }
    if (spatial)
    {
        h = IDirectSoundBuffer_QueryInterface(b, &iid3d, (void**)&s);
        receipt("Query 3D buffer", h, required);
        if (SUCCEEDED(h) && !s && required)
            ++failures;
        if (SUCCEEDED(h) && s)
        {
            DS3DBUFFER p = {0};
            p.dwSize = sizeof(p);
            p.vPosition.z = 2;
            p.dwInsideConeAngle = p.dwOutsideConeAngle = 360;
            p.vConeOrientation.z = 1;
            p.flMinDistance = 1;
            p.flMaxDistance = 1e9f;
            p.dwMode = DS3DMODE_NORMAL;
            receipt("SetAllParameters", IDirectSound3DBuffer_SetAllParameters(s, &p, DS3D_IMMEDIATE), required);
        }
    }
    void *p1 = NULL, *p2 = NULL;
    DWORD n1 = 0, n2 = 0, frame = 0;
    h = IDirectSoundBuffer_Lock(b, 0, d.dwBufferBytes, &p1, &n1, &p2, &n2, 0);
    receipt("Lock", h, required);
    if (SUCCEEDED(h))
    {
        tone(p1, n1, &frame, f.nChannels, listen);
        if (p2)
            tone(p2, n2, &frame, f.nChannels, listen);
        h = IDirectSoundBuffer_Unlock(b, p1, n1, p2, n2);
        receipt("Unlock", h, required);
    }
    if (SUCCEEDED(h))
    {
        receipt("SetVolume -602", IDirectSoundBuffer_SetVolume(b, -602), required);
        LONG actual = 0;
        h = IDirectSoundBuffer_GetVolume(b, &actual);
        receipt("GetVolume", h, required);
        printf("  readback=%ld\n", (long)actual);
        if (required && SUCCEEDED(h) && actual != -602)
            ++failures;
        receipt("SetVolume 0", IDirectSoundBuffer_SetVolume(b, 0), required);
        h = IDirectSoundBuffer_Play(b, 0, 0, DSBPLAY_LOOPING);
        receipt("Play", h, required);
        if (SUCCEEDED(h))
        {
            DWORD before = 0, after = 0, write = 0;
            HRESULT a = IDirectSoundBuffer_GetCurrentPosition(b, &before, &write);
            Sleep(120);
            HRESULT z = IDirectSoundBuffer_GetCurrentPosition(b, &after, &write);
            receipt("GetCurrentPosition before", a, required);
            receipt("GetCurrentPosition after", z, required);
            printf("  cursor=%lu -> %lu\n", (unsigned long)before, (unsigned long)after);
            if (required && SUCCEEDED(a) && SUCCEEDED(z) && before == after)
            {
                puts("  FAIL: playback cursor did not advance");
                ++failures;
            }
            if (s)
            {
                const float pos[][3] = {{-2, 0, 0}, {2, 0, 0}, {0, 0, -2}, {0, 2, 0}, {0, 0, 2}};
                for (unsigned i = 0; i < 5; ++i)
                {
                    printf("  source=(%.0f,%.0f,%.0f)\n", pos[i][0], pos[i][1], pos[i][2]);
                    fflush(stdout);
                    receipt("SetPosition",
                            IDirectSound3DBuffer_SetPosition(s, pos[i][0], pos[i][1], pos[i][2], DS3D_IMMEDIATE),
                            required);
                    if (listen)
                        Sleep(900);
                }
            }
            receipt("Stop", IDirectSoundBuffer_Stop(b), required);
        }
    }
    if (s)
        IDirectSound3DBuffer_Release(s);
    IDirectSoundBuffer_Release(b);
}
/* A bounded pressure test: simultaneous ordinary and spatial buffers, then
   release in reverse order. No user audio files or game state. */
static void pressure(IDirectSound8* ds)
{
    IDirectSoundBuffer* bank[32] = {0};
    unsigned created = 0, playing = 0, progressing = 0;
    DWORD before[32] = {0};
    for (unsigned i = 0; i < 32; ++i)
    {
        WAVEFORMATEX f = pcm(i & 1 ? 1 : 2, 48000);
        DSBUFFERDESC d = {0};
        d.dwSize = sizeof(d);
        d.dwFlags = i & 1 ? 0x100b0 : 0x100e0;
        d.dwBufferBytes = f.nAvgBytesPerSec / 2;
        d.lpwfxFormat = &f;
        HRESULT h = IDirectSound8_CreateSoundBuffer(ds, &d, &bank[i], NULL);
        if (FAILED(h) || !bank[i])
        {
            receipt("pressure create", h, 0);
            continue;
        }
        ++created;
        void *a = NULL, *b = NULL;
        DWORD na = 0, nb = 0;
        h = IDirectSoundBuffer_Lock(bank[i], 0, d.dwBufferBytes, &a, &na, &b, &nb, 0);
        if (FAILED(h))
        {
            receipt("pressure lock", h, 0);
            continue;
        }
        ZeroMemory(a, na);
        if (b)
            ZeroMemory(b, nb);
        h = IDirectSoundBuffer_Unlock(bank[i], a, na, b, nb);
        if (FAILED(h))
        {
            receipt("pressure unlock", h, 0);
            continue;
        }
        h = IDirectSoundBuffer_Play(bank[i], 0, 0, DSBPLAY_LOOPING);
        if (FAILED(h))
        {
            receipt("pressure play", h, 0);
            continue;
        }
        ++playing;
        if (FAILED(IDirectSoundBuffer_GetCurrentPosition(bank[i], &before[i], NULL)))
            before[i] = UINT32_MAX;
    }
    Sleep(120);
    for (unsigned i = 0; i < 32; ++i)
        if (bank[i])
        {
            DWORD after = 0, status = 0;
            if (SUCCEEDED(IDirectSoundBuffer_GetStatus(bank[i], &status)) && (status & DSBSTATUS_PLAYING) &&
                before[i] != UINT32_MAX && SUCCEEDED(IDirectSoundBuffer_GetCurrentPosition(bank[i], &after, NULL)) &&
                after != before[i])
                ++progressing;
        }
    for (unsigned i = 32; i > 0; --i)
        if (bank[i - 1])
        {
            IDirectSoundBuffer_Stop(bank[i - 1]);
            IDirectSoundBuffer_Release(bank[i - 1]);
        }
    printf("pressure: created=%u/32 playing=%u/32 progressing=%u/32 (diagnostic)\n", created, playing, progressing);
}
/* A single looping, two-half buffer. Refill only the half the play cursor
   has just left, with a write-cursor guard. Silent PCM, bounded duration. */
static void streaming(IDirectSound8* ds)
{
    WAVEFORMATEX f = pcm(2, 48000);
    DSBUFFERDESC d = {0};
    d.dwSize = sizeof(d);
    d.dwFlags = 0x100e0;
    d.dwBufferBytes = f.nAvgBytesPerSec / 2;
    d.lpwfxFormat = &f;
    IDirectSoundBuffer* b = NULL;
    HRESULT h = IDirectSound8_CreateSoundBuffer(ds, &d, &b, NULL);
    receipt("stream create", h, 0);
    if (FAILED(h) || !b)
        return;
    void *a = NULL, *z = NULL;
    DWORD na = 0, nz = 0;
    h = IDirectSoundBuffer_Lock(b, 0, d.dwBufferBytes, &a, &na, &z, &nz, 0);
    if (FAILED(h))
    {
        receipt("stream initial lock", h, 0);
        goto done;
    }
    ZeroMemory(a, na);
    if (z)
        ZeroMemory(z, nz);
    h = IDirectSoundBuffer_Unlock(b, a, na, z, nz);
    if (FAILED(h))
    {
        receipt("stream initial unlock", h, 0);
        goto done;
    }
    h = IDirectSoundBuffer_Play(b, 0, 0, DSBPLAY_LOOPING);
    receipt("stream play", h, 0);
    if (FAILED(h))
        goto done;
    unsigned transitions = 0, refills = 0, skips = 0, errors = 0;
    DWORD last = 0, half = d.dwBufferBytes / 2;
    ULONGLONG deadline = GetTickCount64() + 3000;
    while (GetTickCount64() < deadline)
    {
        DWORD play = 0, write = 0;
        Sleep(15);
        h = IDirectSoundBuffer_GetCurrentPosition(b, &play, &write);
        if (FAILED(h))
        {
            ++errors;
            continue;
        }
        DWORD current = play / half;
        if (current == last)
            continue;
        ++transitions;
        /* If the write cursor is already in the old half, do not write there. */
        if (write / half == last)
        {
            ++skips;
            last = current;
            continue;
        }
        a = z = NULL;
        na = nz = 0;
        h = IDirectSoundBuffer_Lock(b, last * half, half, &a, &na, &z, &nz, 0);
        if (SUCCEEDED(h))
        {
            ZeroMemory(a, na);
            if (z)
                ZeroMemory(z, nz);
            h = IDirectSoundBuffer_Unlock(b, a, na, z, nz);
            if (SUCCEEDED(h))
                ++refills;
            else
                ++errors;
        }
        else
            ++errors;
        last = current;
    }
    printf("stream 3s: half_transitions=%u refills=%u skipped=%u errors=%u (diagnostic)\n", transitions, refills, skips,
           errors);
    IDirectSoundBuffer_Stop(b);
done:
    IDirectSoundBuffer_Release(b);
}
int wmain(int argc, wchar_t** argv)
{
    int local = 0, listen = 0, modern = 0, stress = 0;
    for (int i = 1; i < argc; i++)
    {
        if (!wcscmp(argv[i], L"--local"))
            local = 1;
        else if (!wcscmp(argv[i], L"--listen"))
            listen = 1;
        else if (!wcscmp(argv[i], L"--modern-speakers"))
            modern = 1;
        else if (!wcscmp(argv[i], L"--stress"))
            stress = 1;
        else
        {
            puts("Usage: PSUAudioProbe.exe [--local] [--listen] [--modern-speakers] [--stress]");
            return 2;
        }
    }
    wchar_t wanted[32768], loaded[32768];
    HMODULE mod;
    if (local)
    {
        DWORD n = GetModuleFileNameW(NULL, wanted, 32768);
        if (!n || n >= 32768)
            return 2;
        wchar_t* slash = wcsrchr(wanted, L'\\');
        if (!slash || slash - wanted > 32750)
            return 2;
        wcscpy(slash + 1, L"dsound.dll");
        mod = LoadLibraryExW(wanted, NULL, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
    }
    else
        mod = LoadLibraryExW(L"dsound.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!mod)
    {
        printf("LoadLibraryEx failed: %lu\n", (unsigned long)GetLastError());
        return 2;
    }
    DWORD n = GetModuleFileNameW(mod, loaded, 32768);
    if (!n || n >= 32768 || (local && _wcsicmp(wanted, loaded)))
    {
        puts("Unexpected loaded module path");
        FreeLibrary(mod);
        return 2;
    }
    printf("Loaded: %ls\n", loaded);
    FARPROC ordinal = GetProcAddress(mod, MAKEINTRESOURCEA(11)), named = GetProcAddress(mod, "DirectSoundCreate8");
    printf("ordinal11=%s named=%s same=%s\n", ordinal ? "yes" : "no", named ? "yes" : "no",
           ordinal == named ? "yes" : "no");
    if (!ordinal || !named || ordinal != named)
    {
        FreeLibrary(mod);
        return 2;
    }
    HWND wnd = CreateWindowExW(0, L"STATIC", L"PSU audio probe", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 100, 100, 360, 100,
                               NULL, NULL, GetModuleHandleW(NULL), NULL);
    if (!wnd)
    {
        FreeLibrary(mod);
        return 2;
    }
    IDirectSound8* ds = NULL;
    HRESULT h = ((create8_fn)ordinal)(NULL, &ds, NULL);
    receipt("DirectSoundCreate8", h, 1);
    if (SUCCEEDED(h) && ds)
    {
        h = IDirectSound8_SetCooperativeLevel(ds, wnd, DSSCL_PRIORITY);
        receipt("SetCooperativeLevel", h, 1);
        if (SUCCEEDED(h))
        {
            IDirectSoundBuffer* pb = primary(ds, modern);
            DWORD modes[] = {0, 0x40000, 2, 4};
            for (unsigned i = 0; i < 4; i++)
                for (int focus = 0; focus < 2; focus++)
                    for (int spatial = 0; spatial < 2; spatial++)
                        secondary(ds, modes[i], focus, spatial, listen && i == 0 && focus == 0);
            if (stress)
            {
                pressure(ds);
                streaming(ds);
            }
            if (pb)
                IDirectSoundBuffer_Release(pb);
        }
        HMODULE al = GetModuleHandleW(L"dsoal-aldrv.dll");
        if (al && GetModuleFileNameW(al, loaded, 32768))
            printf("OpenAL dependency: %ls\n", loaded);
        IDirectSound8_Release(ds);
    }
    if (SUCCEEDED(h) && !ds)
        ++failures;
    DestroyWindow(wnd);
    FreeLibrary(mod);
    printf("Required failures: %u\n", failures);
    return failures ? 1 : 0;
}
