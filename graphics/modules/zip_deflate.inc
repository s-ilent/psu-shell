/* Minimal RFC 1951 fixed-Huffman encoder for capture files. Each 64 KiB
 * chunk gets a fresh dictionary. No dependency, no persistent allocation.
 * PNGs bypass this encoder; lossless DDS/log compression is the goal. */
typedef struct
{
    u8 in[65536], out[65536];
    u32 head[65536], prev[65536];
    u32 used, bits, nbits;
    int ok;
    HANDLE file;
    u32* pos;
} GDeflate;
static void zd_flush(GDeflate* z)
{
    if (z->used && z->ok)
        z->ok = gz_write(z->file, z->out, z->used, z->pos);
    z->used = 0;
}
static void zd_byte(GDeflate* z, u32 v)
{
    z->out[z->used++] = (u8)v;
    if (z->used == 65536)
        zd_flush(z);
}
static void zd_bits(GDeflate* z, u32 v, u32 n)
{
    z->bits |= v << z->nbits;
    z->nbits += n;
    while (z->nbits >= 8)
    {
        zd_byte(z, z->bits);
        z->bits >>= 8;
        z->nbits -= 8;
    }
}
static u32 zd_reverse(u32 x, u32 n)
{
    u32 r = 0;
    while (n--)
    {
        r = (r << 1) | (x & 1);
        x >>= 1;
    }
    return r;
}
static void zd_symbol(GDeflate* z, u32 s)
{
    u32 c, n;
    if (s < 144)
    {
        c = 0x30 + s;
        n = 8;
    }
    else if (s < 256)
    {
        c = 0x190 + s - 144;
        n = 9;
    }
    else if (s < 280)
    {
        c = s - 256;
        n = 7;
    }
    else
    {
        c = 0xc0 + s - 280;
        n = 8;
    }
    zd_bits(z, zd_reverse(c, n), n);
}
static void zd_match(GDeflate* z, u32 len, u32 dist)
{
    static const u32 lb[] = {3,  4,  5,  6,  7,  8,  9,  10, 11,  13,  15,  17,  19,  23, 27,
                             31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
    static const u8 le[] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
    static const u32 db[] = {1,   2,   3,   4,   5,   7,    9,    13,   17,   25,   33,   49,   65,    97,    129,
                             193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
    u32 a = 28, b = 29, e;
    while (lb[a] > len)
        a--;
    zd_symbol(z, 257 + a);
    zd_bits(z, len - lb[a], le[a]);
    while (db[b] > dist)
        b--;
    zd_bits(z, zd_reverse(b, 5), 5);
    e = b < 4 ? 0 : (b / 2 - 1);
    zd_bits(z, dist - db[b], e);
}
static u32 zd_hash(const u8* p)
{
    return ((u32)p[0] * 251u * 251u + (u32)p[1] * 251u + p[2]) & 65535u;
}
static void zd_insert(GDeflate* z, u32 p, u32 n)
{
    if (p + 2 < n)
    {
        u32 h = zd_hash(z->in + p);
        z->prev[p] = z->head[h];
        z->head[h] = p + 1;
    }
}
static void zd_block(GDeflate* z, u32 n)
{
    u32 p = 0, i;
    for (i = 0; i < 65536; i++)
        ((volatile u32*)z->head)[i] = 0;
    zd_bits(z, 2, 3); /* non-final fixed block */
    while (p < n && z->ok)
    {
        u32 best = 2, dist = 0, limit = n - p, chain = 0;
        if (limit > 258)
            limit = 258;
        if (limit >= 3)
        {
            u32 q = z->head[zd_hash(z->in + p)];
            while (q && chain++ < 32)
            {
                u32 at = q - 1, k = 0, d = p - at;
                if (d > 32768)
                    break;
                if (z->in[at + best] == z->in[p + best] && z->in[at] == z->in[p])
                {
                    while (k < limit && z->in[at + k] == z->in[p + k])
                        k++;
                    if (k > best)
                    {
                        best = k;
                        dist = d;
                        if (k == limit)
                            break;
                    }
                }
                q = z->prev[at];
            }
        }
        if (best >= 3)
        {
            zd_match(z, best, dist);
            for (i = 0; i < best; i++)
                zd_insert(z, p + i, n);
            p += best;
        }
        else
        {
            zd_symbol(z, z->in[p]);
            zd_insert(z, p, n);
            p++;
        }
    }
    zd_symbol(z, 256);
}
static void zd_end(GDeflate* z)
{
    zd_bits(z, 3, 3);
    zd_symbol(z, 256);
    if (z->nbits)
        zd_byte(z, z->bits);
    zd_flush(z);
}
