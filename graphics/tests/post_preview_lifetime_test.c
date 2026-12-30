#include <assert.h>
#include <stdio.h>
#include "../modules/bloom_plan.inc"
#include "../modules/bloom_optical_plan.inc"
int main(void){
    unsigned cases=0;
    for(unsigned w=1;w<=16384;w=w*2+1)for(unsigned h=1;h<=16384;h=h*2+1)for(unsigned n=1;n<=5;++n){
        BPPlan p;PWLife normal,preview;
        assert(bo_build(&p,w,h,n)&&bp_lifetime(&p,113,&normal));
        unsigned result=p.pass[p.count-1].coarse,shape=p.levels>=3?12:0;
        for(unsigned selection=0;selection<4;++selection){
            unsigned mask=(selection&1?1u<<result:0)|(selection&2&&shape?1u<<shape:0);
            assert(bp_lifetime_preview(&p,113,mask,&preview));
            assert(preview.passes==p.count+!!mask);
            for(unsigned i=0;i<PWL_IDS;++i)if(preview.slot[i]!=PWL_NONE){
                if(mask&(1u<<i))assert(preview.last[i]==p.count);
                for(unsigned j=i+1;j<PWL_IDS;++j)if(preview.slot[i]==preview.slot[j])
                    assert(preview.last[i]<preview.first[j]||preview.last[j]<preview.first[i]);
            }
            if(!mask)assert(preview.reserved_kib==normal.reserved_kib);
            ++cases;
        }
    }
    printf("PASS %u optical preview lifetime configurations\n",cases);
}
