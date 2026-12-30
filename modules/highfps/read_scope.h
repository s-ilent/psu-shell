#ifndef PSU_HIGHFPS_READ_SCOPE_H
#define PSU_HIGHFPS_READ_SCOPE_H
/* A scope lives only inside one read-only observer callback, with no native
   engine calls, frees, allocation, protection changes or writes in between.
   Never reuse across a native call, replay, frame, or for write permission. */
typedef struct
{
    unsigned base, allocation_base, allocation_protect, region_size, state, protect, type;
} BPoseMem;
#define B_READ_REGIONS 4u
typedef struct
{
    unsigned count, next;
    BPoseMem region[B_READ_REGIONS];
} BReadScope;
typedef int (*BReadQuery)(unsigned, BPoseMem*);
static int b_read_span(unsigned a, unsigned n)
{
    return a && n && a + n >= a;
}
static int b_read_contains(const BPoseMem* m, unsigned a)
{
    return a >= m->base && a - m->base < m->region_size;
}
static int b_read_access(const BPoseMem* m, unsigned a, unsigned n, int write)
{
    unsigned p = m->protect & 0xffu;
    if (!b_read_span(a, n) || m->state != 0x1000u || (m->protect & 0x100u) ||
        (p != 2 && p != 4 && p != 8 && p != 0x20 && p != 0x40 && p != 0x80))
        return 0;
    if (write && p != 4 && p != 8 && p != 0x40 && p != 0x80)
        return 0;
    return b_read_contains(m, a) && n <= m->region_size - (a - m->base);
}
static void b_read_begin(BReadScope* s)
{
    s->count = s->next = 0;
}
static int b_read_scoped(BReadScope* s, BReadQuery query, unsigned a, unsigned n)
{
    unsigned i;
    BPoseMem m;
    if (!b_read_span(a, n))
        return 0;
    for (i = 0; i < s->count; i++)
        if (b_read_contains(s->region + i, a))
            return b_read_access(s->region + i, a, n, 0);
    if (!query(a, &m) || !b_read_access(&m, a, n, 0))
        return 0;
    i = s->next;
    s->region[i] = m;
    s->next = (i + 1) % B_READ_REGIONS;
    if (s->count < B_READ_REGIONS)
        ++s->count;
    return 1;
}
#endif
