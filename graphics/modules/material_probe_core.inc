/* Native AOTI indexed expansion observer, no native writes. Reader must copy
 * exactly n readable bytes or fail; addresses are x86 native VAs. */
#define MT_LIMIT_PIXELS (1024u * 1024u)
typedef int (*MTRead)(unsigned int, void*, unsigned int);
typedef struct
{
    unsigned int collection, index, record, palette, indices, expanded, texture, w, h, bytes, format_flags, unique,
        index_hash, palette_hash, expanded_hash;
} MTScan;
static int mt_read(MTRead read, unsigned int addr, void* out, unsigned int n)
{
    return addr >= 0x10000u && n && addr <= 0xffffffffu - (n - 1) && read(addr, out, n);
}
static int mt_word(MTRead read, unsigned int addr, unsigned int* out)
{
    return mt_read(read, addr, out, 4);
}
static unsigned int mt_hash(unsigned int h, const unsigned char* p, unsigned int n)
{
    while (n--)
        h = (h ^ *p++) * 16777619u;
    return h;
}
static int mt_describe(MTRead read, unsigned int collection, unsigned int index, MTScan* out)
{
    unsigned int c[3], r[6], b[9], p[4], list[2], record, texture = 0, expanded, upload, n;
    MTScan result;
    if (!read || !out || index >= 256 || !mt_read(read, collection, c, 12) || index >= c[1] ||
        c[0] > 0xffffffffu - index * 24u)
        return 0;
    record = c[0] + index * 24u;
    if (!mt_read(read, record, r, 24) || (r[0] & 0x02000001u) != 0x02000000u || !r[1] || !r[2] || r[1] > 4096 ||
        r[2] > 4096 || r[1] > MT_LIMIT_PIXELS / r[2])
        return 0;
    n = r[1] * r[2];
    if (!mt_read(read, r[4], p, 16) || p[1] != 4 || p[2] != 256 || !(p[0] & 0x20000u) || !p[3] ||
        p[3] > 0xffffffffu - 1023u)
        return 0;
    if (!mt_read(read, c[2], b, 36) || index >= b[3] || b[7] > 0xffffffffu - index * 4u ||
        b[8] > 0xffffffffu - index * 4u || !mt_word(read, b[7] + index * 4u, &upload) || upload != n * 4u + 64u ||
        !mt_word(read, b[8] + index * 4u, &expanded))
        return 0;
    if (!mt_read(read, b[2], list, 8) || index >= list[0] || list[1] > 0xffffffffu - index * 96u - 32u ||
        !mt_word(read, list[1] + index * 96u + 32u, &texture) || !texture)
        return 0;
    if (r[5] > 0xffffffffu - (n - 1) || expanded > 0xffffffffu - (n * 4u - 1))
        return 0;
    result = (MTScan){collection, index, record, r[4], r[5], expanded, texture, r[1], r[2], n * 4, r[0], 0, 0, 0, 0};
    *out = result;
    return 1;
}
/* Full parity and fingerprints only for capture; the live mask packer
 * independently compares every byte from bulk snapshots. */
static int mt_scan(MTRead read, unsigned int collection, unsigned int index, MTScan* out)
{
    MTScan s;
    unsigned int p[4], n, i, j, k, take, unique = 0, ih = 2166136261u, ph = ih, eh = ih;
    unsigned char pal[1024], idx[256], rgba[1024], seen[256] = {0};
    if (!out || !mt_describe(read, collection, index, &s) || !mt_read(read, s.palette, p, 16) || p[1] != 4 ||
        p[2] != 256 || !(p[0] & 0x20000u) || !mt_read(read, p[3], pal, 1024))
        return 0;
    n = s.bytes / 4;
    for (i = 0; i < n; i += take)
    {
        take = n - i;
        if (take > 256)
            take = 256;
        if (!mt_read(read, s.indices + i, idx, take) || !mt_read(read, s.expanded + 4 * i, rgba, 4 * take))
            return 0;
        for (j = 0; j < take; j++)
        {
            k = idx[j];
            if (!seen[k])
            {
                seen[k] = 1;
                unique++;
            }
            for (unsigned int z = 0; z < 4; z++)
                if (rgba[j * 4 + z] != pal[k * 4 + z])
                    return 0;
        }
        ih = mt_hash(ih, idx, take);
        eh = mt_hash(eh, rgba, 4 * take);
    }
    ph = mt_hash(ph, pal, 1024);
    s.unique = unique;
    s.index_hash = ih;
    s.palette_hash = ph;
    s.expanded_hash = eh;
    *out = s;
    return 1;
}
