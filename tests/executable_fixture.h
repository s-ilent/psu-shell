/* Test-only synthetic header. Not a dump of PSUC.exe. Keep actual-file paths
 * supported by both host gates, so they can be rerun when the reference returns. */
static void fixture_u16(u8* p, u32 n)
{
    p[0] = (u8)n;
    p[1] = (u8)(n >> 8);
}
static void fixture_u32(u8* p, u32 n)
{
    fixture_u16(p, n);
    fixture_u16(p + 2, n >> 16);
}
static void fixture_clementine_header(u8* h)
{
    const u32 pe = 0x80;
    memset(h, 0, 4096);
    fixture_u16(h, 0x5a4d);
    fixture_u32(h + 60, pe);
    fixture_u32(h + pe, 0x4550);
    fixture_u16(h + pe + 4, 0x14c);
    fixture_u16(h + pe + 6, 8);
    fixture_u32(h + pe + 8, 0x4fdef33a);
    fixture_u16(h + pe + 20, 224);
    fixture_u16(h + pe + 24, 0x10b);
    fixture_u32(h + pe + 40, 0x3f9b16);
    fixture_u32(h + pe + 52, 0x400000);
    fixture_u32(h + pe + 80, 0x8f5000);
}
