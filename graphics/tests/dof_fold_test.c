#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "../research/dof-filter-core/dof_plan.h"
static float sample(const float* a,int n,float x)
{
    int i=(int)floorf(x);float t=x-i;
    int j=i+1;if(i<0)i=0;if(i>=n)i=n-1;if(j<0)j=0;if(j>=n)j=n-1;
    return a[i]*(1-t)+a[j]*t;
}
int main(void)
{
    unsigned cases=0,fast=0;float worst=0;
    for(unsigned m=DOF_DISK1;m<=DOF_DISK2;++m)
    for(unsigned axis=0;axis<2;++axis)
    for(unsigned u=1;u<=512;++u) {
        float w[17][4],stride=u/256.f;DofFold f;
        unsigned channels=m==DOF_DISK2?4:2;
        const float (*src)[4]=axis?(m==DOF_DISK2?dof_v2:dof_v1):(m==DOF_DISK2?dof_h2:dof_h1);
        for(unsigned i=0;i<17;++i)for(unsigned k=0;k<4;++k)w[i][k]=src[i>8?i-8:8-i][k];
        ++cases;if(!dof_fold_axis(w,stride,channels,axis,&f))continue;
        ++fast;assert(f.taps==9||f.taps==13||f.taps==15);
        for(unsigned k=0;k<channels;++k)for(int pattern=0;pattern<4;++pattern) {
            float a[41];for(int i=0;i<41;++i)a[i]=pattern==0?1.f:pattern==1?(i==20?1.f:0.f):pattern==2?(i>=20?1.f:0.f):((i*37+11)%23-11)/11.f;
            for(int x=0;x<41;++x) {
                float ref=0,out=0;
                for(int j=0;j<17;++j)ref+=sample(a,41,x+(j-8)*stride)*w[j][k];
                if(!axis)for(unsigned j=0;j<f.taps;++j)out+=sample(a,41,x+(int)j-(int)(f.taps/2))*f.c[j][k];
                else {out=a[x]*f.c[0][k];for(unsigned j=0;j<f.taps/2;++j) {
                    float d=f.c[1+2*j][k];out+=(sample(a,41,x+d)+sample(a,41,x-d))*f.c[2+2*j][k];
                }}
                float e=fabsf(out-ref);if(e>worst)worst=e;assert(e<0.000025f);
            }
        }
    }
    assert(fast>0&&fast<cases);
    printf("PASS %u folded of %u kernel candidates, max absolute pre-normalization error %.9g\n",fast,cases,worst);
}
