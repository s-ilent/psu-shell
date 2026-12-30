#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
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
#define HOST_TEST
#include "../core/config.inc"
static u32 flags;
static int parse(const char* s)
{
    return parse_config(s, (u32)strlen(s), &flags);
}
#define G "1234567890abcdef1234567890abcdef"
#define MODEL "[Controller." G "]\n"
#define UNIT "[Controller." G ".serial.4142]\n"
int main(int argc, char** argv)
{
    HOST_CHECK(parse("") && flags == FEATURE_DEFAULT_MASK && ca_config.rumble_strength == 100);
    HOST_CHECK(parse("\xef\xbb\xbf ; comment\r\n[Features] \r\n UI = 0 "
                 "\r\nModernControllers=1\r\n[Display]\nWidth=2560\nHeight=1440\n[UI]\nScalePercent=75\n[HighFPS]"
                 "\nRenderRate=165\nNativePoseSmoothing=1\n[Graphics]\nMSAASamples=4\nAOPhases=1\n" UNIT
                 "RumbleStrength=15\n" MODEL "MoveDeadZone=8\n[Controller]\nCameraDeadZone=12"));
    HOST_CHECK(!(flags & (1u << FEATURE_UI)) && (flags & (1u << FEATURE_MODERN_CONTROLLER)) &&
           (flags & (1u << FEATURE_RESOLUTION)));
    HOST_CHECK(display_width == 2560 && display_height == 1440 && ui_scale_percent == 75 && b_config_rate == 165 &&
           b_config_native && b_config_native_smooth && graphics_msaa_samples == 4 && graphics_ao_phases == 1);
    CaIdentity id = {0};
    CaConfig policy;
    HOST_CHECK(ca_guid_parse(G, &G[32], &id.guid));
    ca_identity_serial(&id, "AB");
    ca_profile_resolve(&ca_profiles, &id, &ca_config, &policy);
    HOST_CHECK(policy.move_dead == 8 && policy.camera_dead == 12 && policy.rumble_strength == 15);
    const u32 saved = flags;
    CaProfile* prior = ca_profiles.first;
    const char* bad[] = {"[Features] trailing\nUI=1",
                         "[Features]\nUI:1",
                         "[Features]\nUI=1 ; comment",
                         "[Features]\nUI=1\nui=0",
                         "[Display]\nWidth=1920",
                         "[Controller]\nCancel=2",
                         "[Controller]\nAttack=257",
                         "[Controller]\nRumbleStrength=101",
                         MODEL "Confirm=1",
                         MODEL MODEL,
                         MODEL "Attack=1\nAttack=2",
                         "[Unknown]\nnot an assignment",
                         "[Unknown]\nX=1\n  continuation"};
    for (unsigned i = 0; i < sizeof(bad) / sizeof(*bad); i++)
        HOST_CHECK(!parse(bad[i]) && flags == saved && ca_profiles.first == prior && display_width == 2560);
    const char nul[] = "[Features]\nUI=1\0junk";
    HOST_CHECK(!parse_config(nul, sizeof(nul) - 1, &flags) && flags == saved);
    char* long_file = (char*)malloc(PSU_INI_CAP + 1);
    HOST_CHECK(long_file);
    memset(long_file, 'a', PSU_INI_CAP + 1);
    memcpy(long_file, "[Future]\nOpaque=", 16);
    HOST_CHECK(parse_config(long_file, PSU_INI_CAP, &flags) && flags == FEATURE_DEFAULT_MASK && !ca_profiles.first);
    HOST_CHECK(!parse_config(long_file, PSU_INI_CAP + 1, &flags));
    free(long_file);
    if (argc > 1)
    {
        FILE* f = fopen(argv[1], "rb");
        HOST_CHECK(f);
        char* b = malloc(PSU_INI_CAP);
        HOST_CHECK(b);
        size_t n = fread(b, 1, PSU_INI_CAP, f);
        HOST_CHECK(feof(f) && !ferror(f));
        fclose(f);
        HOST_CHECK(parse_config(b, (u32)n, &flags));
        free(b);
    }
    HOST_CHECK(parse("") && !ca_profiles.first && ca_config.rumble_strength == 100);
    puts("Actual startup config, profile ordering, strict syntax, rollback, whole-file cap and shipped INI PASS");
}
