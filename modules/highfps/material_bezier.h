/* Bounded subset of 73DD10 / 73D950. Six floats per key:
   time, value, incoming time/value offsets, outgoing time/value offsets.
   No native calls, no extrapolation or ambiguous time handles. */
static int bmc_bezier_segment(const u32* k, float t, u32* out)
{
    double t0 = bmc_float(k[0]), t1 = bmc_float(k[6]);
    double x0 = bmc_float(k[4]), x1 = bmc_float(k[8]), d = t1 - t0;
    double y0 = bmc_float(k[1]), y1 = bmc_float(k[7]);
    double v0 = bmc_float(k[5]), v1 = bmc_float(k[9]);
    double p, res, der, delta, a, b, c, s, q;
    float af, bf, cf, df, eps, a3, b2;
    u32 i;
    if (!(d > 0 && t >= t0 && t < t1 && x0 >= 0 && x1 <= 0 && x0 <= d + x1))
        return 0;
    df = (float)d;
    eps = df * (1.0f / 65536.0f);
    if (!(eps > 0))
        return 0;
    /* Native solver stores the time polynomial and its derivative
       coefficients as floats. Value polynomial stays in registers. */
    s = d + x1 - x0;
    q = x1 - x0;
    af = (float)(-2 * s - q);
    bf = (float)(3 * (s - x0));
    cf = (float)(3 * x0);
    a3 = (float)(3 * (double)af);
    b2 = (float)(2 * (double)bf);
    p = ((double)t - t0) / df;
    for (i = 0; i < 8u; i++)
    {
        res = (((double)af * p + bf) * p + cf) * p + t0 - t;
        if (i == 0u && res * res < (double)eps * eps)
            break;
        der = ((double)a3 * p + b2) * p + cf;
        if (!(der >= eps))
            return 0;
        /* The first Newton correction uses a stored float residual. */
        delta = (i == 0u ? (double)(float)res : res) / der;
        if (delta * delta <= 1.0 / 4294967296.0)
            break;
        p -= delta;
        if (!(p >= 0 && p <= 1))
            return 0;
    }
    if (i == 8u)
        return 0; /* Native fallback search is deliberately excluded. */
    res = (((double)af * p + bf) * p + cf) * p + t0 - t;
    if (!(res * res <= (double)eps * eps))
        return 0;
    s = y1 - y0 + v1 - v0;
    q = v1 - v0;
    a = -2 * s - q;
    b = 3 * (s - v0);
    c = 3 * v0;
    res = ((a * p + b) * p + c) * p + y0;
    if (!bmc_finite((float)res))
        return 0;
    out[0] = bmc_bits((float)res);
    return 1;
}
