#include <assert.h>
#include <stdio.h>
#include "../modules/bloom_plan.inc"
#include "../modules/bloom_optical_plan.inc"
#include "../research/dof-filter-core/dof_plan.h"
static void check(const PWLife* life)
{
    for(unsigned i=0;i<PWL_IDS;++i)if(life->slot[i]!=PWL_NONE)
        for(unsigned j=i+1;j<PWL_IDS;++j)if(life->slot[i]==life->slot[j]) {
            assert(life->last[i]<life->first[j]||life->last[j]<life->first[i]);
            assert(life->desc[i].w==life->desc[j].w&&life->desc[i].h==life->desc[j].h&&life->desc[i].format==life->desc[j].format);
        }
    assert(life->reserved_kib<=life->logical_kib);
}
int main(void)
{
    unsigned n=0;PWLife life;BPPlan b;DofPlan d;
    for(unsigned w=1;w<=8192;w=w*2+1)for(unsigned h=1;h<=4320;h=h*2+1) {
        for(unsigned l=1;l<=7;++l) {
            assert(bp_build(&b,w,h,l)&&bp_lifetime(&b,36,&life));check(&life);++n;
            bp_in_place(&b);assert(bp_lifetime(&b,36,&life));check(&life);++n;
            if(l<=5){assert(bo_build(&b,w,h,l)&&bp_lifetime(&b,113,&life));check(&life);++n;}
        }
        for(unsigned m=1;m<=3;++m)for(unsigned r=4;r<=12;r+=8) {
            DofInput in={w,h,2,4,w,h,2,4,1,1,1,1,1,4,m,0,(float)r};
            assert(dof_build(&d,&in)&&dof_lifetime(&d,21,&life));check(&life);++n;
        }
    }
    {DofInput in={3840,2160,2,4,3840,2160,2,4,1,1,1,1,1,4,DOF_DISK2,0,12};
     assert(dof_build(&d,&in)&&dof_lifetime(&d,21,&life));
     assert(life.count==10&&life.logical_kib==121500&&life.reserved_kib==101250);}
    printf("PASS %u actual bloom/optical/DoF lifetime graphs\n",n);
}
