#include <assert.h>
#include <stdio.h>
#include "../modules/bloom_plan.inc"
#include "../modules/bloom_optical_plan.inc"
int main(void){
    unsigned cases=0;
    for(unsigned w=1;w<=8192;w=w*2+1)for(unsigned h=1;h<=4320;h=h*2+1)for(unsigned n=1;n<=5;n++){
        BPPlan p;assert(bo_build(&p,w,h,n));assert(p.count<=BP_MAX_PASSES);
        assert(p.count==4*p.levels+(p.levels>=3?2:0));
        unsigned ready=1;
        for(unsigned j=0;j<p.count;j++){
            BPPass a=p.pass[j];
            assert(a.dst!=a.src&&a.dst!=a.coarse&&a.dst<16&&a.src<16&&a.coarse<16);
            assert(ready&(1u<<a.src));assert(ready&(1u<<a.coarse));
            assert(a.size.w&&a.size.h&&a.size.w==p.size[a.dst].w&&a.size.h==p.size[a.dst].h);
            if(a.kind==BO_MIX)assert(a.param>=0&&a.param<=1);
            if(a.kind==BO_GAUSS)assert(a.param==0||a.param==1);
            if(a.kind==BO_DOWN||a.kind==BO_EXTRACT){
                assert(a.size.w==(p.size[a.src].w+1)/2&&a.size.h==(p.size[a.src].h+1)/2);
            }
            ready|=1u<<a.dst;cases++;
        }
        assert(p.pass[p.count-1].dst==1&&p.pass[p.count-1].kind==2);
    }
    BPPlan p;assert(!bo_build(&p,0,1,5)&&!bo_build(&p,1,1,6));
    assert(bp_build(&p,3840,2160,6)&&p.count==12);
    printf("PASS %u optical plan passes\n",cases);
}
