#ifndef PSU_DOF_FILTER_FOLD_H
#define PSU_DOF_FILTER_FOLD_H
/* Exact in ideal linear-sampler arithmetic for same-size texel-centred
 * passes. Expand fractional offsets onto the integer lattice, then pair
 * adjacent same-sign coefficients independently per vertical sampler.
 * No pairing of non-proportional complex horizontal weights. */
#define DF_FOLD_RADIUS 16
#define DF_FOLD_ROWS 17
typedef struct { unsigned entry, taps; float c[DF_FOLD_ROWS][4]; } DofFold;
static inline int dof_fold_axis(const float (*weights)[4],float stride,unsigned channels,
                               unsigned vertical,DofFold* out)
{
    float a[DF_FOLD_RADIUS+1][4];
    unsigned i,j,k,extent=0,max_pairs=0;
    out->taps=0;
    if(!(stride>0.f&&stride<=2.f)||!(channels==2||channels==4))return 0;
    for(i=0;i<=DF_FOLD_RADIUS;++i)for(k=0;k<4;++k)a[i][k]=0;
    for(i=0;i<DF_FOLD_ROWS;++i)for(k=0;k<4;++k)out->c[i][k]=0;
    for(k=0;k<channels;++k)a[0][k]=weights[8][k];
    for(i=1;i<=8;++i) {
        float x=i*stride; j=(unsigned)x;
        float f=x-j;
        for(k=0;k<channels;++k) {
            a[j][k]+=weights[8+i][k]*(1.f-f)*(j?1.f:2.f);
            if(f>0.f)a[j+1][k]+=weights[8+i][k]*f;
        }
        if(j+(f>0.f)>extent)extent=j+(f>0.f);
    }
    if(!vertical) {
        unsigned radius=extent<=4?4:extent<=6?6:0;
        if(!radius)return 0;
        out->taps=2*radius+1;
        for(i=0;i<out->taps;++i)for(k=0;k<channels;++k) {
            j=i>radius?i-radius:radius-i;
            out->c[i][k]=a[j][k];
        }
        return 1;
    }
    for(k=0;k<channels;++k) {
        unsigned pairs=0;
        out->c[0][k]=a[0][k];
        for(i=1;i<=extent;) {
            float x=a[i][k],y=i<extent?a[i+1][k]:0.f,offset=(float)i,w=x;
            if(x==0.f){++i;continue;}
            if(y!=0.f&&((x>0.f)==(y>0.f))) {
                w=x+y;offset+=y/w;i+=2;
            } else ++i;
            if(pairs>=7)return 0;
            out->c[1+2*pairs][k]=offset;
            out->c[2+2*pairs][k]=w;++pairs;
        }
        if(pairs>max_pairs)max_pairs=pairs;
    }
    out->taps=max_pairs<=4?9:max_pairs<=6?13:15;
    return 1;
}
#endif
