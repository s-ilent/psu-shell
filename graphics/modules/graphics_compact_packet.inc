/* Native normal-bearing opaque materials: explicit immutable packet. Other
 * material contracts retain the old state block until their state is owned.
 * No colour draw is withheld. The pass boundary still owns one full snapshot. */
#if defined(PSU_NATIVE_SHARED_CANDIDATE) && PSU_NATIVE_SHARED_CANDIDATE
typedef struct
{
    void* vs;
    const float* projection;
    const float* eye;
} RPCompactInput;
typedef struct
{
    void* vs,*decl,*tex[4];
    u32 sampler[4][11], mask, cull, zfunc, msaa, srgb, dither, valid, skip;
    float clip[76], uv[4], light[48], eye[4], projection[16], fog[12], packed[24];
} RPCompact;
static RPCompact rp_compact[RP_MAX];
static u32 rp_compact_captured,rp_compact_rejected,rp_compact_geometry,rp_compact_colour,rp_compact_writes,rp_compact_skipped_writes;
static int fw_texture_slots(void*d,u32 mask);
static int fw_shadow_slots(void*d,u32 kind);
static void rp_compact_drop(RPCompact* p)
{
    ms_release(&p->vs);ms_release(&p->decl);
    for(u32 j=0;j<4;j++)ms_release(&p->tex[j]);
    p->valid=p->skip=0;
}
static void rp_compact_invalidate_colour(void)
{
    for(u32 i=0;i<rp_count;i++)if(rp_compact[i].valid)rp_compact[i].skip=1;
}
static int rp_compact_capture(void*d,RPCompact*p,u32 kind,const RPCompactInput* in)
{
    static const u32 fixed[][2]={{7,1},{8,3},{9,2},{14,1},{15,0},{27,0},{52,0},
        {136,1},{152,0},{162,0xffffffffu},{168,15},{174,0},{175,0},{195,0},{206,0},
        {128,0},{129,0},{130,0},{131,0},{132,0},{133,0},{134,0},{135,0}};
    Gget get=GM(d,58,Gget);
    u32 v=0;
    rp_compact_drop(p);
    if(!in||!in->vs||!rp_native_normal(kind)||!feature_enabled(FEATURE_LIVE_GRAPHICS_TEST)||
       !fw_texture_slots(d,kind==RP_NATIVE_T1N?1:0)||!fw_shadow_slots(d,kind))goto fail;
    for(u32 i=0;i<COUNT(fixed);i++)if(get(d,fixed[i][0],&v)<0||v!=fixed[i][1])goto fail;
    if(get(d,22,&p->cull)<0||p->cull<1||p->cull>3||get(d,23,&p->zfunc)<0||
       (p->zfunc!=2&&p->zfunc!=4)||get(d,161,&p->msaa)<0||get(d,194,&p->srgb)<0||
       get(d,26,&p->dither)<0||!de_native_fog_read(d,p->fog))goto fail;
    if(GM(d,88,Gout)(d,&p->decl)<0||!p->decl||
       GM(d,95,GBConst)(d,0,p->clip,19)<0||GM(d,95,GBConst)(d,33,p->uv,1)<0||
       GM(d,95,GBConst)(d,39,p->light,12)<0)goto fail;
    p->mask=kind==RP_NATIVE_T1N?9:12;
    for(u32 j=0;j<4;j++)if(p->mask&(1u<<j)){
        if(GM(d,64,Gobj)(d,j,&p->tex[j])<0||!p->tex[j])goto fail;
        for(u32 k=0;k<11;k++)if(GM(d,68,Gget2)(d,j,k+1,&p->sampler[j][k])<0)goto fail;
    }
    GM(in->vs,1,GU0)(in->vs);p->vs=in->vs;
    for(u32 i=0;i<16;i++)p->projection[i]=in->projection[i];
    for(u32 i=0;i<4;i++)p->eye[i]=in->eye[i];
    {static const u32 rows[6]={0,2,4,7,9,11};for(u32 i=0;i<6;i++)for(u32 j=0;j<4;j++)p->packed[4*i+j]=p->light[4*rows[i]+j];}
    p->valid=1;rp_compact_captured++;return 1;
fail:
    rp_compact_drop(p);rp_compact_rejected++;return 0;
}
typedef struct {const struct RPDraw* draw;void* ps;} RPCompactCache;
static RPCompactCache rp_compact_cache;
static void rp_compact_cache_reset(void){rp_compact_cache.draw=0;rp_compact_cache.ps=0;}
static int rp_compact_equal(const float*a,const float*b,u32 n)
{
    if(!a||!b)return 0;
    for(u32 i=0;i<n;i++)if(a[i]!=b[i])return 0;
    return 1;
}
/* Each cache is local to a contiguous compact run, invalidated by every
 * full state-block application and every pass boundary. No game state is
 * cached across calls. The state values below are the admitted contract. */
static int rp_compact_bind(void*d,const struct RPDraw*q,void* ps,int colour,const float* grid)
{
    GTick stamp=rp_measure_start();
    const RPCompact*p=&rp_compact[q-rp_draw];
    const struct RPDraw*last=rp_compact_cache.draw;
    const RPCompact*prev=last?&rp_compact[last-rp_draw]:0;
    static const u32 fixed[][2]={{7,1},{8,3},{9,2},{15,0},{27,0},{28,0},{52,0},
        {136,1},{152,0},{162,0xffffffffu},{168,15},{174,0},{175,0},{195,0},{206,0},
        {128,0},{129,0},{130,0},{131,0},{132,0},{133,0},{134,0},{135,0}};
    static const u32 ao_sampler[][2]={{1,3},{2,3},{3,3},{5,1},{6,1},{7,0},{10,1},{11,0}};
#define RPC_WRITE(condition,call) do{if(condition){if((call)<0)goto fail;rp_compact_writes++;}else rp_compact_skipped_writes++;}while(0)
    for(u32 i=0;i<COUNT(fixed);i++)RPC_WRITE(!prev,GM(d,57,Gset)(d,fixed[i][0],fixed[i][1]));
    RPC_WRITE(!prev,GM(d,57,Gset)(d,14,colour?0:1));
    RPC_WRITE(!prev||(!colour&&p->zfunc!=prev->zfunc),GM(d,57,Gset)(d,23,colour?3:p->zfunc));
    RPC_WRITE(!prev||p->cull!=prev->cull,GM(d,57,Gset)(d,22,p->cull));
    RPC_WRITE(!prev||p->dither!=prev->dither,GM(d,57,Gset)(d,26,p->dither));
    RPC_WRITE(!prev||(colour&&p->msaa!=prev->msaa),GM(d,57,Gset)(d,161,colour?p->msaa:0));
    RPC_WRITE(!prev||(colour&&p->srgb!=prev->srgb),GM(d,57,Gset)(d,194,colour?p->srgb:0));
    RPC_WRITE(!prev||p->decl!=prev->decl,GM(d,87,Gout)(d,p->decl));
    RPC_WRITE(!prev||p->vs!=prev->vs,GM(d,92,Gout)(d,p->vs));
    RPC_WRITE(!prev||ps!=rp_compact_cache.ps,GM(d,107,Gout)(d,ps));
    RPC_WRITE(!prev,GM(d,102,Gset)(d,0,1));
    RPC_WRITE(!prev||q->vb!=last->vb||q->offset!=last->offset||q->stride!=last->stride,GM(d,100,GBSetStream)(d,0,q->vb,q->offset,q->stride));
    RPC_WRITE(!prev||q->ib!=last->ib,GM(d,104,Gout)(d,q->ib));
    RPC_WRITE(!prev||!rp_compact_equal(p->clip,prev->clip,76),GM(d,94,GBConst)(d,0,p->clip,19));
    RPC_WRITE(!prev||!rp_compact_equal(p->uv,prev->uv,4),GM(d,94,GBConst)(d,33,p->uv,1));
    RPC_WRITE(!prev||!rp_compact_equal(p->light,prev->light,48),GM(d,94,GBConst)(d,39,p->light,12));
    RPC_WRITE(!prev||!rp_compact_equal(p->eye,prev->eye,4),GM(d,94,GBConst)(d,190,p->eye,1));
    for(u32 j=0;j<4;j++)if((p->mask&(1u<<j))&&(colour||j==0)){
        RPC_WRITE(!prev||!(prev->mask&(1u<<j))||p->tex[j]!=prev->tex[j],GM(d,65,Gbind)(d,j,p->tex[j]));
        for(u32 k=0;k<11;k++)RPC_WRITE(!prev||!(prev->mask&(1u<<j))||p->sampler[j][k]!=prev->sampler[j][k],GM(d,69,Gset2)(d,j,k+1,p->sampler[j][k]));
    }
    if(colour){
        const float policy[4]={0,0,1,0};
        RPC_WRITE(!prev||!rp_compact_equal(p->packed,prev->packed,24),GM(d,109,GBConst)(d,80,p->packed,6));
        RPC_WRITE(!prev||!rp_compact_equal(p->fog,prev->fog,12),GM(d,109,GBConst)(d,75,p->fog,3));
        RPC_WRITE(!prev,GM(d,65,Gbind)(d,4,ao_pending_texture));
        RPC_WRITE(!prev,GM(d,65,Gbind)(d,5,dn_tex));
        RPC_WRITE(!prev,GM(d,109,GBConst)(d,60,grid,1));
        RPC_WRITE(!prev,GM(d,109,GBConst)(d,61,policy,1));
        for(u32 j=4;j<=5;j++)for(u32 k=0;k<COUNT(ao_sampler);k++)
            RPC_WRITE(!prev,GM(d,69,Gset2)(d,j,ao_sampler[k][0],ao_sampler[k][1]));
    }
#undef RPC_WRITE
    rp_compact_cache.draw=q;rp_compact_cache.ps=ps;
    rp_measure_end(RP_MEASURE_COMPACT_BIND,stamp);return 1;
fail:
    rp_compact_cache_reset();rp_measure_end(RP_MEASURE_COMPACT_BIND,stamp);return 0;
}
#endif
