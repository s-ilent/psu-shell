/* Include after skin_mask_core.inc. Native groups remain lossless on CPU.
 * Nine response families; four eye groups share one response, not provenance.
 * Each physical BGRA channel holds up to three ordered range centres.
 * Code zero = no contribution; filter then decode piecewise linear tents.
 * Approximate when a footprint crosses non-adjacent centres. */
#define MR_N 9u
#define MR_NONE 0u
static const unsigned int mr_groups[MR_N] = {SK_ORGANIC,   SK_CAST,      SK_HAIR,     SK_EYES,    SK_BROWS,
                                             SK_MOUSTACHE, SK_PROTECTOR, SK_CAST_SUB, SK_CAST_CAM};
typedef struct
{
    unsigned char count[4], family[4][3];
} MRLayout;
static unsigned int mr_family(unsigned int tag)
{
    unsigned int i;
    if (!tag)
        return 0;
    for (i = 0; i < MR_N; i++)
        if (!(tag & ~mr_groups[i]))
            return i + 1;
    return 0;
}
static unsigned int mr_code(unsigned int n, unsigned int lane)
{
    return (255u * lane + n / 2u) / n;
}
static int mr_layout_valid(const MRLayout* l, unsigned int* present)
{
    unsigned int c, j, id, seen = 0;
    if (!l)
        return 0;
    for (c = 0; c < 4; c++)
    {
        if (l->count[c] > 3)
            return 0;
        for (j = 0; j < 3; j++)
        {
            id = l->family[c][j];
            if (j >= l->count[c])
            {
                if (id)
                    return 0;
                continue;
            }
            if (!id || id > MR_N || (seen & (1u << id)))
                return 0;
            seen |= 1u << id;
        }
    }
    *present = seen;
    return 1;
}
/* Penalize observed edges that cross an intervening range, including edges
 * to zero (materials on other channels). Not a mipmap/mesh proof. */
static unsigned long long mr_cost(const MRLayout* l, const unsigned int e[MR_N + 1][MR_N + 1])
{
    unsigned int c, j, a, b, rank[MR_N + 1], gap;
    unsigned long long cost = 0;
    for (c = 0; c < 4; c++)
    {
        for (a = 0; a <= MR_N; a++)
            rank[a] = 0;
        for (j = 0; j < l->count[c]; j++)
            rank[l->family[c][j]] = j + 1;
        for (a = 0; a <= MR_N; a++)
            for (b = a + 1; b <= MR_N; b++)
            {
                gap = rank[a] > rank[b] ? rank[a] - rank[b] : rank[b] - rank[a];
                if (gap > 1)
                    cost += (unsigned long long)(gap - 1) * e[a][b];
            }
    }
    return cost;
}
static int mr_plan(const SKPalette* p, int complete, const unsigned char* idx, unsigned int bytes, unsigned int w,
                   unsigned int h, MRLayout* out)
{
    unsigned int e[MR_N + 1][MR_N + 1], degree[MR_N + 1] = {0}, f[SK_PALETTE], seen = 0, done = 0, i, x, y, a, b, c, j,
                                                      k, pick, used, choice_n;
    unsigned long long score, best;
    MRLayout l = {{0}, {{0}}}, trial, choice;
    if (!p || !out || !idx || !complete || p->entries != SK_PALETTE || !w || !h || w > SK_MAX_DIM || h > SK_MAX_DIM ||
        bytes != w * h)
        return 0;
    for (i = 0; i < SK_PALETTE; i++)
        f[i] = mr_family(p->groups[i]);
    /* No edge can be ambiguous when every family has its own channel. */
    for (i = 0; i < bytes; i++)
    {
        a = f[idx[i]];
        if (a)
            seen |= 1u << a;
    }
    for (a = 1, c = 0; a <= MR_N; a++)
        if (seen & (1u << a))
            c++;
    if (c <= 4)
    {
        for (a = 1, c = 0; a <= MR_N; a++)
            if (seen & (1u << a))
            {
                l.count[c] = 1;
                l.family[c++][0] = (unsigned char)a;
            }
        *out = l;
        return 1;
    }
    for (i = 0; i < MR_N + 1; i++)
        for (j = 0; j < MR_N + 1; j++)
            ((volatile unsigned int*)e[i])[j] = 0;
    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++)
        {
            a = f[idx[y * w + x]];
            /* Include wrapped edge adjacency conservatively; diagonals too. */
            for (i = 0; i < 4; i++)
            {
                unsigned int xx = x + (i != 1), yy = y + (i != 0);
                if (xx == w)
                    xx = 0;
                if (yy == h)
                    yy = 0;
                if (i == 3)
                    xx = x ? x - 1 : w - 1;
                b = f[idx[yy * w + xx]];
                if (a == b)
                    continue;
                e[a < b ? a : b][a < b ? b : a]++;
                degree[a]++;
                degree[b]++;
            }
        }
    while (done != seen)
    {
        pick = 0;
        for (a = 1; a <= MR_N; a++)
            if ((seen & (1u << a)) && !(done & (1u << a)) && (!pick || degree[a] > degree[pick]))
                pick = a;
        best = ~0ull;
        choice_n = 4;
        for (c = 0; c < 4; c++)
        {
            used = l.count[c];
            if (used == 3)
                continue;
            for (j = 0; j <= used; j++)
            {
                trial = l;
                trial.count[c]++;
                for (k = used; k > j; k--)
                    trial.family[c][k] = trial.family[c][k - 1];
                trial.family[c][j] = (unsigned char)pick;
                score = mr_cost(&trial, e);
                if (score < best || (score == best && used < choice_n))
                {
                    best = score;
                    choice = trial;
                    choice_n = used;
                }
            }
        }
        l = choice;
        done |= 1u << pick;
    }
    *out = l;
    return 1;
}
static int mr_pack(const SKPalette* p, const MRLayout* l, int complete, const unsigned char* idx, unsigned int bytes,
                   const unsigned char* pal, unsigned int palbytes, const unsigned char* expanded,
                   unsigned int expbytes, unsigned int w, unsigned int h, unsigned char* mask, unsigned int maskbytes,
                   unsigned int pitch)
{
    static const unsigned char phys[4] = {2, 1, 0, 3};
    unsigned char enc[MR_N + 1][4] = {{0}};
    unsigned int present, c, j, i, k, x, y, a, f[SK_PALETTE];
    if (!p || !complete || !idx || !pal || !expanded || !mask || !mr_layout_valid(l, &present) ||
        p->entries != SK_PALETTE || palbytes != 1024 || !w || !h || w > SK_MAX_DIM || h > SK_MAX_DIM ||
        bytes != w * h || expbytes != bytes * 4u || pitch < w * 4u || pitch > SK_MAX_DIM * 8u ||
        maskbytes < (h - 1) * pitch + w * 4u)
        return 0;
    for (i = 0; i < SK_PALETTE; i++)
        f[i] = mr_family(p->groups[i]);
    for (c = 0; c < 4; c++)
        for (j = 0; j < l->count[c]; j++)
            enc[l->family[c][j]][phys[c]] = (unsigned char)mr_code(l->count[c], j + 1);
    for (i = 0; i < bytes; i++)
    {
        a = f[idx[i]];
        if (a && !(present & (1u << a)))
            return 0;
        k = idx[i] * 4u;
        for (c = 0; c < 4; c++)
            if (expanded[i * 4u + c] != pal[k + c])
                return 0;
    }
    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++)
        {
            a = f[idx[y * w + x]];
            for (c = 0; c < 4; c++)
                mask[y * pitch + 4 * x + c] = enc[a][c];
        }
    return 1;
}
/* Scalar sample in byte units; mirrors MaterialRangeWeights HLSL. */
static float mr_weight(float sample, unsigned int n, unsigned int lane)
{
    float mid, lo, hi, a, b;
    if (!n || n > 3 || !lane || lane > n)
        return 0;
    mid = (float)mr_code(n, lane);
    lo = (float)mr_code(n, lane - 1);
    a = (sample - lo) / (mid - lo);
    b = 1;
    if (lane < n)
    {
        hi = (float)mr_code(n, lane + 1);
        b = (hi - sample) / (hi - mid);
    }
    a = a < b ? a : b;
    return a < 0 ? 0 : a > 1 ? 1 : a;
}
