"""Independent NumPy reference for the D3D9 paired-slice GTAO diagnostic.
Jimenez et al. (2016), cosine-weighted analytic arc integration; hemisphere-aware
finite-radius falloff as described by XeGTAO. No temporal filter or compositing.
"""
import numpy as np

def arc(h,n,cn,sn):
    return (cn+2*h*sn-np.cos(2*h-n))*.25

def bounds(n):
    return (np.where(n<-np.pi/2,n+1.5*np.pi,np.clip(n-np.pi/2,0,np.pi)),
            np.where(n<-np.pi/2,np.pi,np.clip(n+np.pi/2,0,np.pi)),
            np.where(n>np.pi/2,-np.pi,np.clip(n-np.pi/2,-np.pi,0)),
            np.where(n>np.pi/2,n-1.5*np.pi,np.clip(n+np.pi/2,-np.pi,0)))

def integrate(n,cn,sn,hpos,hneg):
    lp,hp,lm,hm=bounds(n)
    p=np.clip(np.arccos(np.clip(hpos,-1,1)),lp,hp)
    m=np.clip(-np.arccos(np.clip(hneg,-1,1)),lm,hm)
    return np.maximum(arc(p,n,cn,sn)-arc(lp,n,cn,sn)+arc(m,n,cn,sn)-arc(hm,n,cn,sn),0)

def source_coords(w,h,full_w,full_h):
    x=(np.floor((np.arange(w,dtype=np.float32)+.5)*(full_w/w))+.5)/full_w
    y=(np.floor((np.arange(h,dtype=np.float32)+.5)*(full_h/h))+.5)/full_h
    return x,y

def gtao(depth,normals,sx,sy,sign=-1,radius=8.,slices=4,steps=6,falloff_start=.75,full_shape=None,phase_index=None,d3d9_centres=True):
    if radius<=0 or slices<1 or steps<1 or not 0<=falloff_start<1:raise ValueError('invalid GTAO parameters')
    h,w=depth.shape;fh,fw=full_shape or (h,w)
    valid=np.isfinite(depth)&(depth>0)&(depth<=65504)&np.isfinite(normals).all(axis=-1)
    d=np.where(valid,depth,1).astype(np.float32)
    xx,yy=source_coords(w,h,fw,fh)
    if d3d9_centres: xx=xx-.5/fw;yy=yy-.5/fh
    p=np.stack((d*(2*xx[None,:]-1)/sx,d*(1-2*yy[:,None])/sy,d*sign),axis=-1)
    V=-p/np.maximum(np.linalg.norm(p,axis=-1,keepdims=True),1e-10)
    rx=radius*sx*w*.5/d;ry=radius*sy*h*.5/d
    # Tile receiver rows to bound peak temporaries at 4K.
    output=np.ones_like(d)
    for y0 in range(0,h,128):
        sl=slice(y0,min(y0+128,h)); P=p[sl]; v=V[sl]; N=normals[sl]
        yy,xx=np.indices(P.shape[:2],dtype=np.int32);yy+=y0
        total=np.zeros(P.shape[:2],np.float32)
        bx=xx%2;by=yy%2;cx=(xx//2)%2;cy=(yy//2)%2
        phase=(4*(2*np.abs(bx-by)+by)+2*np.abs(cx-cy)+cy+.5).astype(np.float32)/16
        if phase_index is not None:
            phase=(( (xx*275+yy*24)%4096 *53)%4096)/4096.+phase_index*.25
            phase=np.mod(phase,1).astype(np.float32)
            radial=np.mod((((((xx+17)*24-(yy+31)*275)%4096)*53)%4096)/4096.+((phase_index*3)%4)*.25,1).astype(np.float32)
        X=np.array([1,0,0],np.float32)-v*v[:,:,0,None];X/=np.linalg.norm(X,axis=-1,keepdims=True)
        Y=sign*np.cross(v,X)
        for k in range(slices):
            phi=(k+phase)*np.float32(np.pi/slices)
            T=X*np.cos(phi)[...,None]+Y*np.sin(phi)[...,None]
            D=T-v*(T[:,:,2,None]/v[:,:,2,None]);D/=np.linalg.norm(D,axis=-1,keepdims=True)
            dx=D[:,:,0];dy=-D[:,:,1]
            nv=np.sum(N*v,axis=-1);nt=np.sum(N*T,axis=-1)
            ln=np.sqrt(nv*nv+nt*nt);cn=np.clip(nv/np.maximum(ln,1e-10),-1,1);sn=np.clip(nt/np.maximum(ln,1e-10),-1,1)
            n=np.where(nt<0,-1,1).astype(np.float32)*np.arccos(cn)
            lp,hp,lm,hm=bounds(n); low=[np.cos(hp),np.cos(lm)]; horizons=[x.copy() for x in low]
            for i in range(1,steps+1):
                t=i/steps if phase_index is None else np.maximum((i-1+np.mod(radial+k*.25,1))/steps,.001)
                ox=np.rint(rx[sl]*dx*t).astype(np.int32);oy=np.rint(ry[sl]*dy*t).astype(np.int32)
                for side,sgn in enumerate((1,-1)):
                    x=xx+ox*sgn;y=yy+oy*sgn
                    inside=(x>=0)&(x<w)&(y>=0)&(y<h)&((ox!=0)|(oy!=0))
                    x=np.clip(x,0,w-1);y=np.clip(y,0,h-1)
                    delta=p[y,x]-P;dist=np.linalg.norm(delta,axis=-1)
                    c=np.clip(np.sum(delta*v,axis=-1)/np.maximum(dist,1e-10),-1,1)
                    weight=np.clip((1-dist/radius)/(1-falloff_start),0,1)
                    good=inside&valid[y,x]&valid[sl]&(dist>1e-6)&(dist<radius)
                    horizon=np.where(good,low[side]+(c-low[side])*weight,low[side]);horizons[side]=np.maximum(horizons[side],horizon)
            total+=np.where(ln>1e-5,ln*integrate(n,cn,sn,*horizons),0)
        output[sl]=np.where(valid[sl],np.clip(total/slices,0,1),1)
    return output


def accumulated_gtao(*args, phases=4, **kwargs):
    """Match the GPU running mean, including intermediate FP16 storage."""
    result=None
    for i in range(phases):
        v=gtao(*args,phase_index=i,**kwargs)
        result=v if result is None else result+(v-result)/(i+1)
        if i+1<phases:result=result.astype(np.float16).astype(np.float32)
    return result
