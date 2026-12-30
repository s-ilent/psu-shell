/* Provenance of the 12 native palette groups. CPU tags are sets, not
 * interpolable material IDs. Unknown contributors poison the set. */
#define SK_PALETTE 256u
#define SK_MAX_DIM 4096u
#define SK_GROUP(n) (1u << (n))
#define SK_ALL 0xfffu
#define SK_UNKNOWN 0u
#define SK_ORGANIC SK_GROUP(0)
#define SK_HAIR SK_GROUP(1)
#define SK_BROWS SK_GROUP(2)
#define SK_EYES (SK_GROUP(3) | SK_GROUP(4) | SK_GROUP(5) | SK_GROUP(6))
#define SK_PROTECTOR SK_GROUP(7)
#define SK_CAST SK_GROUP(8)
#define SK_CAST_SUB SK_GROUP(9)
#define SK_CAST_CAM SK_GROUP(10)
#define SK_MOUSTACHE SK_GROUP(11)
typedef struct
{
    unsigned short groups[SK_PALETTE];
    unsigned int entries;
} SKPalette;
/* Shader logical RGBA, physical little-endian A8R8G8B8 bytes B,G,R,A. */
typedef struct
{
    unsigned int rgba[4];
} SKProjection;
static const SKProjection sk_default_projection = {{SK_ORGANIC, SK_CAST, SK_HAIR, SK_EYES}};
static int sk_range(unsigned int size, unsigned int start, unsigned int count)
{
    return start <= size && count <= size - start;
}
static unsigned int sk_bank_class(unsigned int slot, unsigned int entries)
{
    static const unsigned char ends[12] = {6, 13, 20, 27, 34, 41, 48, 55, 58, 64, 71, 78};
    static const unsigned char sizes[12] = {64, 160, 16, 16, 16, 16, 16, 16, 32, 32, 16, 16};
    unsigned int i;
    for (i = 0; i < 12; i++)
        if (slot < ends[i])
            return entries == sizes[i] ? SK_GROUP(i) : SK_UNKNOWN;
    return SK_UNKNOWN;
}
static void sk_init(SKPalette* p, unsigned int entries, unsigned int material)
{
    unsigned int i;
    p->entries = entries <= SK_PALETTE ? entries : 0;
    if (material & ~SK_ALL)
        material = SK_UNKNOWN;
    for (i = 0; i < SK_PALETTE; i++)
        ((volatile unsigned short*)p->groups)[i] = (unsigned short)(i < p->entries ? material : SK_UNKNOWN);
}
static void sk_clear(SKPalette* p)
{
    sk_init(p, p->entries, SK_UNKNOWN);
}
static int sk_unknown(SKPalette* p, unsigned int dst, unsigned int n)
{
    unsigned int i;
    if (!sk_range(p->entries, dst, n))
    {
        sk_clear(p);
        return 0;
    }
    for (i = 0; i < n; i++)
        ((volatile unsigned short*)p->groups)[dst + i] = SK_UNKNOWN;
    return 1;
}
static int sk_copy(SKPalette* p, unsigned int dst, const SKPalette* s, unsigned int src, unsigned int n)
{
    unsigned short tmp[SK_PALETTE];
    unsigned int i;
    if (!s || !sk_range(s->entries, src, n) || !sk_range(p->entries, dst, n))
    {
        sk_unknown(p, dst, n);
        return 0;
    }
    for (i = 0; i < n; i++)
        ((volatile unsigned short*)tmp)[i] = s->groups[src + i];
    for (i = 0; i < n; i++)
        ((volatile unsigned short*)p->groups)[dst + i] = tmp[i];
    return 1;
}
/* Native high-byte-only copy does not modify low-24-bit provenance. */
static int sk_high_copy(SKPalette* p, unsigned int dst, const SKPalette* s, unsigned int src, unsigned int n)
{
    if (!s || !sk_range(s->entries, src, n) || !sk_range(p->entries, dst, n))
    {
        sk_unknown(p, dst, n);
        return 0;
    }
    return 1;
}
/* Keep all known contributing groups, including zero-weight sources.
 * A union is not a claim of proportional material coverage. */
static int sk_blend2(SKPalette* p, unsigned int dst, const SKPalette* a, unsigned int sa, const SKPalette* b,
                     unsigned int sb, unsigned int n, unsigned int weight)
{
    unsigned short tmp[SK_PALETTE];
    unsigned int i, x, y;
    if (weight > 256 || !a || !b || !sk_range(a->entries, sa, n) || !sk_range(b->entries, sb, n) ||
        !sk_range(p->entries, dst, n))
    {
        sk_unknown(p, dst, n);
        return 0;
    }
    for (i = 0; i < n; i++)
    {
        x = a->groups[sa + i];
        y = b->groups[sb + i];
        ((volatile unsigned short*)tmp)[i] = (unsigned short)(x && y ? x | y : SK_UNKNOWN);
    }
    for (i = 0; i < n; i++)
        ((volatile unsigned short*)p->groups)[dst + i] = tmp[i];
    return 1;
}
static int sk_projection_valid(const SKProjection* q)
{
    unsigned int i, seen = 0;
    if (!q)
        return 0;
    for (i = 0; i < 4; i++)
    {
        if ((q->rgba[i] & ~SK_ALL) || (q->rgba[i] & seen))
            return 0;
        seen |= q->rgba[i];
    }
    return 1;
}
static unsigned int sk_channel(unsigned int tag, const SKProjection* q)
{
    unsigned int i;
    if (!tag || (tag & ~SK_ALL))
        return 4;
    for (i = 0; i < 4; i++)
        if ((tag & ~q->rgba[i]) == 0)
            return i;
    return 4;
}
/* Exact native expansion parity before writing any output. Caller certifies
 * complete generation, lifetime, and disjoint accessible spans. */
static int sk_mask_project(const SKPalette* p, const SKProjection* q, int complete, const unsigned char* indices,
                           unsigned int index_bytes, const unsigned char* palette, unsigned int palette_bytes,
                           const unsigned char* expanded, unsigned int expanded_bytes, unsigned int w, unsigned int h,
                           unsigned char* mask, unsigned int mask_bytes, unsigned int pitch)
{
    static const unsigned char physical[4] = {2, 1, 0, 3};
    unsigned int count, i, c, k, x, y, ch;
    unsigned char* dst;
    if (!p || !complete || !indices || !palette || !expanded || !mask || !sk_projection_valid(q) || !w || !h ||
        w > SK_MAX_DIM || h > SK_MAX_DIM || pitch < w * 4u || pitch > SK_MAX_DIM * 8u || p->entries != SK_PALETTE ||
        palette_bytes != SK_PALETTE * 4u)
        return 0;
    count = w * h;
    if (index_bytes != count || expanded_bytes != count * 4u || mask_bytes < (h - 1u) * pitch + w * 4u)
        return 0;
    for (i = 0; i < count; i++)
    {
        k = (unsigned int)indices[i] * 4u;
        for (c = 0; c < 4; c++)
            if (expanded[i * 4u + c] != palette[k + c])
                return 0;
    }
    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++)
        {
            ch = sk_channel(p->groups[indices[y * w + x]], q);
            dst = mask + y * pitch + 4 * x;
            for (c = 0; c < 4; c++)
                dst[c] = 0;
            if (ch < 4)
                dst[physical[ch]] = 255;
        }
    return 1;
}
static int sk_mask(const SKPalette* p, int complete, const unsigned char* indices, unsigned int index_bytes,
                   const unsigned char* palette, unsigned int palette_bytes, const unsigned char* expanded,
                   unsigned int expanded_bytes, unsigned int w, unsigned int h, unsigned char* mask,
                   unsigned int mask_bytes, unsigned int pitch)
{
    return sk_mask_project(p, &sk_default_projection, complete, indices, index_bytes, palette, palette_bytes, expanded,
                           expanded_bytes, w, h, mask, mask_bytes, pitch);
}
