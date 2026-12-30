#ifndef PSU_POST_LIFETIME_H
#define PSU_POST_LIFETIME_H
/* Preflight colour graph. A logical resource may be written repeatedly; its
 * interval conservatively spans every version. No allocation or D3D calls. */
#define PWL_IDS 16u
#define PWL_NONE (~0u)
typedef struct { unsigned w,h,format; } PWLDesc;
typedef struct {
    PWLDesc desc[PWL_IDS], physical[PWL_IDS];
    unsigned first[PWL_IDS], last[PWL_IDS], slot[PWL_IDS], end[PWL_IDS];
    unsigned inputs, outputs, produced, used, passes, count, logical_kib, reserved_kib;
} PWLife;
static inline unsigned pwl_kib(unsigned w,unsigned h,unsigned f)
{
    unsigned d=(f==36||f==113)?128u:256u;
    if(!w||!h||w>16384||h>16384||(f!=21&&f!=22&&f!=36&&f!=113)) return 0;
    return (w*h+d-1)/d;
}
static inline void pwl_init(PWLife* p,unsigned inputs,unsigned outputs)
{
    unsigned i;
    p->inputs=inputs;p->outputs=outputs;p->produced=inputs;p->used=0;
    p->passes=p->count=p->logical_kib=p->reserved_kib=0;
    for(i=0;i<PWL_IDS;++i) {
        p->desc[i].w=p->desc[i].h=p->desc[i].format=0;
        p->first[i]=p->last[i]=p->slot[i]=p->end[i]=PWL_NONE;
    }
}
static inline int pwl_desc(PWLife* p,unsigned id,unsigned w,unsigned h,unsigned f)
{
    if(id>=PWL_IDS||((p->inputs|p->outputs)&(1u<<id))||!pwl_kib(w,h,f))return 0;
    if(p->desc[id].w)return p->desc[id].w==w&&p->desc[id].h==h&&p->desc[id].format==f;
    p->desc[id].w=w;p->desc[id].h=h;p->desc[id].format=f;return 1;
}
/* Preserve denotes a blend-destination read, not a sampled texture. It must
 * already exist, and cannot be considered free at this draw. */
static inline int pwl_pass(PWLife* p,unsigned read,unsigned write,unsigned preserve)
{
    unsigned i, internal=(read|write)&~(p->inputs|p->outputs);
    if(!write||((read|write|preserve)>>PWL_IDS)||(read&write)||(read&~p->produced)||
       (write&p->inputs)||(read&p->outputs)||(preserve&~write)||(preserve&~p->produced)||
       (preserve&(p->inputs|p->outputs)))return 0;
    for(i=0;i<PWL_IDS;++i) if((internal&(1u<<i))&&!p->desc[i].w)return 0;
    for(i=0;i<PWL_IDS;++i) if(internal&(1u<<i)) {
        if(p->first[i]==PWL_NONE)p->first[i]=p->passes;
        p->last[i]=p->passes;
    }
    p->used|=internal;p->produced|=write;++p->passes;return 1;
}
static inline int pwl_finish(PWLife* p)
{
    unsigned pass,i,j,k;
    if(!p->passes||(p->outputs&~p->produced)||p->count)return 0;
    for(pass=0;pass<p->passes;++pass)for(i=0;i<PWL_IDS;++i)if(p->first[i]==pass) {
        PWLDesc d=p->desc[i]; k=pwl_kib(d.w,d.h,d.format);
        p->logical_kib+=k;
        for(j=0;j<p->count;++j)if(p->end[j]<pass&&p->physical[j].w==d.w&&
            p->physical[j].h==d.h&&p->physical[j].format==d.format)break;
        if(j==p->count) {
            if(j>=PWL_IDS)return 0;
            p->physical[j]=d;++p->count;p->reserved_kib+=k;
        }
        p->slot[i]=j;p->end[j]=p->last[i];
    }
    return p->count!=0;
}
#endif
