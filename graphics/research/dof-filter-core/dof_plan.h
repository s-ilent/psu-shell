#ifndef PSU_DOF_PLAN_H
#define PSU_DOF_PLAN_H
#include "dof_weights.h"
#include "dof_filter_fold.h"
#include "../../modules/post_lifetime.h"
/* Pure pass/constant construction. No device acquisition or independent owner. */
enum DofMode { DOF_OFF, DOF_CLASSIC, DOF_DISK1, DOF_DISK2 };
enum DofPass { DOF_PREPARE, DOF_CLASSIC_BLUR, DOF_H1, DOF_H2, DOF_V1, DOF_V2, DOF_COMPOSITE_CLASSIC, DOF_COMPOSITE_DISK, DOF_VS, DOF_REDUCE, DOF_COMPOSITE_MULTI, DOF_H1FOLD9, DOF_H1FOLD13, DOF_H2FOLD9, DOF_H2FOLD13, DOF_V1PAIR9, DOF_V1PAIR13, DOF_V2PAIR9, DOF_V2PAIR13, DOF_V1PAIR15, DOF_V2PAIR15, DOF_ENTRY_COUNT };
enum DofResource { DOF_SCENE, DOF_DEPTH, DOF_PREP, DOF_REAL1, DOF_IMAG1, DOF_REAL2, DOF_IMAG2, DOF_BLUR, DOF_QPREP, DOF_QREAL1, DOF_QIMAG1, DOF_QREAL2, DOF_QIMAG2, DOF_QBLUR, DOF_TARGET };
typedef struct { unsigned entry, nread, nwrite, read[4], write[4]; } DofStep;
typedef struct { unsigned mode, count, w, h, half_w, half_h, quarter_w, quarter_h; DofStep step[7]; float c[38][4]; } DofPlan;
typedef struct {
    unsigned width, height, generation, frame;
    unsigned depth_width, depth_height, depth_generation, depth_frame;
    unsigned complete_device_depth, expected_scene, boundary_verified;
    unsigned signed_fp16_rt, fp16_filter, mrt_count;
    unsigned mode;
    int native_mode;
    float radius_reference_pixels;
} DofInput;
/* The caller establishes capability/identity at the existing renderer boundary.
 * Return 0 without scheduling a draw if the depth contract is absent/stale. */
static inline int dof_build(DofPlan *out, const DofInput *in) {
    DofPlan *p=out; unsigned i,j,k, mode=in->mode;
    /* The lean x86 proxy links without a CRT. Explicit volatile byte stores
       prevent aggregate initialization from emitting an external memset. */
    for (i=0;i<sizeof(*p);++i) ((volatile unsigned char*)p)[i]=0;
    if (!mode || mode>DOF_DISK2 || in->native_mode<0 || !in->expected_scene || !in->boundary_verified ||
        !in->complete_device_depth || !in->width || !in->height ||
        in->width!=in->depth_width || in->height!=in->depth_height ||
        in->generation!=in->depth_generation || in->frame!=in->depth_frame) { return 0; }
    if (mode>=DOF_DISK1 && (!in->signed_fp16_rt || !in->fp16_filter || in->mrt_count<2 ||
                          !(in->radius_reference_pixels>=2 && in->radius_reference_pixels<=32))) mode=DOF_CLASSIC;
    if (mode==DOF_DISK2 && in->mrt_count<4) mode=DOF_DISK1;
    p->mode=mode; p->w=in->width; p->h=in->height;
    p->half_w=p->w/2 ? p->w/2:1; p->half_h=p->h/2 ? p->h/2:1;
    p->quarter_w=(p->half_w+1)/2; p->quarter_h=(p->half_h+1)/2;
    p->c[1][0]=in->native_mode==1?.993f:.990f;
    /* Match reciprocal range computed from the recovered float32 threshold. */
    p->c[1][1]=1.f/(1.f-p->c[1][0]);
    p->c[1][2]=in->native_mode==1?1.f:.85f;
    p->c[2][0]=1.f/p->w; p->c[2][1]=1.f/p->h;
    p->c[2][2]=.15f; p->c[2][3]=.5f;
    /* Console-style reference: original 1280x720 uses 2/W,2/H.
       Preserve apparent 720p footprint at larger targets, not literal two
       output pixels. Enhanced aperture keeps its existing PC reference. */
    {float ref_h=mode==DOF_CLASSIC?720.f:((float)p->w/p->h < 1.5f ? 768.f:648.f);
     float s=mode==DOF_CLASSIC?2.f:in->radius_reference_pixels/7.f;
     p->c[0][1]=s/ref_h; p->c[0][0]=p->c[0][1]*p->h/p->w;}
    if (mode==DOF_CLASSIC) {
        p->count=2;
        p->step[0]=(DofStep){DOF_CLASSIC_BLUR,1,1,{DOF_SCENE},{DOF_BLUR}};
        p->step[1]=(DofStep){DOF_COMPOSITE_CLASSIC,2,1,{DOF_BLUR,DOF_DEPTH},{DOF_TARGET}};
    } else {
        const float (*h)[4]=mode==DOF_DISK2?dof_h2:dof_h1;
        const float (*v)[4]=mode==DOF_DISK2?dof_v2:dof_v1;
        k=mode==DOF_DISK2?4:2;
        for(i=0;i<17;++i){unsigned a=i>8?i-8:8-i; for(j=0;j<4;++j){p->c[4+i][j]=h[a][j];p->c[21+i][j]=v[a][j];}}
        p->count=4;
        p->step[0]=(DofStep){DOF_PREPARE,2,1,{DOF_SCENE,DOF_DEPTH},{DOF_PREP}};
        p->step[1]=(DofStep){mode==DOF_DISK2?DOF_H2:DOF_H1,1,k,{DOF_PREP},{DOF_REAL1,DOF_IMAG1,DOF_REAL2,DOF_IMAG2}};
        p->step[2]=(DofStep){mode==DOF_DISK2?DOF_V2:DOF_V1,k,1,{DOF_REAL1,DOF_IMAG1,DOF_REAL2,DOF_IMAG2},{DOF_BLUR}};
        p->step[3]=(DofStep){DOF_COMPOSITE_DISK,2,1,{DOF_BLUR,DOF_DEPTH},{DOF_TARGET}};
        /* For wider apertures, preserve two independently filtered scales. */
        if (in->radius_reference_pixels>=8.f && p->half_w>1 && p->half_h>1) {
            p->count=7;
            /* Reduce before H: after H consumes PREP, V can overwrite that
               physical target. QPREP similarly dies before quarter V. */
            p->step[3]=p->step[2];p->step[2]=p->step[1];
            p->step[1]=(DofStep){DOF_REDUCE,1,1,{DOF_PREP},{DOF_QPREP}};
            p->step[4]=(DofStep){mode==DOF_DISK2?DOF_H2:DOF_H1,1,k,{DOF_QPREP},{DOF_QREAL1,DOF_QIMAG1,DOF_QREAL2,DOF_QIMAG2}};
            p->step[5]=(DofStep){mode==DOF_DISK2?DOF_V2:DOF_V1,k,1,{DOF_QREAL1,DOF_QIMAG1,DOF_QREAL2,DOF_QIMAG2},{DOF_QBLUR}};
            p->step[6]=(DofStep){DOF_COMPOSITE_MULTI,3,1,{DOF_BLUR,DOF_DEPTH,DOF_QBLUR},{DOF_TARGET}};
        }
    }
    return 1;
}
static inline int dof_quarter(unsigned id) { return id>=DOF_QPREP && id<=DOF_QBLUR; }
static inline void dof_size(const DofPlan* p,unsigned id,unsigned* w,unsigned* h) {
    *w=id==DOF_TARGET?p->w:dof_quarter(id)?p->quarter_w:p->half_w;
    *h=id==DOF_TARGET?p->h:dof_quarter(id)?p->quarter_h:p->half_h;
}
static inline void dof_step_uv(const DofPlan* p,const DofStep* s,float* x,float* y) {
    float scale=(p->count==7 && (s->entry==DOF_H1 || s->entry==DOF_H2 ||
                 s->entry==DOF_V1 || s->entry==DOF_V2) && !dof_quarter(s->write[0]))?.5f:1.f;
    *x=p->c[0][0]*scale; *y=p->c[0][1]*scale;
}
/* Select an exact cheaper kernel only for texel-centred, same-size H/V.
 * Keep logical graph entries unchanged for lifetime and timing policy. */
static inline void dof_fold_step(const DofPlan* p,const DofStep* s,DofFold* f) {
    unsigned e=s->entry,w,h,vertical,channels;float x,y;
    f->entry=e;f->taps=0;
    if(e!=DOF_H1&&e!=DOF_H2&&e!=DOF_V1&&e!=DOF_V2)return;
    vertical=e==DOF_V1||e==DOF_V2;channels=(e==DOF_H2||e==DOF_V2)?4:2;
    dof_size(p,s->write[0],&w,&h);
    if(s->nread!= (vertical?channels:1u)||!w||!h)return;
    for(unsigned j=0;j<s->nread;++j) {
        unsigned rw,rh,id=s->read[j];
        if(id<DOF_PREP||id>=DOF_TARGET)return;
        dof_size(p,id,&rw,&rh);
        if(rw!=w||rh!=h)return;
    }
    dof_step_uv(p,s,&x,&y);
    if(!dof_fold_axis(vertical?p->c+21:p->c+4,vertical?y*h:x*w,channels,vertical,f)) {
        f->taps=0;return;
    }
    f->entry=f->taps==15?DOF_V1PAIR15+(channels==4):
        DOF_H1FOLD9+(vertical?4:0)+(channels==4?2:0)+(f->taps==13);
}
static inline int dof_lifetime(const DofPlan* p,unsigned colour,PWLife* life) {
    unsigned i,j,r,w,width,height,id;
    if(!p->count||p->count>7)return 0;
    pwl_init(life,(1u<<DOF_SCENE)|(1u<<DOF_DEPTH),1u<<DOF_TARGET);
    for(i=0;i<p->count;++i) {
        const DofStep* s=&p->step[i];r=w=0;
        if(s->nread>4||s->nwrite>4)return 0;
        for(j=0;j<s->nread;++j) {
            id=s->read[j];if(id>DOF_TARGET)return 0;r|=1u<<id;
        }
        for(j=0;j<s->nwrite;++j) {
            id=s->write[j];if(id>DOF_TARGET||(w&(1u<<id)))return 0;w|=1u<<id;
            if(id==DOF_TARGET)continue;
            dof_size(p,id,&width,&height);
            if(!pwl_desc(life,id,width,height,p->mode==DOF_CLASSIC?colour:113u))return 0;
        }
        if(!pwl_pass(life,r,w,0))return 0;
    }
    return pwl_finish(life);
}
#endif
