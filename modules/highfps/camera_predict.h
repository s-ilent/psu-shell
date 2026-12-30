/* Render-only prediction, not delayed interpolation. No engine memory access. */
static double bca_abs(double x)
{
    return x < 0 ? -x : x;
}
static double bca_dot(const double* a, const double* b)
{
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}
static int bca_normalize(double* v)
{
    double n = bca_dot(v, v), r = 1;
    int i;
    if (!(n > .8 && n < 1.2))
        return 0;
    for (i = 0; i < 5; i++)
        r *= 1.5 - .5 * n * r * r;
    for (i = 0; i < 3; i++)
        v[i] *= r;
    return 1;
}
static int bca_decode(const float* m, double r[3][3], double* p)
{
    int i, j, k;
    double det;
    for (i = 0; i < 16; i++)
        if (!(m[i] >= -10000000.f && m[i] <= 10000000.f))
            return 0;
    if (bca_abs(m[3]) + bca_abs(m[7]) + bca_abs(m[11]) + bca_abs(m[15] - 1) > 1e-4)
        return 0;
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            r[i][j] = m[4 * i + j];
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            if (bca_abs(bca_dot(r[i], r[j]) - (i == j)) > 1e-3)
                return 0;
    det = r[0][0] * (r[1][1] * r[2][2] - r[1][2] * r[2][1]) - r[0][1] * (r[1][0] * r[2][2] - r[1][2] * r[2][0]) +
          r[0][2] * (r[1][0] * r[2][1] - r[1][1] * r[2][0]);
    if (bca_abs(det - 1) > 1e-3)
        return 0;
    for (i = 0; i < 3; i++)
    {
        p[i] = 0;
        for (k = 0; k < 3; k++)
            p[i] -= m[12 + k] * r[i][k];
    }
    return 1;
}
static void bca_derived(const float* m, const double* p, float* inv, float* dir)
{
    int i, j;
    for (i = 0; i < 16; i++)
        inv[i] = 0;
    for (i = 0; i < 3; i++)
    {
        for (j = 0; j < 3; j++)
            inv[4 * i + j] = m[4 * j + i];
        inv[12 + i] = (float)p[i];
        dir[i] = -m[4 * i + 2];
        dir[3 + i] = m[4 * i + 1];
    }
    inv[15] = 1;
}
static int bca_consistent(const float* m, const float* inv, const float* dir)
{
    double r[3][3], p[3];
    float i[16], d[6];
    int k;
    if (!bca_decode(m, r, p))
        return 0;
    bca_derived(m, p, i, d);
    for (k = 0; k < 16; k++)
        if (!(bca_abs((double)i[k] - inv[k]) < (k >= 12 ? .02 : .002)))
            return 0;
    for (k = 0; k < 6; k++)
        if (!(bca_abs((double)d[k] - dir[k]) < .002))
            return 0;
    return 1;
}
static int bca_predict_at(const float* prev, const float* curr, float* out, float* inv, float* dir, double phase)
{
    double a[3][3], b[3][3], c[3][3], p[3], q[3], delta[3], trace = 0, d;
    int i, j, k;
    if (!(phase > 0 && phase < 1) || !bca_decode(prev, a, p) || !bca_decode(curr, b, q))
        return 0;
    for (i = 0; i < 3; i++)
    {
        delta[i] = q[i] - p[i];
        trace += bca_dot(a[i], b[i]);
    }
    if (bca_dot(delta, delta) > 25 || trace < 2.984807753)
        return 0;
    for (i = 0; i < 2; i++)
        for (j = 0; j < 3; j++)
            c[i][j] = b[i][j] + phase * (b[i][j] - a[i][j]);
    if (!bca_normalize(c[0]))
        return 0;
    d = bca_dot(c[0], c[1]);
    for (j = 0; j < 3; j++)
        c[1][j] -= d * c[0][j];
    if (!bca_normalize(c[1]))
        return 0;
    c[2][0] = c[0][1] * c[1][2] - c[0][2] * c[1][1];
    c[2][1] = c[0][2] * c[1][0] - c[0][0] * c[1][2];
    c[2][2] = c[0][0] * c[1][1] - c[0][1] * c[1][0];
    for (i = 0; i < 3; i++)
        q[i] += phase * delta[i];
    for (i = 0; i < 16; i++)
        out[i] = 0;
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            out[4 * i + j] = (float)c[i][j];
    for (j = 0; j < 3; j++)
    {
        d = 0;
        for (k = 0; k < 3; k++)
            d -= q[k] * c[k][j];
        out[12 + j] = (float)d;
    }
    out[15] = 1;
    bca_derived(out, q, inv, dir);
    return 1;
}
static int bca_predict(const float* prev, const float* curr, float* out, float* inv, float* dir)
{
    return bca_predict_at(prev, curr, out, inv, dir, .5);
}
