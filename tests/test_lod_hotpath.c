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
typedef uint8_t u8;
#include "../modules/highfps/lod_replay.h"
static BLodSnapshot snap;
static u8 live[B_LOD_N][3 * B_LOD_STRIDE + 1], original[B_LOD_N][3 * B_LOD_STRIDE];
static unsigned short counts[B_LOD_N];
static BLodView views[B_LOD_N];
static void init(void)
{
    for (u32 i = 0; i < B_LOD_N; i++)
    {
        counts[i] = 3;
        views[i] = (BLodView){100 + i, 1000 + i, 3, 3, live[i] + 1, counts + i};
        for (u32 j = 0; j < 3 * B_LOD_STRIDE; j++)
            views[i].data[j] = original[i][j] = (u8)(i * 37 + j * 13);
    }
    HOST_CHECK(b_lod_save(&snap, 1, views));
    for (u32 i = 0; i < B_LOD_N; i++)
    {
        counts[i] = views[i].count = 0;
        for (u32 j = 0; j < 3 * B_LOD_STRIDE; j++)
            if (b_lod_mutable(j))
                views[i].data[j] ^= 0x55;
    }
}
int main(void)
{
    u32 cases = 0;
    for (u32 i = 0; i < B_LOD_N; i++)
        for (u32 j = 0; j < 3 * B_LOD_STRIDE; j++)
            for (u32 bit = 0; bit < 8; bit++)
            {
                init();
                views[i].data[j] ^= (u8)(1u << bit);
                HOST_CHECK(b_lod_seal(&snap, 1, views) == b_lod_mutable(j));
                if (!b_lod_mutable(j))
                    HOST_CHECK(snap.state == 1);
                init();
                HOST_CHECK(b_lod_seal(&snap, 1, views));
                views[i].data[j] ^= (u8)(1u << bit);
                HOST_CHECK(!b_lod_ready(&snap, 1, views));
                HOST_CHECK(!b_lod_restore(&snap, 1, views));
                HOST_CHECK(snap.state == 2);
                for (u32 k = 0; k < B_LOD_N; k++)
                    HOST_CHECK(!counts[k]);
                init();
                HOST_CHECK(b_lod_seal(&snap, 1, views));
                HOST_CHECK(b_lod_restore(&snap, 1, views));
                for (u32 k = 0; k < B_LOD_N; k++)
                {
                    HOST_CHECK(counts[k] == 3 && !memcmp(views[k].data, original[k], 3 * B_LOD_STRIDE));
                    counts[k] = 0;
                }
                views[i].data[j] ^= (u8)(1u << bit);
                HOST_CHECK(b_lod_finish(&snap, 1, views) == b_lod_mutable(j));
                HOST_CHECK(snap.state == 4);
                for (u32 k = 0; k < B_LOD_N; k++)
                    for (u32 z = 0; z < 3 * B_LOD_STRIDE; z++)
                    {
                        if (k == i && !b_lod_mutable(j))
                            HOST_CHECK(views[k].data[z] == (u8)(original[k][z] ^ (z == j ? (1u << bit) : 0)));
                        else
                            HOST_CHECK(views[k].data[z] == (u8)(original[k][z] ^ (b_lod_mutable(z) ? 0x55 : 0)));
                    }
                cases += 3;
            }
    printf("%u exhaustive LOD bit mutation lifecycle cases PASS\n", cases);
    return 0;
}
