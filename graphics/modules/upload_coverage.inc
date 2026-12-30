/* One bit per byte written by the native CPU upload. Never infer coverage
 * of a destination stride from the size of the source vertex record. */
static int gu_covered_span(const u8* bits, u32 bytes, u32 start, u32 length)
{
    if (!bits || start > bytes || length > bytes - start)
        return 0;
    while (length && (start & 7))
    {
        if (!(bits[start >> 3] & (1u << (start & 7))))
            return 0;
        start++;
        length--;
    }
    while (length >= 8)
    {
        if (bits[start >> 3] != 255)
            return 0;
        start += 8;
        length -= 8;
    }
    while (length)
    {
        if (!(bits[start >> 3] & (1u << (start & 7))))
            return 0;
        start++;
        length--;
    }
    return 1;
}
/* D3DVERTEXELEMENT9, two DWORDs per entry, END = {0xff,0x11}.
 * Partial mirrors may omit padding, but never bytes used by any declared
 * element. Reject multistream, non-default methods, and unknown types. */
static int gu_covered_vertices(const u8* bits, u32 bytes, u32 start, u32 stride, u32 count, const u32* decl, u32 n)
{
    static const u8 widths[] = {4, 8, 12, 16, 4, 4, 4, 8, 4, 4, 8, 4, 8, 4, 4, 4, 8};
    u32 offsets[64], sizes[64];
    if (!bits || !decl || n < 2 || n > 65 || !stride || !count || start > bytes || count > (bytes - start) / stride ||
        decl[2 * (n - 1)] != 0xff || decl[2 * (n - 1) + 1] != 0x11)
        return 0;
    for (u32 i = 0; i < n - 1; i++)
    {
        u32 a = decl[2 * i], b = decl[2 * i + 1], type = b & 255, offset = a >> 16;
        if ((a & 65535) || (b & 0xff00) || type >= sizeof(widths) || offset > stride || widths[type] > stride - offset)
            return 0;
        offsets[i] = offset;
        sizes[i] = widths[type];
    }
    for (u32 v = 0; v < count; v++)
        for (u32 i = 0; i < n - 1; i++)
            if (!gu_covered_span(bits, bytes, start + v * stride + offsets[i], sizes[i]))
                return 0;
    return 1;
}
