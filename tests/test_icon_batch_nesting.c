/* Included in the same extracted production sidecar fixture as status icons. */
#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t u32;
#define COUNT(a) (sizeof(a) / sizeof((a)[0]))
#define ICON_QUEUE_SCOPE 1
#include "../core/ui_scale.h"
#include "geometry.inc"
typedef struct
{
    OwnerTransform t;
    u32 queue, buffer, start, epoch, status_variant;
} IconBatch;
#include "sidecar.inc"
static u32 records[255][12], before[255][12], out[12], checks;
static const u32 w = 3840, h = 2160;
static void ck(int ok) { HOST_CHECK(ok); ++checks; }
static u32 bits(float f) { u32 u; memcpy(&u,&f,4); return u; }
static void fill(u32 i, u32 id)
{
    u32 *r = records[i];
    memset(r,0,48);
    r[0]=id; r[1]=0xffffffff; r[2]=bits(300); r[3]=bits(300);
    r[4]=r[5]=bits(1); r[8]=r[9]=bits(9999); r[11]=i;
}
static void begin(IconBatch* b, u32 count, const OwnerTransform* t)
{
    begin_icon_batch(b,1,2,count,t,w,h);
}
static u32 end(IconBatch* b, u32 count)
{
    return end_icon_batch(b,1,2,count,&records[0][0],w,h);
}
static void expect(u32 slot, u32 count, const OwnerTransform* t)
{
    u32 result[12];
    if (t)
    {
        memcpy(result,records[slot],48);
        ck(map_icon_record(result,t,w,h));
        memcpy(result+6,records[slot]+6,16);
        ck(consume_icon(1,2,count,slot,records[slot],out,w,h));
        ck(take_low_icon_owned());
        ck(!memcmp(result,out,48));
    }
    else
    {
        ck(!consume_icon(1,2,count,slot,records[slot],out,w,h));
        ck(!take_low_icon_owned());
    }
}
int main(void)
{
    OwnerTransform parent, child, grand, invalid={0};
    IconBatch a,b,c;
    ui_scale_percent=75;
    ck(make_owner_transform(&parent,30,w,h,100,200));
    ck(make_owner_transform(&child,30,w,h,300,400));
    ck(make_owner_transform(&grand,30,w,h,500,600));
    /* Exhaust start offsets and both same/different/declined domains. */
    for(u32 start=0;start<=251;++start)
        for(u32 mode=0;mode<4;++mode)
            for(u32 consumed=0;consumed<2;++consumed)
            {
                clear_icon_tags();
                fill(start,89); fill(start+1,mode==1?52:89); fill(start+2,89);
                memcpy(before,records,sizeof records);
                begin(&a,start,&parent);
                begin(&b,start+1,mode==3?&invalid:&child);
                b.status_variant=(mode==1||mode==2)?1:0;
                ck(end(&b,start+2)==(mode<2));
                if(consumed) expect(start+1,start+2,mode<2?&child:0);
                ck(end(&a,start+3)==2);
                expect(start,start+3,&parent);
                expect(start+1,start+3,!consumed&&mode<2?&child:0);
                expect(start+2,start+3,&parent);
                ck(!memcmp(before,records,sizeof records));
                ck(!icon_batch_depth);
            }
    /* Parent and child both begin at zero; three nested scopes, two siblings. */
    clear_icon_tags();
    for(u32 i=0;i<4;++i) fill(i,89);
    begin(&a,0,&parent); begin(&b,0,&child); begin(&c,0,&grand);
    ck(end(&c,1)==1); ck(end(&b,2)==1);
    begin(&b,2,&child); ck(end(&b,3)==1);
    ck(end(&a,4)==1);
    expect(0,4,&grand); expect(1,4,&child); expect(2,4,&child); expect(3,4,&parent);
    /* Changed child record is not reassigned to the parent. */
    clear_icon_tags(); fill(0,89); fill(1,89);
    begin(&a,0,&parent); begin(&b,0,&child); ck(end(&b,1)==1);
    records[0][1]--; ck(end(&a,2)==1); expect(0,2,0); expect(1,2,&parent);
    /* Queue reset invalidates active scopes; stale closes cannot affect new scope. */
    clear_icon_tags(); begin(&a,0,&parent); begin(&b,0,&child);
    clear_icon_tags(); begin(&c,0,&grand);
    ck(!end(&b,1)); ck(!end(&a,1)); ck(end(&c,1)==1); expect(0,1,&grand);
    /* Changed identity and count rollback invalidate current scope. */
    clear_icon_tags(); begin(&a,0,&parent); begin(&b,0,&child);
    ck(!end_icon_batch(&b,1,3,1,&records[0][0],w,h)); ck(!end(&a,2));
    ck(!icon_batch_depth); expect(0,2,0);
    clear_icon_tags(); begin(&a,0,&parent); begin(&b,1,&child);
    ck(end(&b,2)==1); ck(!end(&a,1)); ck(!icon_batch_depth); expect(1,2,0);
    /* Out-of-order close invalidates the entire generation. */
    clear_icon_tags(); begin(&a,0,&parent); begin(&b,0,&child);
    ck(!end(&a,1)); ck(!end(&b,1)); ck(!icon_batch_depth); expect(0,1,0);
    /* Missing queue at entry/exit; subsequent batches recover. */
    clear_icon_tags(); begin(&a,0,&parent);
    begin_icon_batch(&b,0,0,0,&child,w,h); ck(!end(&b,1)); ck(!end(&a,1));
    begin(&a,0,&parent); ck(!end_icon_batch(&a,0,0,0,0,w,h)); ck(!icon_batch_depth);
    begin(&a,0,&parent); ck(end(&a,1)==1); expect(0,1,&parent);
    /* Full capacity and overflow: no scope above an overflow survives. */
    IconBatch deep[33]; clear_icon_tags();
    for(u32 i=0;i<33;++i) begin(&deep[i],0,&parent);
    ck(!icon_batch_depth);
    for(u32 i=33;i>0;--i) ck(!end(&deep[i-1],1));
    expect(0,1,0);
    clear_icon_tags(); fill(254,89); begin(&a,254,&parent);
    begin(&b,255,&child); ck(!b.t.kind); ck(!end(&b,255)); ck(end(&a,255)==1); expect(254,255,&parent);
    /* Independent root batch can own reused slots after a reset; serial wrap safe. */
    clear_icon_tags(); icon_batch_generation=0xffffffffu;
    begin(&a,0,&parent); ck(icon_batch_generation==1); ck(end(&a,1)==1); expect(0,1,&parent);
    begin(&a,0,&child); ck(end(&a,1)==1); expect(0,1,&child);
    printf("PASS: %u nested icon scope, exclusion, generation and recovery checks\n",checks);
    return 0;
}
