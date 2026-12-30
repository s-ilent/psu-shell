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
#define WIN
#define COUNT(x) (sizeof(x) / sizeof((x)[0]))
static u32 last_error;
static unsigned logs, creates, queries, roots, lookups;
static long result;
static int produce;
static void* exported;
static const char* expected_lookup;
static char line[2304];
static u32 GetLastError(void)
{
    return last_error;
}
static void SetLastError(u32 v)
{
    last_error = v;
}
static HANDLE GetModuleHandleA(const char* s)
{
    return strcmp(s, "dsound.dll") == 0 ? (HANDLE)(uintptr_t)1 : (HANDLE)(uintptr_t)2;
}
static void* GetProcAddress(HANDLE h, const char* s)
{
    HOST_CHECK(h == (HANDLE)(uintptr_t)1);
    HOST_CHECK(s == expected_lookup ||
           ((uintptr_t)s > 65535 && (uintptr_t)expected_lookup > 65535 && !strcmp(s, expected_lookup)));
    ++lookups;
    return exported;
}
static u32 GetModuleFileNameA(HANDLE h, char* p, u32 n)
{
    const char* s = h == (HANDLE)(uintptr_t)1 ? "game/dsound.dll" : "game/dsoal-aldrv.dll";
    HOST_CHECK(strlen(s) < n);
    strcpy(p, s);
    return (u32)strlen(s);
}
static char* put(char* p, const char* end, const char* s)
{
    while (p < end && *s)
        *p++ = *s++;
    return p;
}
static char* hex(char* p, const char* end, u32 n)
{
    char b[16];
    snprintf(b, sizeof b, "0x%08x", n);
    return put(p, end, b);
}
static char* dec(char* p, const char* end, u32 n)
{
    char b[16];
    snprintf(b, sizeof b, "%u", n);
    return put(p, end, b);
}
static void emit(const char* area, char* p, char* end, u32 n)
{
    HOST_CHECK(end >= p && end < p + n && (size_t)(end - p) < sizeof(line));
    memcpy(line, p, (size_t)(end - p));
    line[end - p] = 0;
    ++logs;
    last_error = 456;
}
#define PSU_AUDIO_DIAG_HOST_TEST 1
#include "../modules/audio_diagnostics.inc"
static long create(void* self, const void* desc, void** out, void* outer)
{
    HOST_CHECK(self && desc && !outer);
    ++creates;
    last_error = 123;
    if (result >= 0)
        *out = produce ? self : 0;
    return result;
}
static long qi(void* self, const void* iid, void** out)
{
    HOST_CHECK(self && iid);
    ++queries;
    last_error = 321;
    if (result >= 0)
        *out = produce ? self : 0;
    return result;
}
static long root(const void* guid, void** out, void* outer)
{
    HOST_CHECK(!guid && !outer);
    ++roots;
    last_error = 987;
    if (result >= 0)
        *out = produce ? (void*)(uintptr_t)3 : 0;
    return result;
}
int main(void)
{
    void* vt[4] = {(void*)qi, 0, 0, (void*)create};
    void** self = vt;
    void* out = 0;
    u32 desc[9] = {36, 0x100b0};
    for (unsigned i = 0; i < 1000; ++i)
    {
        result = 0;
        produce = 1;
        HOST_CHECK(psu_audio_diag_create(&self, desc, &out, 0) == 0 && out == &self && last_error == 123);
        HOST_CHECK(psu_audio_diag_qi(&self, desc, &out) == 0 && out == &self && last_error == 321);
    }
    HOST_CHECK(logs == 2 && creates == 1000 && queries == 1000);
    result = -17;
    HOST_CHECK(psu_audio_diag_create(&self, desc, &out, 0) == -17 && last_error == 123);
    HOST_CHECK(psu_audio_diag_qi(&self, desc, &out) == -17 && last_error == 321);
    HOST_CHECK(logs == 4);
    result = 0;
    produce = 0;
    HOST_CHECK(psu_audio_diag_create(&self, desc, &out, 0) == 0 && !out);
    HOST_CHECK(psu_audio_diag_qi(&self, desc, &out) == 0 && !out);
    HOST_CHECK(logs == 4);
    desc[1] = 0x100e0;
    HOST_CHECK(psu_audio_diag_create(&self, desc, &out, 0) == 0 && logs == 4);
    void* slot = (void*)(uintptr_t)0x1234;
    const AudioDiagBackend profiles[] = {
        {&slot, (const char*)(uintptr_t)11, "DirectSoundCreate8", " ordinal11_matches_iat="},
        {&slot, "DirectSoundCreate", "DirectSoundCreate", " name_matches_iat="}};
    for (unsigned p = 0; p < COUNT(profiles); ++p)
    {
        const AudioDiagBackend* b = &profiles[p];
        expected_lookup = b->lookup;
        audio_diag_seen = 0;
        logs = lookups = 0;
        exported = slot;
        result = 0;
        produce = 1;
        for (unsigned i = 0; i < 1000; ++i)
            HOST_CHECK(audio_diag_root_forward(root, b, 0, &out, 0) == 0 && out == (void*)(uintptr_t)3 &&
                   last_error == 987);
        HOST_CHECK(logs == 1 && lookups == 1 && strstr(line, b->entry) && strstr(line, "matches_iat=1") &&
               strstr(line, "driver=game/dsoal-aldrv.dll"));
        result = -17;
        exported = (void*)(uintptr_t)0x5678;
        HOST_CHECK(audio_diag_root_forward(root, b, 0, &out, 0) == -17 && last_error == 987);
        HOST_CHECK(logs == 2 && lookups == 2 && strstr(line, "matches_iat=0"));
        result = 0;
        produce = 0;
        HOST_CHECK(audio_diag_root_forward(root, b, 0, &out, 0) == 0 && !out && last_error == 987);
        HOST_CHECK(logs == 2 && lookups == 2);
        audio_diag_seen = 0;
        slot = exported = 0;
        produce = 1;
        HOST_CHECK(audio_diag_root_forward(root, b, 0, &out, 0) == 0 && strstr(line, "matches_iat=0"));
        slot = (void*)(uintptr_t)0x1234;
    }
    printf("%u mock creates, %u QIs, %u roots, both factory lookup modes, bounded receipts and last-error PASS\n",
           creates, queries, roots);
}
