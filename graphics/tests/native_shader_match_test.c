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
#include <stdlib.h>
#include <string.h>
typedef uint32_t u32;
#define COUNT(a) (sizeof(a) / sizeof((a)[0]))
#include "native_shader_match.inc"
int main(void)
{
    unsigned cases = 0, programs = 0;
    u32 copy[4096];
    for (unsigned i = 0; i < COUNT(ns_programs); i++)
    {
        const NSProgram* p = &ns_programs[i];
        HOST_CHECK(ns_match(p, p->words, p->count));
        programs++;
        memcpy(copy, p->words, p->count * 4);
        for (unsigned j = 0; j < p->count; j++)
        {
            copy[j] ^= 0x80000000u;
            HOST_CHECK(!ns_match(p, copy, p->count));
            copy[j] ^= 0x80000000u;
            cases++;
        }
        for (unsigned j = 0; j < p->count; j++)
        {
            HOST_CHECK(!ns_match(p, p->words, j));
            cases++;
        }
        /* Comments are ignored only at instruction boundaries. */
        copy[0] = p->words[0];
        unsigned o = 1;
        for (unsigned j = 1; j < p->count;)
        {
            copy[o++] = 0x0002fffeu;
            copy[o++] = 0xffffffffu;
            copy[o++] = 0x12345678u;
            unsigned n = p->words[j] == 0xffffu ? 1 : 1 + ns_arity(p->words[j] & 0xffffu);
            HOST_CHECK(n > 0 && o + n < COUNT(copy));
            memcpy(copy + o, p->words + j, n * 4);
            o += n;
            j += n;
        }
        HOST_CHECK(ns_match(p, copy, o));
        copy[1] = 0x7fffffffu;
        HOST_CHECK(!ns_match(p, copy, o));
        cases += 2;
        if (!p->pixel)
        {
            memcpy(copy, p->words, p->count * 4);
            for (unsigned j = 1; j < p->count - 1;)
            {
                unsigned n = ns_arity(copy[j] & 0xffffu);
                HOST_CHECK(n);
                copy[j] |= n << 24;
                j += 1 + n;
            }
            HOST_CHECK(ns_match(p, copy, p->count));
            cases++;
        }
    }
    HOST_CHECK(ns_slot_name("SceneUserMatCallback", "SceneUserMatCallback_Desert"));
    HOST_CHECK(!ns_slot_name("SceneC1T1", "SceneC2T1"));
    printf("%u archive entries; %u identity/truncation/comment cases PASS\n", programs, cases);
}
