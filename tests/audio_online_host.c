#define _GNU_SOURCE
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
#include <math.h>
#include <sys/mman.h>
#define PSU_ONLINE_SPATIAL_HOST_TEST 1
#include "../audio/spatial/online_adapter.inc"
int main(void)
{
    uint32_t* m =
        mmap((void*)0x23000000, 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    HOST_CHECK(m == (void*)0x23000000);
    uint32_t *frame = m, *scope = m + 8, *owner = m + 64, *desc = m + 640;
    psu_spatial_vec *source = (psu_spatial_vec*)(m + 600), *p = (psu_spatial_vec*)(desc + 1);
    psu_spatial_vec *origin = (psu_spatial_vec*)((char*)owner + 0x594),
                    *look = (psu_spatial_vec*)((char*)owner + 0x5a0);
    const uint32_t routes[] = {
#define R(site) (site) + 5,
        PSU_ONLINE_SPATIAL_ROUTES(R)
#undef R
    };
    unsigned checks = 0;
    uint32_t* record = owner + 5;
    for (unsigned i = 0; i < sizeof(routes) / sizeof(routes[0]); ++i)
        for (unsigned fault = 0; fault < 18; ++fault)
        {
            memset(m, 0, 4096);
            *owner = PSU_ONLINE_SPATIAL_VTABLE;
            *origin = (psu_spatial_vec){0, 0, 0};
            *look = (psu_spatial_vec){0, 0, -1};
            *source = (psu_spatial_vec){0, 100, 0};
            for (unsigned j = 0; j < 16; ++j)
                desc[j] = 0xabc00000 + j;
            desc[0] = 64;
            *p = (psu_spatial_vec){0, 0, 3.15f};
            frame[0] = (uint32_t)(uintptr_t)scope;
            frame[1] = 0x10000000;
            frame[2] = 0x1234;
            frame[3] = 0x5678;
            scope[1] = (uint32_t)(uintptr_t)record;
            scope[2] = (uint32_t)(uintptr_t)owner;
            scope[3] = (uint32_t)(uintptr_t)source;
            scope[4] = 0x3f800000;
            scope[5] = routes[i];
            scope[6] = frame[2];
            scope[7] = frame[3];
            scope[18] = 101;
            scope[20] = 202;
            record[0] = 4;
            record[1] = 303;
            switch (fault)
            {
            case 1:
                frame[1] = 0;
                break;
            case 2:
                frame[0] = 0;
                break;
            case 3:
                scope[2] = 0;
                break;
            case 4:
                scope[3] = 0;
                break;
            case 5:
                frame[2] = 0;
                break;
            case 6:
                frame[3] = 0;
                break;
            case 7:
                scope[6] = 0;
                break;
            case 8:
                scope[7] = 0;
                break;
            case 9:
                scope[5] = 0x7539ee;
                break;
            case 10:
                *owner = 0;
                break;
            case 11:
                desc[0] = 60;
                break;
            case 12:
                scope[1] += 4;
                break;
            case 13:
                scope[1] = 0;
                break;
            case 14:
                scope[4] = 0x7fc00000;
                break;
            case 15:
                scope[4] = 0xbf800000;
                break;
            case 16:
                source->x = NAN;
                break;
            case 17:
                scope[1] = (uint32_t)(uintptr_t)(owner + 5 + 32 * 11);
                break;
            }
            uint32_t before[16];
            memcpy(before, desc, sizeof(before));
            SpatialReceipt receipt;
            int ok = online_spatial_context(frame, desc, (uintptr_t)owner, 0x10000000, &receipt);
            if (!fault)
            {
                HOST_CHECK(ok && p->x == 0 && fabs(p->y - 3.1875) < 1e-6 && p->z == 0);
                HOST_CHECK(!memcmp(desc + 4, before + 4, 48));
                HOST_CHECK(receipt.owner == (uintptr_t)owner && receipt.record == (uintptr_t)record &&
                       receipt.source == source && receipt.factor == 1);
                HOST_CHECK(receipt.kind == (i == 0 ? 2 : 4) && receipt.request == (i == 0 || i == 4 ? 101
                                                                               : i == 2         ? 202
                                                                                                : 303));
            }
            else
                HOST_CHECK(!ok && !memcmp(desc, before, 64));
            ++checks;
        }
    munmap(m, 4096);
    printf("%u online scoped world/neutral/malformed descriptor cases PASS\n", checks);
}
