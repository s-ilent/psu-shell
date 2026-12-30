/* CPU image model: actual kernel constants, clamp, signed FP16 H targets,
 * confidence normalization and masked HDR input. Not GPU sampler precision. */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "../research/dof-filter-core/dof_plan.h"
#define W 41
#define H 33
static float input[4][H][W], horizontal[2][4][4][H][W];
static float output[2][4][H][W];
static float sample(const float* a,int n,int pitch,float x)
{
    int i=(int)floorf(x),j=i+1;float t=x-i;
    if(i<0)i=0;if(i>=n)i=n-1;if(j<0)j=0;if(j>=n)j=n-1;
    return a[i*pitch]*(1.f-t)+a[j*pitch]*t;
}
static float clamp01(float x){return x<0?0:x>1?1:x;}
static void render(unsigned mode,unsigned optimized,float stride)
{
    unsigned channels=mode==DOF_DISK2?4:2;
    const float (*hw)[4]=mode==DOF_DISK2?dof_h2:dof_h1;
    const float (*vw)[4]=mode==DOF_DISK2?dof_v2:dof_v1;
    float h[17][4],v[17][4]; DofFold hf,vf;
    for(unsigned i=0;i<17;++i)for(unsigned k=0;k<4;++k) {
        unsigned j=i>8?i-8:8-i;h[i][k]=hw[j][k];v[i][k]=vw[j][k];
    }
    int fh=optimized&&dof_fold_axis(h,stride,channels,0,&hf);
    int fv=optimized&&dof_fold_axis(v,stride,channels,1,&vf);
    for(unsigned k=0;k<channels;++k)for(unsigned c=0;c<4;++c)
    for(int y=0;y<H;++y)for(int x=0;x<W;++x) {
        float a=0;
        if(fh)for(unsigned j=0;j<hf.taps;++j)
            a+=sample(input[c][y],W,1,x+(int)j-(int)(hf.taps/2))*hf.c[j][k];
        else for(int j=0;j<17;++j)a+=sample(input[c][y],W,1,x+(j-8)*stride)*h[j][k];
        horizontal[optimized][k][c][y][x]=(float)(_Float16)a;
    }
    for(int y=0;y<H;++y)for(int x=0;x<W;++x) {
        float a[4]={0};
        for(unsigned c=0;c<4;++c)for(unsigned k=0;k<channels;++k) {
            const float* col=&horizontal[optimized][k][c][0][x];
            if(fv) {
                a[c]+=col[y*W]*vf.c[0][k];
                for(unsigned j=0;j<vf.taps/2;++j) {
                    float d=vf.c[1+2*j][k];a[c]+=(sample(col,H,W,y+d)+sample(col,H,W,y-d))*vf.c[2+2*j][k];
                }
            } else for(int j=0;j<17;++j)a[c]+=sample(col,H,W,y+(j-8)*stride)*v[j][k];
        }
        float conf=clamp01((a[3]-.15f)/.35f);conf=conf*conf*(3-2*conf);
        for(unsigned c=0;c<3;++c)output[optimized][c][y][x]=(float)(_Float16)(fmaxf(0,a[c]/fmaxf(a[3],.15f))*conf);
        output[optimized][3][y][x]=(float)(_Float16)conf;
    }
}
int main(void)
{
    float worst_rgb=0,worst_alpha=0;double squared=0;unsigned long long count=0;unsigned cases=0;
    const float stride[]={.125f,.42857143f,.71428571f,.95238095f,1.f,1.42857143f,1.75f,2.1f};
    for(unsigned p=0;p<4;++p) {
        for(int y=0;y<H;++y)for(int x=0;x<W;++x) {
            float coverage=p==0?1.f:p==1?(x>=W/2?1.f:0.f):p==2?((x+y)%11)/10.f:(x>5&&x<W-6&&y>4&&y<H-5?.85f:.03f);
            input[3][y][x]=coverage;
            for(unsigned c=0;c<3;++c) {
                float value=p==0?(x==W/2&&y==H/2?8.f:0.2f):p==1?(x>=W/2?4.f:0.f):
                    ((x*37+y*29+(int)c*11)%53)/8.f;
                input[c][y][x]=value*coverage;
            }
        }
        for(unsigned m=DOF_DISK1;m<=DOF_DISK2;++m)for(unsigned s=0;s<sizeof(stride)/sizeof(stride[0]);++s) {
            render(m,0,stride[s]);render(m,1,stride[s]);++cases;
            for(unsigned c=0;c<4;++c)for(int y=0;y<H;++y)for(int x=0;x<W;++x) {
                float e=fabsf(output[0][c][y][x]-output[1][c][y][x]);
                if(c==3){if(e>worst_alpha)worst_alpha=e;}else{if(e>worst_rgb)worst_rgb=e;}
                squared+=(double)e*e;++count;
            }
        }
    }
    double rms=sqrt(squared/count);
    assert(worst_rgb<0.02f&&worst_alpha<0.005f&&rms<0.001);
    printf("PASS %u masked HDR image cases, %llu channels: max RGB %.9g, max confidence %.9g, RMS %.9g\n",cases,count,worst_rgb,worst_alpha,rms);
}
