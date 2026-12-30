/* Exact post-write audit for the established native 4-byte palette profile.
 * Capture snapshots before invoking native code. These functions do not read
 * process memory, establish lifetime or replace native writes. */
typedef struct
{
    SKPalette tags;
    unsigned char rgba[SK_PALETTE * 4u];
} SKSnapshot;
static int sk_snapshot(SKSnapshot* s, unsigned int entries, unsigned int material, const unsigned char* rgba,
                       unsigned int bytes)
{
    unsigned int i;
    sk_init(&s->tags, 0, SK_UNKNOWN);
    if (!rgba || entries > SK_PALETTE || bytes != entries * 4u)
        return 0;
    sk_init(&s->tags, entries, material);
    for (i = 0; i < bytes; i++)
        ((volatile unsigned char*)s->rgba)[i] = rgba[i];
    return 1;
}
static int sk_write_failed(SKSnapshot* p)
{
    sk_clear(&p->tags);
    return 0;
}
/* kind=0 full copy, kind=1 high-byte-only, kind=2 two-source blend.
 * Validate every destination entry, including untouched ranges. A mismatch
 * clears the entire generation's tags. Alias-safe: snapshots are pre-write. */
static int sk_verify_write(SKSnapshot* p, unsigned int dst, const SKSnapshot* a, unsigned int sa, const SKSnapshot* b,
                           unsigned int sb, unsigned int count, unsigned int weight, unsigned int kind,
                           const unsigned char* post, unsigned int bytes)
{
    unsigned int i, c, v, off;
    if (!post || !a || kind > 2u || bytes != 4u * p->tags.entries || !sk_range(p->tags.entries, dst, count) ||
        !sk_range(a->tags.entries, sa, count) ||
        (kind == 2u && (!b || weight > 256u || !sk_range(b->tags.entries, sb, count))))
        return sk_write_failed(p);
    for (i = 0; i < p->tags.entries; i++)
        for (c = 0; c < 4; c++)
        {
            v = p->rgba[i * 4u + c];
            if (i >= dst && i - dst < count)
            {
                off = i - dst;
                if (kind == 0u || (kind == 1u && c == 3u))
                    v = a->rgba[(sa + off) * 4u + c];
                if (kind == 2u)
                    v = ((256u - weight) * a->rgba[(sa + off) * 4u + c] + weight * b->rgba[(sb + off) * 4u + c]) >> 8;
            }
            if (post[i * 4u + c] != v)
                return sk_write_failed(p);
        }
    if (kind == 0u)
        sk_copy(&p->tags, dst, &a->tags, sa, count);
    if (kind == 1u)
        sk_high_copy(&p->tags, dst, &a->tags, sa, count);
    if (kind == 2u)
        sk_blend2(&p->tags, dst, &a->tags, sa, &b->tags, sb, count, weight);
    for (i = 0; i < bytes; i++)
        ((volatile unsigned char*)p->rgba)[i] = post[i];
    return 1;
}
