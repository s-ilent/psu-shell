"""Offline horizon-like AO prototype from captured eye-space depth and normals.
Not a production GTAO implementation. No game framebuffer compositing.
The radius is expressed in PSU eye-space units and scaled by the projection.
"""
import argparse, re, struct, zipfile
from pathlib import Path
import numpy as np
from PIL import Image
from analyze_comparison import decode_dds


def decode_normal(oct_rg):
    f=oct_rg.astype(np.float32)*2-1
    z=1-np.abs(f).sum(axis=-1)
    t=np.maximum(-z,0)
    f-=np.where(f>=0,1,-1)*t[...,None]
    n=np.concatenate([f,z[...,None]],axis=-1)
    return n/np.maximum(np.linalg.norm(n,axis=-1,keepdims=True),1e-10)


def reconstruct(depth, sx, sy, sign=-1):
    h,w=depth.shape
    x=(np.arange(w,dtype=np.float32)+.5)*2/w-1
    y=1-(np.arange(h,dtype=np.float32)+.5)*2/h
    return np.stack((depth*x[None,:]/sx,depth*y[:,None]/sy,depth*sign),axis=-1)


def horizon_ao(depth, normals, sx, sy, sign=-1, radius=8., directions=8, steps=6, bias=.12):
    """One maximum angular occluder per azimuth, with finite-radius falloff.
    Samples outside the image or beyond radius contribute zero. No far-depth clamp.
    """
    if radius<=0 or directions<1 or steps<1 or not 0<=bias<1:raise ValueError('invalid AO parameters')
    h,w=depth.shape
    valid=np.isfinite(depth)&(depth>0)&np.isfinite(normals).all(axis=-1)
    d=np.where(valid,depth,1).astype(np.float32)
    p=reconstruct(d,sx,sy,sign)
    yy,xx=np.indices((h,w),dtype=np.int32)
    # Offset in pixels corresponding to eye-space length radius at receiver depth.
    rx=radius*sx*w*.5/d;ry=radius*sy*h*.5/d
    total=np.zeros_like(d)
    for k in range(directions):
        angle=k*2*np.pi/directions
        horizon=np.zeros_like(d)
        for i in range(1,steps+1):
            scale=i/steps
            x=xx+np.rint(rx*np.cos(angle)*scale).astype(np.int32)
            y=yy+np.rint(ry*np.sin(angle)*scale).astype(np.int32)
            inside=(x>=0)&(x<w)&(y>=0)&(y<h)&((x!=xx)|(y!=yy))
            x=np.clip(x,0,w-1);y=np.clip(y,0,h-1)
            delta=p[y,x]-p
            dist=np.sqrt(np.sum(delta*delta,axis=-1))
            cosine=np.sum(normals*delta,axis=-1)/np.maximum(dist,1e-8)
            weight=np.clip((cosine-bias)/(1-bias),0,1)*np.clip(1-dist/radius,0,1)**2
            weight=np.where(inside&valid&valid[y,x]&(dist>1e-6),weight,0)
            horizon=np.maximum(horizon,weight)
        total+=horizon
    return np.where(valid,np.clip(1-total/directions,0,1),1)


def projection(log):
    # Only the canonical symmetric projection contract currently supported.
    rows=re.findall(r'AO projection ((?:0x[0-9A-Fa-f]{8} ?){16})',log)
    if not rows: rows=re.findall(r'lighting_matrix sample=\d+ index=3 ((?:0x[0-9A-Fa-f]{8} ?){16})',log)
    if not rows:raise ValueError('no captured projection')
    mats={tuple(int(x,16) for x in row.split()) for row in rows}
    if len(mats)!=1:raise ValueError('multiple projections in capture; select the matching frame explicitly')
    m=np.array([struct.unpack('<f',struct.pack('<I',x))[0] for x in mats.pop()])
    if np.any(m[[1,2,3,4,6,7,8,9,12,13,15]]!=0) or m[11] not in [-1,1] or min(m[0],m[5])<=0:raise ValueError('noncanonical projection')
    return float(m[0]),float(m[5]),float(m[11])


def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('capture');parser.add_argument('output',type=Path);parser.add_argument('--radius',type=float,default=8);parser.add_argument('--stride',type=int,default=2)
    args=parser.parse_args();
    if args.stride<1:raise ValueError('invalid stride')
    with zipfile.ZipFile(args.capture) as z:
        a=decode_dds(z.read('depthnormals.dds'))
        sx,sy,sign=projection(z.read('capture.log').decode('ascii',errors='replace'))
    # Sample a fixed phase of the original raster, not an average over depth edges.
    a=a[args.stride//2::args.stride,args.stride//2::args.stride]
    d=a[:,:,2]; n=decode_normal(a[:,:,:2]);ao=horizon_ao(d,n,sx,sy,sign,args.radius)
    Image.fromarray(np.uint8(np.rint(ao*255))).save(args.output)
    print(f'projection {sx:.6g}, {sy:.6g}, sign {sign:g}; AO {ao.shape[1]}x{ao.shape[0]}, radius {args.radius:g}, mean {ao.mean():.5f}, min {ao.min():.5f}; no compositing')

if __name__=='__main__': main()
