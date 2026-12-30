/* Bounded per-frame samples of the original fixed-function lighting contract.
 * Observational only, uses SDK IDirect3DDevice9 methods and raw float bits.
 * Each layout gets up to four snapshots, and at most sixteen per frame. */
static u32 gl_frame = 0xffffffffu, gl_count, gl_layout[16];
static void gl_words(const char* kind, u32 id, u32 index, const u32* words, u32 n)
{
    char line[520], *p = g_num(put(line, kind), " sample=", id);
    u32 j;
    p = g_num(p, " index=", index);
    for (j = 0; j < n; j++)
        p = g_hex(p, " ", words[j]);
    g_emit(line, p);
}
static void gl_capture(void* d, u32 site, u32 fvf, void* vs, void* ps, u32 z)
{
    u32 i, j, id, lighting = 0, blend = 0, indexed = 0, data[26], same = 0;
    char b[400], *p;
    Gget get = GM(d, 58, Gget);
    GHR h;
    static const u32 states[] = {139, 141, 142, 143, 145, 146, 147, 148, 151, 167, 28, 34, 35, 36, 37, 38, 48, 140};
    if (!gl_enabled || vs || ps || !z || !(fvf & 0x10) || (fvf & 0x400e) == 4 ||
        (site != 0x724947u && site != 0x7248b3u))
        return;
    if (get(d, 137, &lighting) < 0 || !lighting)
        return;
    if (gl_frame != g_frames)
    {
        gl_frame = g_frames;
        gl_count = 0;
    }
    for (i = 0; i < gl_count; i++)
        if (gl_layout[i] == fvf)
            same++;
    if (gl_count >= 16 || same >= 4)
        return;
    if (!g_trace())
        return;
    id = gl_count;
    gl_layout[gl_count++] = fvf;
    get(d, 151, &blend);
    get(d, 167, &indexed);
    p = g_num(put(b, "lighting_sample"), " sample=", id);
    p = g_hex(p, " site=", site);
    p = g_hex(p, " fvf=", fvf);
    p = g_num(p, " vertex_blend=", blend);
    p = g_num(p, " indexed_blend=", indexed);
    g_emit(b, p);
    h = GM(d, 50, Gout)(d, data);
    if (h >= 0 && g_trace())
        gl_words("lighting_material", id, 0, data, 17);
    for (i = 0; i < COUNT(states); i++)
    {
        data[i] = 0xffffffffu;
        get(d, states[i], &data[i]);
    }
    if (g_trace())
        gl_words("lighting_states", id, 0, data, COUNT(states));
    for (i = 0; i < 8; i++)
    {
        u32 enabled = 0;
        if (GM(d, 54, Gget)(d, i, &enabled) < 0 || !enabled)
            continue;
        if (GM(d, 52, Gget)(d, i, data) >= 0 && g_trace())
            gl_words("lighting_light", id, i, data, 26);
    }
    /* View, projection and the first four world matrices. Indexed palettes
       need further capture; do not imply these four represent all bones. */
    for (j = 0; j < 6; j++)
    {
        i = j == 0 ? 2 : j == 1 ? 3 : 254 + j;
        if (GM(d, 45, Gget)(d, i, data) >= 0 && g_trace())
            gl_words("lighting_matrix", id, i, data, 16);
    }
}
