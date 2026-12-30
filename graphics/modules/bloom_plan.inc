/* Pure D3D9-agnostic pass graph. Allocator/executor still to be connected to
 * native glare site. Separate down/up targets avoid texture feedback.
 * Source id 0 is original glare texture; output id 1 is external destination.
 * IDs 2..8 are downsample levels, 9..15 are upsample levels. */
#define BP_LEVELS 7
#define BP_MAX_PASSES 24
typedef struct
{
    unsigned w, h;
} BPSize;
typedef struct
{
    unsigned kind, src, coarse, dst;
    BPSize size;
    float param; /* optical pass parameter */
} BPPass;
typedef struct
{
    unsigned levels, count;
    BPSize size[16];
    BPPass pass[BP_MAX_PASSES];
} BPPlan;
static int bp_build(BPPlan* p, unsigned w, unsigned h, unsigned levels)
{
    unsigned i, src, coarse, dst, n = 0;
    BPSize s;
    if (!p || !w || !h || w > 16384 || h > 16384 || !levels || levels > BP_LEVELS)
        return 0;
    p->size[0].w = p->size[1].w = w;
    p->size[0].h = p->size[1].h = h;
    s = p->size[0];
    for (i = 0; i < levels; i++)
    {
        if (s.w == 1 && s.h == 1 && i)
            break;
        s.w = (s.w + 1) / 2;
        s.h = (s.h + 1) / 2;
        p->size[2 + i] = p->size[9 + i] = s;
    }
    p->levels = i;
    if (!i)
        return 0;
    for (i = 0; i < p->levels; i++)
    {
        src = i ? 1 + i : 0;
        dst = 2 + i;
        p->pass[n].kind = 0;
        p->pass[n].src = src;
        p->pass[n].coarse = 0;
        p->pass[n].dst = dst;
        p->pass[n].param = 0;
        p->pass[n++].size = p->size[dst];
    }
    coarse = 1 + p->levels;
    for (i = p->levels - 1; i > 0; i--)
    {
        src = 1 + i;
        dst = 8 + i;
        p->pass[n].kind = 1;
        p->pass[n].src = src;
        p->pass[n].coarse = coarse;
        p->pass[n].dst = dst;
        p->pass[n].param = 0;
        p->pass[n++].size = p->size[dst];
        coarse = dst;
    }
    p->pass[n].kind = 2;
    p->pass[n].src = 0;
    p->pass[n].coarse = coarse;
    p->pass[n].dst = 1;
    p->pass[n].param = 0;
    p->pass[n++].size = p->size[1];
    p->count = n;
    return 1;
}

/* Convert the reference graph to an in-place reconstruction graph. The fine
 * level is the blend destination, never a sampler. Kind 3 reads only coarse. */
static void bp_in_place(BPPlan* p)
{
    unsigned i, coarse = 1 + p->levels;
    for (i = p->levels; i < p->count; ++i)
    {
        BPPass* a = &p->pass[i];
        if (a->kind == 1)
        {
            unsigned fine = a->src;
            a->kind = 3;
            a->src = coarse;
            a->coarse = 0;
            a->dst = fine;
            coarse = fine;
        }
        else if (a->kind == 2)
            a->coarse = coarse;
    }
}

/* Lifetime planning for both the reference and optical graphs. Kind 3
 * preserves its destination through hardware blending, not a sampler. */
#include "post_lifetime.h"
static inline int bp_lifetime_preview(const BPPlan* p,unsigned format,unsigned keep_mask,PWLife* life)
{
    unsigned i;
    if(!p->count||p->count>BP_MAX_PASSES)return 0;
    pwl_init(life,1u,2u);
    for(i=0;i<p->count;++i) {
        const BPPass* s=&p->pass[i];unsigned r,w,keep;
        if(s->src>=PWL_IDS||s->coarse>=PWL_IDS||s->dst>=PWL_IDS)return 0;
        if(s->dst!=1&&!pwl_desc(life,s->dst,p->size[s->dst].w,p->size[s->dst].h,format))return 0;
        r=s->kind==2?(1u<<s->coarse):(1u<<s->src)|(s->coarse?(1u<<s->coarse):0);
        w=1u<<s->dst;keep=s->kind==3?w:0;
        if(!pwl_pass(life,r,w,keep))return 0;
    }
    /* Synthetic last consumer: preview uses these logical results after all
       passes, so the allocator may not recycle them before the overlay. */
    if(keep_mask&&!pwl_pass(life,keep_mask,2u,0))return 0;
    return pwl_finish(life);
}
static inline int bp_lifetime(const BPPlan* p,unsigned format,PWLife* life)
{
    return bp_lifetime_preview(p,format,0,life);
}
