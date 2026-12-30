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
#include "../modules/graphics_path.h"

int main(void)
{
    char buffer[9];
    unsigned tests = 0;
    for (u32 cap = 0; cap <= sizeof(buffer); ++cap)
    {
        for (u32 a = 0; a <= 8; ++a)
        {
            for (u32 b = 0; b <= 8; ++b)
            {
                char first[9], second[9];
                memset(first, 'a', a);
                memset(second, 'b', b);
                first[a] = second[b] = 0;
                memset(buffer, 'X', sizeof(buffer));
                const int ok = gp_path_join(buffer, cap, first, second);
                HOST_CHECK(ok == (a + b < cap));
                for (u32 i = 0; i < sizeof(buffer); ++i)
                {
                    const char expected = !ok ? 'X' : i < a ? 'a' : i < a + b ? 'b' : i == a + b ? 0 : 'X';
                    HOST_CHECK(buffer[i] == expected);
                }
                ++tests;
            }
        }
    }
    strcpy(buffer, "root");
    HOST_CHECK(gp_path_join(buffer, sizeof(buffer), buffer, "/abc"));
    HOST_CHECK(strcmp(buffer, "root/abc") == 0);
    HOST_CHECK(!gp_path_join(buffer, sizeof(buffer), buffer, "x"));
    HOST_CHECK(strcmp(buffer, "root/abc") == 0);
    ++tests;

    /* Simulate a module directory at the old path-length boundary and the
       longest current capture suffix, with a maximum-width u32 index. */
    char root[260], stem[360], path[360];
    memset(root, 'x', 258);
    root[258] = '\\';
    root[259] = 0;
    HOST_CHECK(gp_path_join(stem, sizeof(stem), root, "psu-graphics\\PSU-Graphics-Capture-"));
    HOST_CHECK(gp_path_join(stem, sizeof(stem), stem, "4294967295"));
    HOST_CHECK(gp_path_join(path, sizeof(path), stem, "-material-ambient-ao.png"));
    HOST_CHECK(strlen(path) ==
           strlen(root) + strlen("psu-graphics\\PSU-Graphics-Capture-4294967295-material-ambient-ao.png"));
    ++tests;
    printf("Graphics path: %u bounds and preservation cases PASS\n", tests);
    return 0;
}
