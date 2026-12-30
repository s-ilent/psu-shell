/* Generation-scoped palette provenance. Read-only observer; no native writes.
 * Requires material_probe_core, skin_mask_core and skin_palette_write. */
#define MG_MAX 128u
#define MG_PENDING 4u
typedef struct
{
    unsigned int owner, palette, data, serial, revision;
    SKSnapshot value;
} MGEntry;
typedef struct
{
    unsigned int active, palette, data, serial, revision, kind, start, sa, sb, n, weight;
    SKSnapshot dst, a, b;
} MGWrite;
static MGEntry mg_entries[MG_MAX];
static MGWrite mg_pending[MG_PENDING];
static unsigned int mg_serial;
static void mg_copy(void* d, const void* s, unsigned int n)
{
    volatile unsigned char* out = d;
    const unsigned char* in = s;
    while (n--)
        *out++ = *in++;
}
static int mg_equal(const unsigned char* a, const unsigned char* b, unsigned int n)
{
    while (n--)
        if (*a++ != *b++)
            return 0;
    return 1;
}
static void mg_reset(void)
{
    unsigned int i;
    for (i = 0; i < MG_MAX; i++)
        mg_entries[i].serial = 0;
    for (i = 0; i < MG_PENDING; i++)
        mg_pending[i].active = 0;
    mg_serial = 0;
}
static void mg_drop(unsigned int owner)
{
    unsigned int i;
    for (i = 0; i < MG_MAX; i++)
        if (mg_entries[i].owner == owner)
            mg_entries[i].serial = 0;
}
static MGEntry* mg_find(unsigned int p)
{
    unsigned int i;
    for (i = 0; i < MG_MAX; i++)
        if (mg_entries[i].serial && mg_entries[i].palette == p)
            return &mg_entries[i];
    return 0;
}
static int mg_read_palette(MTRead read, unsigned int p, unsigned int* data, SKSnapshot* s, unsigned int slot)
{
    unsigned int d[4];
    unsigned char bytes[1024];
    if (!mt_read(read, p, d, 16) || !(d[0] & 0x20000u) || d[1] != 4 || !d[2] || d[2] > 256 ||
        !mt_read(read, d[3], bytes, d[2] * 4u))
        return 0;
    *data = d[3];
    return sk_snapshot(s, d[2], sk_bank_class(slot, d[2]), bytes, d[2] * 4u);
}
static unsigned int mg_register(MTRead read, unsigned int owner)
{
    unsigned int c[3], r[6], i, j, data, serial, count = 0;
    SKSnapshot snap;
    MGEntry* e;
    mg_drop(owner);
    if (!mt_read(read, owner, c, 12) || !c[1] || c[1] > 64 || c[0] > 0xffffffffu - c[1] * 24u)
        return 0;
    for (i = 0; i < c[1]; i++)
    {
        if (!mt_read(read, c[0] + 24 * i, r, 24) || !r[4] || !mg_read_palette(read, r[4], &data, &snap, ~0u))
            continue;
        /* Allocation/reuse of either descriptor or backing storage invalidates old identity. */
        for (j = 0; j < MG_MAX; j++)
            if (mg_entries[j].serial && (mg_entries[j].palette == r[4] || mg_entries[j].data == data))
                mg_entries[j].serial = 0;
        e = 0;
        for (j = 0; j < MG_MAX; j++)
            if (!mg_entries[j].serial)
            {
                e = &mg_entries[j];
                break;
            }
        if (!e)
            continue;
        serial = ++mg_serial;
        if (!serial)
        {
            mg_reset();
            return 0;
        }
        e->owner = owner;
        e->palette = r[4];
        e->data = data;
        e->serial = serial;
        e->revision = 0;
        mg_copy(&e->value, &snap, sizeof snap);
        count++;
    }
    return count;
}
/* Native snapshot mismatch clears inherited tags; unknown identical writes
 * cannot be detected, so this is candidate provenance, not completeness. */
static MGEntry* mg_sync(MTRead read, unsigned int p, SKSnapshot* s, unsigned int* data, unsigned int slot)
{
    MGEntry* e = mg_find(p);
    s->tags.entries = 0;
    *data = 0;
    if (!mg_read_palette(read, p, data, s, slot))
    {
        if (e)
            e->serial = 0;
        return 0;
    }
    if (!e)
        return 0;
    if (e->data != *data || e->value.tags.entries != s->tags.entries)
    {
        e->serial = 0;
        return 0;
    }
    if (!mg_equal(e->value.rgba, s->rgba, s->tags.entries * 4u))
    {
        mg_copy(&e->value, s, sizeof *s);
        ++e->revision;
    }
    else
        mg_copy(&s->tags, &e->value.tags, sizeof s->tags);
    return e;
}
static void mg_invalidate(unsigned int p)
{
    MGEntry* e = mg_find(p);
    if (e)
    {
        sk_clear(&e->value.tags);
        ++e->revision;
    }
}
/* Begin before native writer. Resources and unregistered temporaries can
 * verify colour arithmetic, but are unknown sources unless in the live bank. */
static MGWrite* mg_begin(MTRead read, unsigned int kind, unsigned int dst, unsigned int src, unsigned int start,
                         unsigned int offset, unsigned int n, unsigned int contributors,
                         unsigned int (*bank)(unsigned int))
{
    unsigned int i, data, d[6], flag;
    unsigned char bytes[1024];
    MGEntry* e;
    MGWrite* w = 0;
    for (i = 0; i < MG_PENDING; i++)
        if (!mg_pending[i].active)
        {
            w = &mg_pending[i];
            break;
        }
    if (!w)
    {
        mg_invalidate(dst);
        return 0;
    }
    w->active = 0;
    w->palette = dst;
    w->start = start;
    w->sa = offset;
    w->sb = 0;
    w->n = n;
    w->weight = 0;
    e = mg_sync(read, dst, &w->dst, &w->data, ~0u);
    if (!w->dst.tags.entries || !w->data || !sk_range(w->dst.tags.entries, start, n))
        goto fail;
    w->serial = e ? e->serial : 0;
    w->revision = e ? e->revision : 0;
    if (kind == 1)
    { /* resource entry bytes, +0x20 */
        if (!n || offset > 256 || n > 256 - offset || src > 0xffffffffu - 32 - offset * 4u ||
            !mt_word(read, src + 8, &flag) || !(flag & 2) || !mt_read(read, src + 32 + offset * 4u, bytes, n * 4u) ||
            !sk_snapshot(&w->a, n, 0, bytes, n * 4u))
            goto fail;
        w->sa = 0;
        w->kind = 0;
    }
    else if (kind == 3)
    {
        if (contributors != 2 || !mt_read(read, src, d, 24) || d[1] > 256 || d[4] > 256 || d[1] + d[4] != 256)
            goto fail;
        w->a.tags.entries = w->b.tags.entries = 0;
        data = 0;
        mg_sync(read, d[0], &w->a, &data, bank(d[0]));
        if (!data || !sk_range(w->a.tags.entries, d[2], n))
            goto fail;
        data = 0;
        mg_sync(read, d[3], &w->b, &data, bank(d[3]));
        if (!data || !sk_range(w->b.tags.entries, d[5], n))
            goto fail;
        w->sa = d[2];
        w->sb = d[5];
        w->weight = d[4];
        w->kind = 2;
    }
    else if (kind == 0 || kind == 2)
    {
        data = 0;
        w->a.tags.entries = 0;
        mg_sync(read, src, &w->a, &data, bank(src));
        if (!data || !sk_range(w->a.tags.entries, offset, n))
            goto fail;
        w->kind = kind == 2 ? 1 : 0;
    }
    else
        goto fail;
    w->active = 1;
    return w;
fail:
    mg_invalidate(dst);
    return 0;
}
static int mg_finish(MTRead read, MGWrite* w, unsigned int* groups)
{
    SKSnapshot post;
    unsigned int data = 0, i;
    MGEntry* e;
    if (!w || !w->active)
        return 0;
    w->active = 0;
    *groups = 0;
    e = mg_find(w->palette);
    if (!mg_read_palette(read, w->palette, &data, &post, ~0u) || data != w->data ||
        post.tags.entries != w->dst.tags.entries ||
        !sk_verify_write(&w->dst, w->start, &w->a, w->sa, &w->b, w->sb, w->n, w->weight, w->kind, post.rgba,
                         post.tags.entries * 4u))
        goto fail;
    if (w->serial)
    {
        if (!e || e->serial != w->serial || e->revision != w->revision)
            goto fail;
        mg_copy(&e->value, &w->dst, sizeof w->dst);
        ++e->revision;
    }
    else if (e)
        goto fail;
    for (i = 0; i < w->n; i++)
        *groups |= w->dst.tags.groups[w->start + i];
    return 1;
fail:
    mg_invalidate(w->palette);
    return 0;
}
/* Count candidate material texels only for registered current collections.
 * No mask publication or proof of complete writer coverage. */
static int mg_histogram(MTRead read, const MTScan* s, unsigned int out[10], unsigned int* serial)
{
    SKSnapshot snap;
    unsigned int data = 0, i, j, n, take, counts[10] = {0};
    unsigned char idx[256];
    MGEntry* e;
    snap.tags.entries = 0;
    e = mg_sync(read, s->palette, &snap, &data, ~0u);
    if (!e || e->owner != s->collection || snap.tags.entries != 256 || s->w * s->h > MT_LIMIT_PIXELS)
        return 0;
    n = s->w * s->h;
    if (!n || s->indices > 0xffffffffu - (n - 1))
        return 0;
    for (i = 0; i < n; i += take)
    {
        take = n - i;
        if (take > 256)
            take = 256;
        if (!mt_read(read, s->indices + i, idx, take))
            return 0;
        for (j = 0; j < take; j++)
            counts[mr_family(snap.tags.groups[idx[j]])]++;
    }
    for (i = 0; i < 10; i++)
        out[i] = counts[i];
    *serial = e->serial;
    return 1;
}
