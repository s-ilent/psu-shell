#include <stdint.h>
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
#include <string.h>
typedef uint8_t u8;
typedef uint32_t u32;
#define PSU_IMAGE_BASE 0x400000u
#define PSU_IMAGE_SIZE 0xab0000u
#define FEATURE_RENDER 3
#define FEATURE_PRESENT_PRECISION 13
#ifdef PSU_PRESENT_PRECISION
#define EXPECTED_RENDER_MASK ((1u << FEATURE_RENDER) | (1u << FEATURE_PRESENT_PRECISION))
#else
#define EXPECTED_RENDER_MASK (1u << FEATURE_RENDER)
#endif
#include "../profiles/executable_identity.h"
#include "executable_fixture.h"
int main(int argc, char** argv)
{
    const PsuExecutable expected[] = {PSU_EXEC_AOTI_OFFLINE,   PSU_EXEC_AOTI_ONLINE, PSU_EXEC_AOTI_ONLINE,
                                      PSU_EXEC_PSUC, PSU_EXEC_UNKNOWN,     PSU_EXEC_UNKNOWN};
    HOST_CHECK(argc == 7);
    unsigned mutations = 0;
    for (int i = 1; i < argc; i++)
    {
        u8 h[4096];
        if (i == 4 && !strcmp(argv[i], "--synthetic-clementine"))
            fixture_clementine_header(h);
        else
        {
            FILE* f = fopen(argv[i], "rb");
            HOST_CHECK(f && fread(h, 1, sizeof h, f) == sizeof h);
            fclose(f);
        }
        PsuExecutable id = psu_identify_executable(h, sizeof h, PSU_IMAGE_BASE);
        HOST_CHECK(id == expected[i - 1]);
        printf("%s: %s mask=%08x\n", argv[i], psu_executable_name(id), psu_executable_capabilities(id));
        HOST_CHECK(psu_identify_executable(h, sizeof h, 0x500000) == PSU_EXEC_UNKNOWN);
        u32 pe = pe_id_u32(h + 60);
        for (u32 n = 0; n < pe + 84; n++)
            HOST_CHECK(psu_identify_executable(h, n, PSU_IMAGE_BASE) == PSU_EXEC_UNKNOWN);
        if (id == PSU_EXEC_PSUC || id == PSU_EXEC_AOTI_ONLINE)
        {
            const u32 offsets[] = {pe + 6, pe + 8, pe + 40, pe + 80};
            const u32 sizes[] = {2, 4, 4, 4};
            for (u32 k = 0; k < 4; k++)
                for (u32 j = 0; j < sizes[k]; j++)
                {
                    u8* b = h + offsets[k] + j;
                    *b ^= 1;
                    HOST_CHECK(psu_identify_executable(h, sizeof h, PSU_IMAGE_BASE) == PSU_EXEC_UNKNOWN);
                    *b ^= 1;
                    mutations++;
                }
        }
    }
    for (u32 i = 0; i < 32; i++)
    {
        u32 bit = 1u << i;
        HOST_CHECK((bit & psu_executable_capabilities(PSU_EXEC_PSUC)) == (bit & EXPECTED_RENDER_MASK));
        HOST_CHECK(!(bit & psu_executable_capabilities(PSU_EXEC_PSU_OFFLINE)));
        HOST_CHECK(!(bit & psu_executable_capabilities(PSU_EXEC_UNKNOWN)));
        HOST_CHECK((bit & psu_executable_capabilities(PSU_EXEC_AOTI_OFFLINE)) == bit);
    }
    HOST_CHECK(psu_effective_requested_features(PSU_EXEC_PSUC, 0xffffffffu, 0, 0) == EXPECTED_RENDER_MASK);
    HOST_CHECK(psu_effective_requested_features(PSU_EXEC_AOTI_OFFLINE, 0xffffffffu, 0, 0) == 0xffffffffu);
    printf("%s, %u header mutations, truncated headers and 32 feature bits PASS\n",
           !strcmp(argv[4], "--synthetic-clementine") ? "5 file identities + 1 synthetic Clementine header"
                                                      : "6 file identities",
           mutations);
}
