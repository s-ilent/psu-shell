/* Startup/first-result receipts only. No additional device, QI or library load. */
#include "../profiles/audio_diagnostics.h"
#include "../profiles/audio_diagnostics_online.h"
typedef long(WIN* AudioDiagRoot)(const void*, void**, void*);
typedef long(WIN* AudioDiagCreate)(void*, const void*, void**, void*);
typedef long(WIN* AudioDiagQI)(void*, const void*, void**);
typedef struct
{
    void* volatile* iat;
    const char *lookup, *entry, *match_label;
} AudioDiagBackend;
static unsigned audio_diag_seen;
static int audio_diag_first(unsigned category, long hr, int output)
{
    unsigned bit = 1u << (category * 2u + (hr < 0 || !output));
    return !(__atomic_fetch_or(&audio_diag_seen, bit, __ATOMIC_RELAXED) & bit);
}
static char* audio_diag_module(char* p, const char* end, const char* label, HANDLE module)
{
    char path[1024];
    u32 n;
    p = put(p, end, label);
    if (!module)
        return put(p, end, "not-loaded");
    n = GetModuleFileNameA(module, path, COUNT(path));
    if (!n || n >= COUNT(path))
        return put(p, end, "unavailable/truncated");
    return put(p, end, path);
}
static void audio_diag_receipt(unsigned category, long hr, int output, u32 flags, const AudioDiagBackend* backend)
{
    if (audio_diag_first(category, hr, output))
    {
        u32 saved = GetLastError();
        char line[2304], *p = line;
        const char* end = line + sizeof(line) - 3;
        p = put(p, end, category == 0 ? "audio root" : category == 1 ? "audio spatial buffer" : "audio 3D interface");
        p = put(p, end, " hr=");
        p = hex(p, end, (u32)hr);
        p = put(p, end, " output=");
        p = dec(p, end, (u32)output);
        if (category == 0 && backend)
        {
            HANDLE ds = GetModuleHandleA("dsound.dll"), al = GetModuleHandleA("dsoal-aldrv.dll");
            void* target = *backend->iat;
            void* exported = ds ? GetProcAddress(ds, backend->lookup) : 0;
            p = put(p, end, " entry=");
            p = put(p, end, backend->entry);
            p = put(p, end, backend->match_label);
            p = dec(p, end, target && exported == target);
            p = audio_diag_module(p, end, " dsound=", ds);
            p = audio_diag_module(p, end, " driver=", al);
        }
        else if (category == 1)
        {
            p = put(p, end, " flags=");
            p = hex(p, end, flags);
        }
        emit("audio", line, p, sizeof(line));
        SetLastError(saved);
    }
}
static long audio_diag_root_forward(AudioDiagRoot native, const AudioDiagBackend* backend, const void* guid, void** out,
                                    void* outer)
{
    long hr = native(guid, out, outer);
    audio_diag_receipt(0, hr, hr >= 0 && out && *out, 0, backend);
    return hr;
}
static long WIN hook_audio_diag_root(const void* guid, void** out, void* outer)
{
    static const AudioDiagBackend backend = {(void* volatile*)(uintptr_t)PSU_AUDIO_DIAG_ROOT_IAT,
                                             (const char*)(uintptr_t)11, "DirectSoundCreate8",
                                             " ordinal11_matches_iat="};
    return audio_diag_root_forward((AudioDiagRoot)(uintptr_t)PSU_AUDIO_DIAG_ROOT_NATIVE, &backend, guid, out, outer);
}
#ifdef PSU_ENABLE_ONLINE_SPATIAL
static long WIN hook_online_audio_diag_root(const void* guid, void** out, void* outer)
{
    static const AudioDiagBackend backend = {(void* volatile*)(uintptr_t)PSU_ONLINE_DIAG_ROOT_IAT, "DirectSoundCreate",
                                             "DirectSoundCreate", " name_matches_iat="};
    return audio_diag_root_forward((AudioDiagRoot)(uintptr_t)PSU_ONLINE_DIAG_ROOT_NATIVE, &backend, guid, out, outer);
}
#endif
__attribute__((noinline, used)) long WIN psu_audio_diag_create(void* self, const void* desc, void** out, void* outer)
{
    u32 flags = ((const u32*)desc)[1];
    long hr = ((AudioDiagCreate)(*(void***)self)[3])(self, desc, out, outer);
    if (flags & 0x10u)
        audio_diag_receipt(1, hr, hr >= 0 && out && *out, flags, 0);
    return hr;
}
__attribute__((noinline, used)) long WIN psu_audio_diag_qi(void* self, const void* iid, void** out)
{
    long hr = ((AudioDiagQI)(*(void***)self)[0])(self, iid, out);
    audio_diag_receipt(2, hr, hr >= 0 && out && *out, 0, 0);
    return hr;
}
#ifndef PSU_AUDIO_DIAG_HOST_TEST
#define AUDIO_DIAG_STRING_(x) #x
#define AUDIO_DIAG_STRING(x) AUDIO_DIAG_STRING_(x)
/* Original outer and output arguments already on stack; copy them, reconstruct
   descriptor pointer, forward stdcall, then consume the two original args. */
__attribute__((naked, noinline, used)) static void hook_audio_diag_create(void)
{
    __asm__ volatile("leal 0x10(%esp),%edx\n\tpushl 8(%esp)\n\tpushl 8(%esp)\n\tpushl %edx\n\tpushl %eax\n\tcalll "
                     "\"_psu_audio_diag_create@16\"\n\tretl $8");
}
/* Both profiles use the same ABI, but their IID pointers differ. */
#define AUDIO_DIAG_QI_THUNK(name, iid)                                                                                 \
    __attribute__((naked, noinline, used)) static void name(void)                                                      \
    {                                                                                                                  \
        __asm__ volatile("pushl 4(%esp)\n\tpushl $" AUDIO_DIAG_STRING(                                                 \
            iid) "\n\tpushl %eax\n\tcalll \"_psu_audio_diag_qi@12\"\n\tretl $4");                                      \
    }
AUDIO_DIAG_QI_THUNK(hook_audio_diag_qi, PSU_AUDIO_DIAG_IID)
#ifdef PSU_ENABLE_ONLINE_SPATIAL
AUDIO_DIAG_QI_THUNK(hook_online_audio_diag_qi, PSU_ONLINE_DIAG_IID)
#endif
#undef AUDIO_DIAG_QI_THUNK
#undef AUDIO_DIAG_STRING
#undef AUDIO_DIAG_STRING_
#endif
