#include "dof_plan.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
int main(void) {
    DofInput i={1152,648,2,4,1152,648,2,4,1,1,1,1,1,4,DOF_DISK2,0,12}; DofPlan p;
    unsigned n=0, m, k, a,b;
    for(m=0;m<4;++m)for(k=0;k<5;++k){
        i.mode=m;i.mrt_count=k;
        assert(dof_build(&p,&i)==(m!=0)); if(!m)continue;
        assert(p.mode==(m==1||k<2?1:m==3&&k>=4?3:2));
        unsigned produced=(1u<<DOF_SCENE)|(1u<<DOF_DEPTH);
        for(a=0;a<p.count;++a){DofStep *s=&p.step[a];for(b=0;b<s->nread;++b)assert(produced&(1u<<s->read[b]));
            for(b=0;b<s->nwrite;++b){assert(!(produced&(1u<<s->write[b])));produced|=1u<<s->write[b];}}
        assert(produced&(1u<<DOF_TARGET));if(p.mode>=DOF_DISK1){unsigned w,h;float x,y;assert(p.count==7);dof_size(&p,DOF_QBLUR,&w,&h);assert(w==288&&h==162);assert(p.step[1].entry==DOF_REDUCE);dof_step_uv(&p,&p.step[2],&x,&y);assert(x==p.c[0][0]*.5f&&y==p.c[0][1]*.5f);dof_step_uv(&p,&p.step[4],&x,&y);assert(x==p.c[0][0]&&y==p.c[0][1]);} { PWLife life; assert(dof_lifetime(&p,21,&life)); if(p.mode>=DOF_DISK1){assert(life.count==(p.mode==DOF_DISK2?10:6));assert(life.slot[DOF_PREP]==life.slot[DOF_BLUR]&&life.slot[DOF_QPREP]==life.slot[DOF_QBLUR]);}else assert(life.count==1); }++n;
    }
    i.mode=DOF_DISK1;i.mrt_count=4;i.radius_reference_pixels=4;assert(dof_build(&p,&i)&&p.count==4);i.radius_reference_pixels=12;
    i.mode=DOF_CLASSIC;i.mrt_count=4;
    assert(dof_build(&p,&i)&&p.count==2&&fabsf(p.c[0][1]-2.f/720)<1e-8f);
    i.width=i.depth_width=1280;i.height=i.depth_height=720;
    assert(dof_build(&p,&i)&&fabsf(p.c[0][0]-2.f/1280)<1e-8f&&p.c[1][2]==.85f);
    assert(fabsf(p.c[1][1]-100.00010f)<.0001f);
    i.width=i.depth_width=3840;i.height=i.depth_height=2160;
    assert(dof_build(&p,&i)&&fabsf(p.c[0][0]-2.f/1280)<1e-8f&&fabsf(p.c[0][1]-2.f/720)<1e-8f);
    i.native_mode=-1;assert(!dof_build(&p,&i)&&!p.count);i.native_mode=1;
    assert(dof_build(&p,&i)&&p.c[1][2]==1&&fabsf(p.c[1][1]-142.85655f)<.001f);
    i.depth_frame++;assert(!dof_build(&p,&i));i.depth_frame--;
    i.depth_generation++;assert(!dof_build(&p,&i));i.depth_generation--;
    i.complete_device_depth=0;assert(!dof_build(&p,&i));i.complete_device_depth=1;
    i.boundary_verified=0;assert(!dof_build(&p,&i));i.boundary_verified=1;
    i.expected_scene=0;assert(!dof_build(&p,&i));i.expected_scene=1;
    i.width=i.depth_width=1;i.height=i.depth_height=1;assert(dof_build(&p,&i)&&p.half_w==1&&p.half_h==1);
    i.mode=DOF_DISK2;i.radius_reference_pixels=NAN;assert(dof_build(&p,&i)&&p.mode==DOF_CLASSIC);
    i.radius_reference_pixels=12;i.signed_fp16_rt=0;assert(dof_build(&p,&i)&&p.mode==DOF_CLASSIC);
    printf("PASS %u pass plans, lifecycle/capability/size gates\n",n);
}
