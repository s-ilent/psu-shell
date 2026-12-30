#include <stdint.h>
#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t u32;
typedef uint8_t u8;
typedef int32_t GHR;
#define WIN
#define GM(o, n, T) ((T)(*(void***)(o))[n])
typedef u32 (*GU0)(void*);
typedef struct
{
    u32 size;
} RPDesc;
typedef struct
{
    void* resource;
    u8 *mapped, *data, *bits;
    RPDesc desc;
    u32 covered, budget, invalid;
} GUUpload;
static u32 gu_mirrored, gu_partial, gu_failed, allocations, fail_mirror;
static void* GetProcessHeap(void)
{
    return 0;
}
static void* HeapAlloc(void* h, u32 f, size_t n)
{
    return f == 8 ? calloc(1, n) : malloc(n);
}
static void HeapFree(void* h, u32 f, void* p)
{
    free(p);
}
static void ms_release(void** p)
{
    if (*p)
    {
        GM(*p, 2, GU0)(*p);
        *p = 0;
    }
}
typedef struct
{
    void** vt;
    u32 refs;
    u8 bytes[64];
} M;
static u32 add(void* p)
{
    return ++((M*)p)->refs;
}
static u32 release(void* p)
{
    M* m = p;
    u32 n = --m->refs;
    if (!n)
        free(m);
    return n;
}
static void* vt[3] = {0, add, release};
static int gu_create_mirror(void* d, GUUpload* u, void** out)
{
    allocations++;
    if (fail_mirror)
        return 0;
    M* m = calloc(1, sizeof *m);
    m->vt = vt;
    m->refs = 1;
    memcpy(m->bytes, u->data, u->desc.size);
    *out = m;
    return 1;
}
#include "upload_ticket.inc"
static GUUpload upload(u8 v, u32 covered)
{
    GUUpload u = {0};
    u.desc.size = 64;
    u.covered = covered;
    u.budget = 72;
    u.data = calloc(1, 64);
    u.bits = calloc(1, 8);
    memset(u.data, v, covered);
    return u;
}
static void drop(GUUpload* u)
{
    free(u->data);
    free(u->bits);
}
int main(void)
{
    void *m = 0, *m2 = 0;
    GUUpload u = upload(12, 64);
    GUTicket* t = gu_ticket_make(0, &u);
    HOST_CHECK(t && gu_pending_bytes == 72 && !u.data && !u.bits && !allocations);
    drop(&u);
    void* q = 0;
    const u8 iid[16] = {0, 0, 0, 0, 0, 0, 0, 0, 0xc0, 0, 0, 0, 0, 0, 0, 0x46};
    HOST_CHECK(!t->vt->query(t, iid, &q) && q == t && t->refs == 2);
    ms_release(&q);
    HOST_CHECK(t->vt->query(t, "abcdefghijklmnop", &q) < 0 && !q);
    HOST_CHECK(gu_ticket_use(0, t, &m) && allocations == 1 && !gu_pending_bytes && ((M*)m)->bytes[2] == 12);
    HOST_CHECK(gu_ticket_use(0, t, &m2) && m == m2 && allocations == 1);
    gu_ticket_release(t);
    HOST_CHECK(((M*)m)->refs == 2);
    ms_release(&m2);
    u = upload(42, 32);
    t = gu_ticket_make(0, &u);
    drop(&u);
    HOST_CHECK(gu_ticket_use(0, t, &m2) && allocations == 2 && ((M*)m)->bytes[2] == 12 && ((M*)m2)->bytes[2] == 42 &&
           !((M*)m2)->bytes[63]);
    gu_ticket_release(t);
    ms_release(&m);
    ms_release(&m2);
    HOST_CHECK(gu_partial == 1);
    for (int i = 0; i < 10000; i++)
    {
        u = upload(33, 64);
        t = gu_ticket_make(0, &u);
        drop(&u);
        gu_ticket_release(t);
    }
    HOST_CHECK(allocations == 2 && !gu_pending_bytes && gu_abandoned == 10000);
    u = upload(7, 64);
    t = gu_ticket_make(0, &u);
    drop(&u);
    fail_mirror = 1;
    HOST_CHECK(!gu_ticket_use(0, t, &m) && !gu_pending_bytes && t->failed && allocations == 3);
    HOST_CHECK(!gu_ticket_use(0, t, &m) && allocations == 3);
    gu_ticket_release(t);
    fail_mirror = 0;
    gu_pending_bytes = GU_PENDING_MAX;
    u = upload(8, 64);
    t = gu_ticket_make(0, &u);
    HOST_CHECK(t && t->mirror && u.data && gu_eager == 1 && allocations == 4);
    drop(&u);
    HOST_CHECK(gu_ticket_use(0, t, &m) && allocations == 4);
    gu_ticket_release(t);
    ms_release(&m);
    HOST_CHECK(gu_pending_bytes == GU_PENDING_MAX);
    gu_pending_bytes = 0;
    HOST_CHECK(gu_queued == 10003 && gu_realized == 2 && gu_mirrored == 3 && gu_failed == 1);
    puts("10000 unused versions: zero GPU allocations; lazy reuse, immutable versions, partial data, COM refs, failure "
         "latch and budget fallback PASS");
}
