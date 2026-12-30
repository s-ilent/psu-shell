/* Count newly written bytes one coverage-map byte at a time. Overlapping
 * native copies keep exact coverage; no padding is marked by this helper. */
static u32 gu_pop8(u32 v)
{
    v = v - ((v >> 1) & 0x55u);
    v = (v & 0x33u) + ((v >> 2) & 0x33u);
    return (v + (v >> 4)) & 15u;
}
static u32 gu_mark_byte(u8* bits, u32 mask)
{
    u32 old = *bits;
    *bits = (u8)(old | mask);
    return gu_pop8(mask & ~old);
}
static u32 gu_mark_span(u8* bits, u32 start, u32 length)
{
    u32 newly = 0;
    if (!length)
        return 0;
    if (start & 7u)
    {
        u32 n = 8u - (start & 7u);
        if (n > length)
            n = length;
        newly += gu_mark_byte(bits + (start >> 3), ((1u << n) - 1u) << (start & 7u));
        start += n;
        length -= n;
    }
    while (length >= 8)
    {
        newly += gu_mark_byte(bits + (start >> 3), 255u);
        start += 8;
        length -= 8;
    }
    if (length)
        newly += gu_mark_byte(bits + (start >> 3), (1u << length) - 1u);
    return newly;
}
