#ifndef PSU_HIGHFPS_GLYPH_TAGS_H
#define PSU_HIGHFPS_GLYPH_TAGS_H
/* Exact object representation, including padding, matching the old byte
   snapshot. Byte assembly is alias-safe and supports unaligned storage. */
static unsigned b_tag_word(const unsigned char* p)
{
    return (unsigned)p[0] | (unsigned)p[1] << 8 | (unsigned)p[2] << 16 | (unsigned)p[3] << 24;
}
static unsigned b_tag_tail(const unsigned char* p, unsigned n)
{
    unsigned i, v = 0;
    for (i = 0; i < n; i++)
        v |= (unsigned)p[i] << (8 * i);
    return v;
}
static void b_tag_save(unsigned* dst, const unsigned char* src, unsigned bytes)
{
    unsigned i;
    for (i = 0; i < bytes / 4; i++)
        ((volatile unsigned*)dst)[i] = b_tag_word(src + 4 * i);
    if (bytes % 4)
        dst[i] = b_tag_tail(src + 4 * i, bytes % 4);
}
static int b_tag_equal(const unsigned* dst, const unsigned char* src, unsigned bytes)
{
    unsigned i;
    for (i = 0; i < bytes / 4; i++)
        if (dst[i] != b_tag_word(src + 4 * i))
            return 0;
    return !(bytes % 4) || dst[i] == b_tag_tail(src + 4 * i, bytes % 4);
}
#endif
