typedef unsigned char u8;
typedef unsigned long u32;
#include "../core/trace_samples.h"
#include "../modules/highfps/glyph_tags.h"
#include "../modules/highfps/read_scope.h"
static unsigned enqueue_seen[1024 * 2], enqueue_n, font_samples[4096 * 6], font_count;
static unsigned b_glyph_tags[2000 * 15];
static int b_pose_query_region(unsigned a, BPoseMem* m)
{
    m->base = a;
    m->region_size = 4;
    m->state = 0x1000;
    m->protect = 4;
    return 1;
}
int read_scope(u32 a, u32 n)
{
    BReadScope s;
    b_read_begin(&s);
    return b_read_scoped(&s, b_pose_query_region, a, n);
}
int enqueue(u32 origin, u32 outer)
{
    unsigned key = outer ? outer : origin;
    return trace_sample_take(enqueue_seen, 1024, 1, &key, 512, &enqueue_n, 1);
}
int font(u32 origin, u32 outer, u32 site, u32 region, u32 scope)
{
    unsigned key[5] = {origin, outer, site, region, scope};
    return trace_sample_take(font_samples, 4096, 5, key, 2048, &font_count, 6);
}
int tags(const u8* src, u32 i, int save)
{
    if (save)
    {
        b_tag_save(b_glyph_tags + i * 15, src, 60);
        return 1;
    }
    return b_tag_equal(b_glyph_tags + i * 15, src, 60);
}
