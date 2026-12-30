/* PSUSDF3: source plane [-6,22] in native texel units, 4x, 112^2.
   Native UV endpoints are first/last texel indices, not a padded plane.
   Only full mode-0 rectangles may extend to the padded plane; preserve
   original clipped rectangles. The caller has validated corner topology. */
static int fs_outline_quad_to(const FSVertex* q, FSVertex* out, u32 cell, u32 width, u32 dest)
{
    float u0 = 20, v0 = 20, u1 = 0, v1 = 0, x0 = 32768, y0 = 32768, x1 = -32768, y1 = -32768;
    float ox = (float)((cell % 12) * 20), oy = (float)((cell / 12) * 20), a, b, c, d, sx, sy;
    int full;
    u32 corners = 0;
    if (!q || !out || cell >= 144 || dest >= 144 || width < 1 || width > 16)
        return 0;
    for (u32 i = 0; i < 4; i++)
    {
        float u = q[i].u * 256 - ox, v = q[i].v * 256 - oy;
        if (!(u >= 0 && u < 20 && v >= 0 && v < 20 && q[i].x >= -32768 && q[i].x <= 32768 && q[i].y >= -32768 &&
              q[i].y <= 32768 && q[i].rhw == 1) ||
            q[i].colour != q[0].colour || q[i].z != q[0].z)
            return 0;
        if (u < u0)
            u0 = u;
        if (u > u1)
            u1 = u;
        if (v < v0)
            v0 = v;
        if (v > v1)
            v1 = v;
        if (q[i].x < x0)
            x0 = q[i].x;
        if (q[i].x > x1)
            x1 = q[i].x;
        if (q[i].y < y0)
            y0 = q[i].y;
        if (q[i].y > y1)
            y1 = q[i].y;
    }
    /* Native size<18 (the normal 16 px UI text) adds one extra texel to both
     * axes and one pixel to both geometry extents: last U is width, last V is
     * 16. Clipped rectangles may end at that same right edge. */
    if (!(u1 > u0 && v1 > v0 && x1 > x0 && y1 > y0 && u1 <= width + .001f && v1 <= 16.001f))
        return 0;
    for (u32 i = 0; i < 4; i++)
    {
        float u = q[i].u * 256 - ox, v = q[i].v * 256 - oy;
        int right = u == u1, bottom = v == v1;
        if (u != (right ? u1 : u0) || v != (bottom ? v1 : v0) || q[i].x != (right ? x1 : x0) ||
            q[i].y != (bottom ? y1 : y0))
            return 0;
        corners |= 1u << (right + 2 * bottom);
    }
    if (corners != 15)
        return 0;
    a = u0;
    b = v0;
    c = u1 + 1;
    d = v1 + 1;
    sx = (x1 - x0) / (c - a);
    sy = (y1 - y0) / (d - b);
    if (!(sx > 0 && sy > 0 && sx <= 64 && sy <= 64))
        return 0;
    /* Full width and height: normal quads end at last U width-1, last V 15;
       native size<18 extends both axes by one texel (U width, V 16). Keep the
       native rectangle in the scale estimate. A clipped axis forbids
       extension on either axis. */
    full = u0 == 0 && v0 == 0 && ((u1 == (float)(width - 1) && v1 == 15) || (u1 == (float)width && v1 == 16));
    if (full)
    {
        a = b = -6;
        c = d = 22;
    }
    for (u32 i = 0; i < 4; i++)
    {
        int right = q[i].u * 256 - ox == u1, bottom = q[i].v * 256 - oy == v1;
        float u = right ? c : a, v = bottom ? d : b;
        out[i] = q[i];
        if (full)
        {
            out[i].x = x0 + (u - u0) * sx;
            out[i].y = y0 + (v - v0) * sy;
        }
        out[i].u = (((dest % 12) * 112) + (u + 6) * 4) / 2048;
        out[i].v = (((dest / 12) * 112) + (v + 6) * 4) / 2048;
    }
    return 1;
}

static int fs_outline_quad(const FSVertex* q, FSVertex* out, u32 cell, u32 width)
{
    return fs_outline_quad_to(q, out, cell, width, cell);
}
