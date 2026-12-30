"""Compare exported GPU AO against the CPU reference with identical sampling.
Uses the exact projection validated during the final geometry replay.
"""
import argparse, io, zipfile, re
import numpy as np
from PIL import Image
from analyze_comparison import decode_dds
from preview_ao import projection,decode_normal,horizon_ao
from gtao_reference import gtao, accumulated_gtao


def sample_grid(a,w,h):
    ys=np.minimum(((np.arange(h)+.5)*a.shape[0]/h).astype(int),a.shape[0]-1)
    xs=np.minimum(((np.arange(w)+.5)*a.shape[1]/w).astype(int),a.shape[1]-1)
    return a[ys[:,None],xs[None,:]]


def bilateral(visibility,d,n,depth_width=.8):
    h,w=d.shape
    valid=np.isfinite(d)&(d>0)&np.isfinite(n).all(axis=-1)
    s=np.zeros_like(visibility);weights=np.zeros_like(visibility)
    for y in (-1,0,1):
        for x in (-1,0,1):
            ys=slice(max(0,-y),min(h,h-y));xs=slice(max(0,-x),min(w,w-x))
            yt=slice(max(0,y),min(h,h+y));xt=slice(max(0,x),min(w,w+x))
            good=valid[ys,xs]&valid[yt,xt]
            delta=np.where(good,d[ys,xs]-d[yt,xt],0)
            dot=np.where(good,np.sum(n[ys,xs]*n[yt,xt],axis=-1),0)
            q=np.exp2(-np.abs(delta)/depth_width)*np.clip(dot,0,1)**8*(2 if x==0 else 1)*(2 if y==0 else 1)
            q=np.where(good,q,0);s[ys,xs]+=visibility[yt,xt]*q;weights[ys,xs]+=q
    return np.where(valid&(weights>1e-6),s/np.maximum(weights,1e-6),1)


def report(gpu,cpu):
    diff=np.abs(gpu.astype(np.float32)-np.rint(cpu*255));return {'mae_codes':float(diff.mean()),'p99_codes':float(np.percentile(diff,99)),'max_codes':float(diff.max()),'within_one_code':float((diff<=1).mean())}


def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('capture');args=p.parse_args()
    with zipfile.ZipFile(args.capture) as z:
        a=decode_dds(z.read('depthnormals.dds'));log=z.read('capture.log').decode(errors='replace');sx,sy,sign=projection(log)
        raw=np.array(Image.open(io.BytesIO(z.read('ao-raw.png'))).convert('L'));filtered=np.array(Image.open(io.BytesIO(z.read('ao-filtered.png'))).convert('L'))
    modern="GTAO capture complete" in log;div=2 if modern else 4
    full_shape=a.shape[:2]
    assert raw.shape==filtered.shape==tuple((v+div-1)//div for v in full_shape)
    a=sample_grid(a,raw.shape[1],raw.shape[0]);d=a[:,:,2];n=decode_normal(a[:,:,:2]);cpu=(accumulated_gtao if "phases=4" in log else gtao)(d,n,sx,sy,sign,full_shape=full_shape,d3d9_centres=any(tuple(map(int,v.split("."))) >= (0,8,14) for v in re.findall(r"build=(\d+\.\d+\.\d+)",log))) if modern else horizon_ao(d,n,sx,sy,sign,radius=8.)
    print('raw vs CPU:',report(raw,cpu));print('filtered vs CPU filter of GPU raw:',report(filtered,bilateral(raw.astype(np.float32)/255,d,n)))

if __name__=='__main__':main()
