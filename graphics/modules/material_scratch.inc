/* Short-lived provenance for the two shared native work palettes.
 * Only exact, consecutive hair/brow/eye writer chains may transfer tags.
 * No registry entry survives a chain; never classify by destination index. */
typedef struct
{
    unsigned int phase, family, frame, palette[2], data[2];
    SKSnapshot snap[2];
} MSTemp;
static MSTemp mst;
static void mst_clear(void)
{
    mst.phase = 0;
}
static unsigned int mst_step(unsigned int site, unsigned int* family, unsigned int* n, unsigned int* start)
{
    switch (site)
    {
    case 0x54023b:
    case 0x5402d0:
    case 0x540345:
        *family = SK_HAIR;
        *n = 160;
        *start = 96;
        return site == 0x54023b ? 1 : site == 0x5402d0 ? 2 : 3;
    case 0x540473:
    case 0x5404e4:
    case 0x54052c:
        *family = SK_BROWS;
        *n = 16;
        *start = 176;
        return site == 0x540473 ? 1 : site == 0x5404e4 ? 2 : 3;
    case 0x540685:
    case 0x540715:
    case 0x540789:
        *family = SK_EYES;
        *n = 16;
        *start = 192;
        return site == 0x540685 ? 1 : site == 0x540715 ? 2 : 3;
    default:
        return 0;
    }
}
static int mst_tags(const SKPalette* p, unsigned int n, unsigned int family)
{
    unsigned int i;
    for (i = 0; i < n; i++)
        if (!p->groups[i] || (p->groups[i] & ~family))
            return 0;
    return 1;
}
/* Return an ordinary verified write even when the scratch proof fails, so
 * native destination provenance is updated conservatively rather than retained. */
static MGWrite* mst_begin(MTRead read, unsigned int site, unsigned int frame, unsigned int kind, unsigned int dst,
                          unsigned int src, unsigned int start, unsigned int offset, unsigned int n,
                          unsigned int contributors, unsigned int (*bank)(unsigned int))
{
    unsigned int family = 0, want = 0, final = 0, step = mst_step(site, &family, &want, &final), p[2], d[6], i, j, data;
    SKSnapshot check;
    MGWrite* w;
    if (step == 1 || !step || mst.family != family || mst.frame != frame || mst.phase + 1 != step)
        mst_clear();
    w = mg_begin(read, kind, dst, src, start, offset, n, contributors, bank);
    if (!w || !step || kind != 3 || n != want || w->sa || w->sb || !mt_read(read, 0xd53560u, p, 8) || !p[0] || !p[1] ||
        p[0] == p[1])
        goto fail;
    if (step < 3)
    {
        if (start || dst != p[step - 1] || w->serial || w->dst.tags.entries != 256 ||
            !mst_tags(&w->a.tags, n, family) || !mst_tags(&w->b.tags, n, family))
            goto fail;
        for (i = 0; i < MG_MAX; i++)
            if (mg_entries[i].serial && mg_entries[i].data == w->data)
                goto fail;
        if (step == 2 && (mst.phase != 1 || mst.palette[0] != p[0] || mst.palette[1] != p[1] || w->data == mst.data[0]))
            goto fail;
        mst.family = family;
        mst.frame = frame;
        mst.palette[0] = p[0];
        mst.palette[1] = p[1];
        /* phase 4/5 denote in-flight verified writes; only finish advances. */
        mst.phase = step + 3;
        return w;
    }
    if (mst.phase != 2 || w->data == mst.data[0] || w->data == mst.data[1] || start != final || !w->serial ||
        dst == p[0] || dst == p[1] || p[0] != mst.palette[0] || p[1] != mst.palette[1] || !mt_read(read, src, d, 24))
        goto fail;
    if (!((d[0] == p[0] && d[3] == p[1]) || (d[0] == p[1] && d[3] == p[0])))
        goto fail;
    for (i = 0; i < 2; i++)
    {
        j = d[i * 3] == p[0] ? 0 : 1;
        if (!mg_read_palette(read, p[j], &data, &check, ~0u) || data != mst.data[j] || check.tags.entries != 256 ||
            !mg_equal(check.rgba, mst.snap[j].rgba, 1024))
            goto fail;
    }
    /* Exact pre-image snapshots already read by mg_begin must agree too. */
    j = d[0] == p[0] ? 0 : 1;
    if (!mg_equal(w->a.rgba, mst.snap[j].rgba, 1024) || !mg_equal(w->b.rgba, mst.snap[1 - j].rgba, 1024))
        goto fail;
    mg_copy(&w->a.tags, &mst.snap[j].tags, sizeof w->a.tags);
    mg_copy(&w->b.tags, &mst.snap[1 - j].tags, sizeof w->b.tags);
fail:
    mst_clear();
    return w;
}
static int mst_finish(MTRead read, MGWrite* w, unsigned int* groups)
{
    unsigned int step = mst.phase == 4 ? 1 : mst.phase == 5 ? 2 : 0;
    int ok = mg_finish(read, w, groups);
    if (!step)
    {
        mst_clear();
        return ok;
    }
    if (!ok || !w || w->palette != mst.palette[step - 1] || !mst_tags(&w->dst.tags, w->n, mst.family))
    {
        mst_clear();
        return ok;
    }
    mst.data[step - 1] = w->data;
    mg_copy(&mst.snap[step - 1], &w->dst, sizeof w->dst);
    mst.phase = step;
    return ok;
}
