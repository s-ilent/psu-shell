/* Same-frame provenance joins the existing Track A enqueue and raw draw
   hooks. No additional native hook or queue mutation. Diagnostic candidate
   only: geometry translation remains disabled until complete coverage. */
static BCSGlyphLink bcsg_links[BCSG_CAP];
static BCSGlyphDelta bcsg_deltas[BCSA_MAX];
static u32 bcsg_latest, bcsg_output;
static void bcsg_frame(void)
{
    bcsg_latest = bcsg_output = 0;
}
static void bcsg_replay_begin(void)
{
    u32 i;
    for (i = 0; i < BCSA_MAX; i++)
        bcsg_deltas[i].state = 0;
}
static void bcsg_getter_clear(void)
{
    bcsg_latest = bcsg_output = 0;
}
static void bcsg_getter_accept(const BCSAnchor* a, u32 output)
{
    u32 i;
    if (a->site != 0x557145u || a->mode != BCSA_DIRECT)
        return;
    for (i = 0; i < bcsa_ordinary.count; i++)
        if (bcsa_ordinary.item[i].inner == a->inner && bcsa_ordinary.item[i].site == a->site &&
            bcsa_ordinary.item[i].valid && bcsa_same(bcsa_ordinary.item + i, a))
        {
            bcsg_latest = i + 1;
            bcsg_output = output;
            return;
        }
}
static void bcs_glyph_capture(const u32* obj, u32 ptr, const u32* p, u32 x, u32 y)
{
    u32 index, j;
    unsigned words[12];
    BCSGlyphLink* l;
    if (!b_armed || b_failed || !b_thread_id || b_thread_id() != b_owner || !obj || !b_pose_readable((u32)obj, 0x5c) ||
        !obj[18] || !b_glyph_index(ptr, obj[18], BCSG_CAP, &index) || index != obj[22])
        return;
    l = bcsg_links + index;
    l->valid = 0;
    if (b_active || !p || !bcsg_latest || bcsg_latest > bcsa_ordinary.count || bcsa_ordinary.overflow ||
        !b_pose_readable((u32)p, 48) || b_generation != render_generation || b_root != B_U32(PSU_B_ROOT) ||
        B_U32(PSU_B_TICK) != b_tick)
        return;
    for (j = 0; j < 12; j++)
        ((volatile unsigned*)words)[j] = p[j];
    if (bcsg_link(l, bcsa_ordinary.item + bcsg_latest - 1, bcsg_latest - 1, b_frame, ptr, bcsg_output, (u32)(p + 8),
                  words, x, y))
        ++bcsg_linked;
    else
        ++bcsg_reject;
}
static void bcsg_candidate_delta(u32 index, const float* delta)
{
    if (b_active && index < BCSA_MAX && !bcsg_delta_record(bcsg_deltas + index, b_frame, b_slot, delta))
        ++bcsg_reject;
}
static void bcs_glyph_observe(u32 ptr, const u32* vertices, u32 count, u32 stride, u32 primitive, u32 transform)
{
    u32 index, j;
    unsigned private_quad[20], record[BCSG_WORDS], quad[20];
    const BCSGlyphLink* l;
    const BCSAnchor* a;
    const u32* r;
    if (!b_active || b_failed || b_font_status != 1 || !b_font.valid || !b_thread_id || b_thread_id() != b_owner ||
        count != 4 || primitive != 1 || (stride != 3 && stride != 5) || (transform != 0 && transform != 31) ||
        glyph_outer != PSU_VA_557209 || glyph_enqueue != PSU_VA_4B874E ||
        !b_glyph_index(ptr, b_font.base, b_font.count, &index))
        return;
    l = bcsg_links + index;
    if (!l->valid || l->frame != b_frame || l->anchor >= bcsa_ordinary.count || bcsa_ordinary.overflow)
        return;
    a = bcsa_ordinary.item + l->anchor;
    r = b_font.records + index * BCSG_WORDS;
    for (j = 0; j < BCSG_WORDS; j++)
        ((volatile unsigned*)record)[j] = r[j];
    if (!bcsg_record_match(l, a, b_frame, ptr, record) || !b_pose_readable(ptr, BCSG_BYTES) ||
        !b_pose_readable((u32)vertices, count * stride * 4) || b_generation != render_generation ||
        b_root != B_U32(PSU_B_ROOT) || B_U32(PSU_B_TICK) - b_tick != 1u)
    {
        ++bcsg_reject;
        return;
    }
    for (j = 0; j < BCSG_WORDS; j++)
        if (B_U32(ptr + j * 4) != r[j])
        {
            ++bcsg_reject;
            return;
        }
    for (j = 0; j < count * stride; j++)
        ((volatile unsigned*)quad)[j] = vertices[j];
    if (bcsg_quad(bcsg_deltas + l->anchor, b_frame, b_slot, quad, stride, private_quad))
        ++bcsg_quads;
    else
        ++bcsg_no_delta;
}
