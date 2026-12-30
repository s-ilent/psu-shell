#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <stdio.h>
#include <string.h>
#include "../modules/highfps/csd_cast_sample.h"
int main(void)
{
    BCSClockReceipt r = {1, 2, 3, 4, 5, 10, 10, 11, 0, 32, 1, 60, 1.0f / 60.0f, 0};
    BCSCastInput in = {1, 2, 3, 4, 5, 6, 0, {0}, {{0}}};
    BCSKey k[15][3] = {0};
    BCSCastSample out, old;
    unsigned cases = 0, fail = 0;
    for (unsigned c = 0; c < 15; c++)
    {
        k[c][0].tick = 0;
        k[c][1].tick = 11;
        k[c][2].tick = 32;
        k[c][0].mode = k[c][1].mode = 1;
        k[c][0].value = c >= 7 && c < 12 ? 0x01020304 : bcsd_bits(0);
        k[c][1].value = c >= 7 && c < 12 ? 0xa0b0c0d0 : bcsd_bits(11);
        k[c][2].value = k[c][1].value;
        in.track[c].keys = k[c];
        in.track[c].count = 3;
        if (c != 6)
        {
            in.mask |= 1u << c;
            HOST_CHECK(bcsd_channel_sample(c, k[c], 3, 10, &in.native[c]));
        }
        else
            in.native[c] = 0x12345678;
    }
    for (unsigned f = 1; f < 120; f++)
    {
        HOST_CHECK(bcsd_cast_sample(&r, &in, (double)f / 120, &out));
        HOST_CHECK(out.words[6] == 0x12345678 && out.cast == 6 && out.frame == 4 && out.mask == in.mask);
        HOST_CHECK(out.words[1] == bcsd_bits((float)(10 + (double)f / 120)));
        for (unsigned c = 0; c < 15; c++)
            if (c != 6)
            {
                unsigned want;
                HOST_CHECK(bcsd_channel_sample(c, k[c], 3, out.time, &want) && want == out.words[c]);
            }
        cases++;
    }
    memset(&out, 0xa5, sizeof out);
    old = out;
#define REJECT()                                                                                                       \
    do                                                                                                                 \
    {                                                                                                                  \
        HOST_CHECK(!bcsd_cast_sample(&r, &in, .5, &out) && !memcmp(&out, &old, sizeof out));                               \
        fail++;                                                                                                        \
    } while (0)
    for (unsigned c = 0; c < 15; c++)
        if (c != 6)
        {
            in.native[c] ^= 1;
            REJECT();
            in.native[c] ^= 1;
        }
    in.mask |= 1u << 6;
    REJECT();
    in.mask &= ~(1u << 6);
    in.mask |= 1u << 15;
    REJECT();
    in.mask &= ~(1u << 15);
    in.scene++;
    REJECT();
    in.scene--;
    in.resource++;
    REJECT();
    in.resource--;
    in.workspace++;
    REJECT();
    in.workspace--;
    in.frame++;
    REJECT();
    in.frame--;
    in.generation++;
    REJECT();
    in.generation--;
    in.cast = 0;
    REJECT();
    in.cast = 6;
    in.track[11].count = 1;
    REJECT();
    in.track[11].count = 3;
    r.blocked = 1;
    REJECT();
    r.blocked = 0;
    printf("CSD private cast: %u samples, %u atomic failure cases PASS\n", cases, fail);
}
