/* Prebaked PSUSDF1/2: 16-byte header, sorted 32-byte keys, then R8 tiles.
 * No source font or original raster data. Hash only fixed-size native records. */
#define FS_PACK_MAX 20000u
#define FS_KEY_BYTES 32u
#define FS_PACK_TILE 6400u
#define FS_OUTLINE_TILE 112u
#define FS_OUTLINE_BYTES (FS_OUTLINE_TILE * FS_OUTLINE_TILE)
#define FS_OUTLINE_ATLAS 2048u
static u32 fs_be(const u8* p)
{
    return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3];
}
static u32 fs_le(const u8* p)
{
    return ((u32)p[3] << 24) | ((u32)p[2] << 16) | ((u32)p[1] << 8) | p[0];
}
static u32 fs_rotr(u32 x, u32 n)
{
    return (x >> n) | (x << (32 - n));
}
static void fs_hash_n(const u8* alpha, u32 len, u8* out)
{
    static const u32 k[64] = {
        0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
        0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u, 0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
        0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
        0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
        0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u, 0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
        0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
        0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
        0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u, 0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u};
    u32 h[8] = {0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au, 0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u};
    u32 blocks = (len + 9 + 63) / 64, bitlen = len * 8;
    for (u32 block = 0; block < blocks; block++)
    {
        u32 w[64];
        for (u32 i = 0; i < 16; i++)
        {
            u32 q = 0;
            for (u32 j = 0; j < 4; j++)
            {
                u32 p = block * 64 + i * 4 + j;
                u8 b = p < len                ? alpha[p]
                       : p == len             ? 128
                       : p == blocks * 64 - 2 ? (u8)(bitlen >> 8)
                       : p == blocks * 64 - 1 ? (u8)bitlen
                                              : 0;
                q = (q << 8) | b;
            }
            w[i] = q;
        }
        for (u32 i = 16; i < 64; i++)
        {
            u32 a = w[i - 15], b = w[i - 2];
            w[i] = w[i - 16] + (fs_rotr(a, 7) ^ fs_rotr(a, 18) ^ (a >> 3)) + w[i - 7] +
                   (fs_rotr(b, 17) ^ fs_rotr(b, 19) ^ (b >> 10));
        }
        u32 a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], z = h[7];
        for (u32 i = 0; i < 64; i++)
        {
            u32 t = z + (fs_rotr(e, 6) ^ fs_rotr(e, 11) ^ fs_rotr(e, 25)) + ((e & f) ^ (~e & g)) + k[i] + w[i];
            u32 s = (fs_rotr(a, 2) ^ fs_rotr(a, 13) ^ fs_rotr(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
            z = g;
            g = f;
            f = e;
            e = d + t;
            d = c;
            c = b;
            b = a;
            a = t + s;
        }
        h[0] += a;
        h[1] += b;
        h[2] += c;
        h[3] += d;
        h[4] += e;
        h[5] += f;
        h[6] += g;
        h[7] += z;
    }
    for (u32 i = 0; i < 32; i++)
        out[i] = (u8)(h[i / 4] >> (24 - 8 * (i % 4)));
}
static void fs_hash(const u8* alpha, u8* out)
{
    fs_hash_n(alpha, 400, out);
}
static int fs_keycmp(const u8* a, const u8* b)
{
    for (u32 i = 0; i < 32; i++)
        if (a[i] != b[i])
            return a[i] < b[i] ? -1 : 1;
    return 0;
}
static u32 fs_pack_kind(const u8* h)
{
    static const u8 magic[6] = {'P', 'S', 'U', 'S', 'D', 'F'};
    for (u32 i = 0; i < 6; i++)
        if (h[i] != magic[i])
            return 0;
    return !h[7] && (h[6] == '1' || h[6] == '2' || h[6] == '3' || h[6] == '4') ? (u32)(h[6] - '0') : 0;
}
static u32 fs_pack_bytes(u32 version)
{
    return version >= 3 ? FS_OUTLINE_BYTES : FS_PACK_TILE;
}
static u32 fs_pack_header(const u8* h)
{
    u32 n = fs_le(h + 8), kind = fs_pack_kind(h);
    return kind && n && n <= FS_PACK_MAX && fs_le(h + 12) == fs_pack_bytes(kind) ? n : 0;
}
static int fs_pack_keys(const u8* keys, u32 n)
{
    if (!keys || !n || n > FS_PACK_MAX)
        return 0;
    for (u32 i = 1; i < n; i++)
        if (fs_keycmp(keys + (i - 1) * 32, keys + i * 32) >= 0)
            return 0;
    return 1;
}
static int fs_pack_find(const u8* keys, u32 n, const u8* key)
{
    u32 lo = 0, hi = n;
    while (lo < hi)
    {
        u32 m = lo + (hi - lo) / 2;
        int c = fs_keycmp(keys + m * 32, key);
        if (c < 0)
            lo = m + 1;
        else if (c > 0)
            hi = m;
        else
            return (int)m;
    }
    return -1;
}
