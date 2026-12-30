/* Native resource private-data IUnknown owns the CPU upload until first use.
 * It never retains the source resource or device. Managed mirror versions
 * remain immutable, even after the next native write lock. */
#define GU_PENDING_MAX (64u * 1024u * 1024u)
typedef struct GUTicket GUTicket;
typedef struct
{
    GHR(WIN* query)(void*, const void*, void**);
    u32(WIN* add)(void*);
    u32(WIN* release)(void*);
} GUTicketVT;
struct GUTicket
{
    const GUTicketVT* vt;
    u32 refs, failed;
    GUUpload upload;
    void* mirror;
};
static u32 gu_pending_bytes, gu_queued, gu_eager, gu_realized, gu_abandoned;
static void gu_ticket_cpu_drop(GUTicket* t)
{
    if (t->upload.data)
        HeapFree(GetProcessHeap(), 0, t->upload.data);
    if (t->upload.bits)
        HeapFree(GetProcessHeap(), 0, t->upload.bits);
    gu_pending_bytes -= t->upload.budget;
    t->upload.data = t->upload.bits = 0;
    t->upload.budget = 0;
}
static u32 WIN gu_ticket_add(void* p)
{
    GUTicket* t = p;
    return ++t->refs;
}
static u32 WIN gu_ticket_release(void* p)
{
    GUTicket* t = p;
    u32 n = --t->refs;
    if (!n)
    {
        if (t->upload.budget && !t->mirror && !t->failed)
            gu_abandoned++;
        gu_ticket_cpu_drop(t);
        ms_release(&t->mirror);
        HeapFree(GetProcessHeap(), 0, t);
    }
    return n;
}
static GHR WIN gu_ticket_query(void* p, const void* id, void** out)
{
    GUTicket* t = p;
    static const u8 iid[16] = {0, 0, 0, 0, 0, 0, 0, 0, 0xc0, 0, 0, 0, 0, 0, 0, 0x46};
    if (!out)
        return (GHR)0x80004003u;
    *out = 0;
    if (!id)
        return (GHR)0x80004002u;
    for (u32 i = 0; i < 16; i++)
        if (((const u8*)id)[i] != iid[i])
            return (GHR)0x80004002u;
    *out = t;
    gu_ticket_add(t);
    return 0;
}
static const GUTicketVT gu_ticket_vt = {gu_ticket_query, gu_ticket_add, gu_ticket_release};
/* Called only after successful native Unlock. Allocation failures retain
 * the old admission failure semantics; a full pending budget uses eager
 * publication rather than dropping coverage of static geometry. */
static GUTicket* gu_ticket_make(void* d, GUUpload* u)
{
    GUTicket* t = (GUTicket*)HeapAlloc(GetProcessHeap(), 8, sizeof(GUTicket));
    if (!t)
        return 0;
    t->vt = &gu_ticket_vt;
    t->refs = 1;
    t->upload.desc = u->desc;
    t->upload.covered = u->covered;
    if (u->budget <= GU_PENDING_MAX - gu_pending_bytes)
    {
        t->upload.data = u->data;
        t->upload.bits = u->bits;
        t->upload.budget = u->budget;
        gu_pending_bytes += u->budget;
        u->data = u->bits = 0;
        gu_queued++;
    }
    else
    {
        if (!gu_create_mirror(d, u, &t->mirror))
        {
            gu_ticket_release(t);
            return 0;
        }
        gu_eager++;
        gu_mirrored++;
        if (u->covered != u->desc.size)
            gu_partial++;
    }
    return t;
}
static int gu_ticket_use(void* d, GUTicket* t, void** out)
{
    if (t->failed)
        return 0;
    if (!t->mirror)
    {
        if (!t->upload.data || !gu_create_mirror(d, &t->upload, &t->mirror))
        {
            t->failed = 1;
            gu_failed++;
            gu_ticket_cpu_drop(t);
            return 0;
        }
        gu_realized++;
        gu_mirrored++;
        if (t->upload.covered != t->upload.desc.size)
            gu_partial++;
        gu_ticket_cpu_drop(t);
    }
    GM(t->mirror, 1, GU0)(t->mirror);
    *out = t->mirror;
    return 1;
}
