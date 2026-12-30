/* Private baked affine palettes, from B3.4. Reject scale/shear and large
   rotations; source matrices and animation indices are never changed here. */
#define B_POSE_MAX 256u
static int b_pose_basis(const float* a, const float* b, const double x[3][3], const double y[3][3], float* out,
                        double phase)
{
    double r[3][3], d;
    int i, j;
    for (i = 0; i < 2; i++)
        for (j = 0; j < 3; j++)
            r[i][j] = x[i][j] + phase * (y[i][j] - x[i][j]);
    for (i = 0; i < 2; i++)
    {
        double n = bca_dot(r[i], r[i]), s = 1;
        int k;
        if (!(n > .74 && n < 1.01))
            return 0;
        for (k = 0; k < 6; k++)
            s *= 1.5 - .5 * n * s * s;
        for (j = 0; j < 3; j++)
            r[i][j] *= s;
    }
    d = bca_dot(r[0], r[1]);
    for (j = 0; j < 3; j++)
        r[1][j] -= d * r[0][j];
    if (!bca_normalize(r[1]))
        return 0;
    r[2][0] = r[0][1] * r[1][2] - r[0][2] * r[1][1];
    r[2][1] = r[0][2] * r[1][0] - r[0][0] * r[1][2];
    r[2][2] = r[0][0] * r[1][1] - r[0][1] * r[1][0];
    for (i = 0; i < 16; i++)
        out[i] = 0;
    for (i = 0; i < 3; i++)
    {
        for (j = 0; j < 3; j++)
            out[4 * i + j] = (float)r[i][j];
        out[12 + i] = (float)((double)a[12 + i] + phase * ((double)b[12 + i] - a[12 + i]));
    }
    out[15] = 1;
    return 1;
}
static int b_pose_at(const float* a, const float* b, float* out, double phase)
{
    double x[3][3], y[3][3], p[3], q[3], trace = 0;
    int i;
    if (!(phase > 0 && phase < 1) || !bca_decode(a, x, p) || !bca_decode(b, y, q))
        return 0;
    for (i = 0; i < 3; i++)
        trace += bca_dot(x[i], y[i]);
    if (trace < 2.0)
        return 0;
    return b_pose_basis(a, b, x, y, out, phase);
}
static int b_pose_validated_at(const float* a, const float* b, float* out, double phase)
{
    double x[3][3], y[3][3];
    int i, j;
    for (i = 0; i < 2; i++)
        for (j = 0; j < 3; j++)
        {
            x[i][j] = a[4 * i + j];
            y[i][j] = b[4 * i + j];
        }
    return b_pose_basis(a, b, x, y, out, phase);
}
static int b_pose_palette_at(const float* a, const float* b, float* out, u32 n, double phase)
{
    u32 i;
    if (!a || !b || !out || !n || n > B_POSE_MAX)
        return 0;
    for (i = 0; i < n; i++)
        if (!b_pose_at(a + 16 * i, b + 16 * i, out + 16 * i, phase))
            return 0;
    return 1;
}
static int b_pose_next(int frame, int count)
{
    return frame >= 0 && count > 1 && frame < count ? (frame + 1 == count ? 0 : frame + 1) : -1;
}
/* A baked source may be shared by multiple actors, but its address alone is
   not proof of identity. Retain bounded private snapshots and compare every
   word on each hit, after the caller validates both native spans. No native
   pointer is dereferenced outside the current draw. */
#define B_POSE_CACHE_CAP 8u
#define B_POSE_WORDS (B_POSE_MAX * 16u)
typedef struct
{
    u32 frame, src, next, n;
    float a[B_POSE_WORDS], b[B_POSE_WORDS];
} BPoseCache;
static u32 b_pose_word(float f)
{
    union
    {
        float f;
        u32 u;
    } v;
    v.f = f;
    return v.u;
}
static int b_pose_same(const float* a, const float* b, u32 n)
{
    u32 i;
    for (i = 0; i < n; i++)
        if (b_pose_word(a[i]) != b_pose_word(b[i]))
            return 0;
    return 1;
}
static void b_pose_copy(volatile float* out, const float* in, u32 n)
{
    u32 i;
    for (i = 0; i < n; i++)
        out[i] = in[i];
}
static int b_pose_cached_at(BPoseCache* cache, u32 frame, u32 src, u32 next, const float* a, const float* b, float* out,
                            u32 n, double phase)
{
    BPoseCache* c;
    u32 i;
    if (!frame || !src || !next || !a || !b || !out || !n || n > B_POSE_MAX || !(phase > 0 && phase < 1))
        return 0;
    c = cache + (((src >> 6) ^ (next >> 9) ^ (src >> 15) ^ n) & (B_POSE_CACHE_CAP - 1u));
    if (c->frame == frame && c->src == src && c->next == next && c->n == n && b_pose_same(c->a, a, n * 16u) &&
        b_pose_same(c->b, b, n * 16u))
    {
        for (i = 0; i < n; i++)
            if (!b_pose_validated_at(c->a + 16 * i, c->b + 16 * i, out + 16 * i, phase))
                return 0;
        return 1;
    }
    c->frame = 0;
    b_pose_copy(c->a, a, n * 16u);
    b_pose_copy(c->b, b, n * 16u);
    if (!b_pose_palette_at(c->a, c->b, out, n, phase))
        return 0;
    c->src = src;
    c->next = next;
    c->n = n;
    c->frame = frame;
    return 1;
}
