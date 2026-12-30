#include <assert.h>
#include <stdio.h>
#include "../modules/post_lifetime.h"
#define B(i) (1u<<(i))
int main(void)
{
    PWLife p;
    /* Half/quarter HQ graph. Preparation reduction first; each V output
       aliases its dead prep, never a horizontal input. */
    pwl_init(&p,B(0)|B(1),B(14));
    for(unsigned i=2;i<14;++i)assert(pwl_desc(&p,i,i<8?1920:960,i<8?1080:540,113));
    assert(pwl_pass(&p,B(0)|B(1),B(2),0));
    assert(pwl_pass(&p,B(2),B(8),0));
    assert(pwl_pass(&p,B(2),B(3)|B(4)|B(5)|B(6),0));
    assert(pwl_pass(&p,B(3)|B(4)|B(5)|B(6),B(7),0));
    assert(pwl_pass(&p,B(8),B(9)|B(10)|B(11)|B(12),0));
    assert(pwl_pass(&p,B(9)|B(10)|B(11)|B(12),B(13),0));
    assert(pwl_pass(&p,B(1)|B(7)|B(13),B(14),0));
    assert(pwl_finish(&p)&&p.count==10&&p.slot[2]==p.slot[7]&&p.slot[8]==p.slot[13]);
    assert(p.logical_kib==121500&&p.reserved_kib==101250);
    for(unsigned i=2;i<14;++i)for(unsigned j=i+1;j<14;++j)if(p.slot[i]==p.slot[j])
        assert(p.last[i]<p.first[j]||p.last[j]<p.first[i]);
    /* A repeated write with destination preservation must retain its slot
       and cannot overlap a texture consumed by that same draw. */
    pwl_init(&p,B(0),B(5));
    for(unsigned i=1;i<5;++i)assert(pwl_desc(&p,i,7,9,i==4?21:113));
    assert(!pwl_pass(&p,B(1),B(2),0));
    assert(!pwl_pass(&p,B(0),B(1),B(1)));
    assert(pwl_pass(&p,B(0),B(1),0));
    assert(!pwl_pass(&p,B(1),B(1),0));
    assert(pwl_pass(&p,B(1),B(2),0));
    assert(pwl_pass(&p,B(2),B(1),B(1)));
    assert(pwl_pass(&p,B(1),B(3),0));
    assert(pwl_pass(&p,B(3),B(4),0));
    assert(pwl_pass(&p,B(4),B(5),0));
    assert(pwl_finish(&p)&&p.count==3&&p.slot[1]!=p.slot[2]&&p.slot[1]!=p.slot[3]);
    assert(p.slot[2]==p.slot[3]&&p.slot[4]!=p.slot[3]);
    pwl_init(&p,B(0),B(2));assert(pwl_desc(&p,1,1,1,21));
    assert(!pwl_desc(&p,1,2,1,21)&&!pwl_desc(&p,16,1,1,21));
    assert(pwl_pass(&p,B(0),B(1),0)&&!pwl_finish(&p));
    puts("PASS lifetime planner: HQ aliasing, same-draw exclusion, repeated writes, blend preservation, descriptors and invalid graphs");
    return 0;
}
