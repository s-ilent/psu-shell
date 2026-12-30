/* One five-scale Gaussian pyramid; reuse the horizontal scratch for reconstruction.
 * IDs 0/1: scene/destination, 2..11: alternating level and scratch, 12: shaped level.
 * The external half-size authored glow snapshot is bound only for EXTRACT. */
enum { BO_EXTRACT=8, BO_GAUSS=9, BO_DOWN=10, BO_STREAK=11, BO_MIX=12, BO_SNAPSHOT=13 };
static void bo_add(BPPlan* p,unsigned kind,unsigned src,unsigned coarse,unsigned dst,float param)
{
    BPPass* a=&p->pass[p->count++];
    a->kind=kind;a->src=src;a->coarse=coarse;a->dst=dst;a->size=p->size[dst];a->param=param;
}
static int bo_build(BPPlan* p,unsigned w,unsigned h,unsigned levels)
{
    static const float weights[5]={.36f,.22f,.37f,.18f,.36f};
    unsigned i,coarse,src;float total;BPSize s;
    if(!p||!w||!h||w>16384||h>16384||!levels||levels>5)return 0;
    p->count=0;p->size[0].w=p->size[1].w=w;p->size[0].h=p->size[1].h=h;s=p->size[0];
    for(i=0;i<levels;i++) {
        if(i&&s.w==1&&s.h==1)break;
        s.w=(s.w+1)/2;s.h=(s.h+1)/2;
        p->size[2+2*i]=p->size[3+2*i]=s;
        bo_add(p,i?BO_DOWN:BO_EXTRACT,i?2*i:0,0,2+2*i,0);
        bo_add(p,BO_GAUSS,2+2*i,0,3+2*i,0);
        bo_add(p,BO_GAUSS,3+2*i,0,2+2*i,1);
    }
    p->levels=i;
    if(i>=3) {
        p->size[12]=p->size[6];
        bo_add(p,BO_STREAK,6,0,7,0);
        bo_add(p,BO_MIX,6,7,12,.70f);
    }
    i=p->levels-1;coarse=i==2?12:2+2*i;total=weights[i];
    while(i) {
        --i;src=i==2?12:2+2*i;
        bo_add(p,BO_MIX,src,coarse,3+2*i,total/(total+weights[i]));
        total+=weights[i];coarse=3+2*i;
    }
    bo_add(p,2,0,coarse,1,0);
    return 1;
}
