#define FS_CELL 20
#define FS_SCALE 4
#define FS_TILE (FS_CELL * FS_SCALE)
/* A clipped glyph must still lie within one 20-texel cell. Do not guess
 * atlas mapping for arbitrary sprites, cross-cell quads or malformed UVs. */
static int fs_cell(float u0, float v0, float u1, float v1)
{
    int x, y;
    if (!(u0 >= 0 && v0 >= 0 && u1 > u0 && v1 > v0 && u1 <= 240.0f / 256 && v1 <= 240.0f / 256))
        return -1;
    x = (int)((u0 + u1) * .5f * 256 / FS_CELL);
    y = (int)((v0 + v1) * .5f * 256 / FS_CELL);
    if (u0 * 256 < x * FS_CELL - .001f || u1 * 256 > (x + 1) * FS_CELL + .001f || v0 * 256 < y * FS_CELL - .001f ||
        v1 * 256 > (y + 1) * FS_CELL + .001f)
        return -1;
    return y * 12 + x;
}
