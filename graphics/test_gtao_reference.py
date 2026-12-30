"""GTAO analytic arc versus independent quadrature, and geometry invariants."""
from pathlib import Path
import sys
import numpy as np
sys.path.insert(0,str(Path(__file__).resolve().parent/'tools'))
from gtao_reference import gtao,integrate,source_coords
rng=np.random.default_rng(713)
# Integrate cosine * solid angle Jacobian directly, not the closed form.
n=rng.uniform(-np.pi,np.pi,1024); hp=rng.uniform(0,np.pi,len(n)); hm=rng.uniform(-np.pi,0,len(n))
a=integrate(n,np.cos(n),np.sin(n),np.cos(hp),np.cos(hm))
t=hm[:,None]+(hp-hm)[:,None]*(np.arange(8192)[None,:]+.5)/8192
b=np.maximum(np.cos(t-n[:,None]),0)*np.abs(np.sin(t));b=b.mean(axis=1)*(hp-hm)
assert np.max(np.abs(a-b))<2e-6, np.max(np.abs(a-b))
# Full hemisphere with frontal normal gives one, closed horizon zero.
assert abs(integrate(0.,1.,0.,0.,0.)-1)<1e-7
assert integrate(0.,1.,0.,1.,1.)==0
h,w=96,160; d=np.full((h,w),20.,np.float32); n=np.zeros((h,w,3),np.float32); n[:,:,2]=1
flat=gtao(d,n,1.5,2.5,radius=6)
# Four slices approximate the azimuth integral. Flat perspective plane should be essentially white.
assert flat.min()>.99, (flat.min(),flat.mean())
d[:,w//2:]=18;near=gtao(d,n,1.5,2.5,radius=6);assert near[:,w//2-5:w//2].min()<.95
assert np.allclose(near[:,0],flat[:,0],atol=1e-6)
d[:,w//2:]=2000;far=gtao(d,n,1.5,2.5,radius=6);assert np.min(far[:,:w//2]-flat[:,:w//2])>-1e-5
d[:,w//2:]=0;missing=gtao(d,n,1.5,2.5,radius=6);assert np.all(missing[:,w//2:]==1);assert np.min(missing[:,:w//2]-flat[:,:w//2])>-1e-5
# Verify parity for left-handed eye depth and matching normal.
n[:,:,2]=-1;assert np.allclose(gtao(d,n,1.5,2.5,sign=1,radius=6),missing,atol=2e-6)
x,y=source_coords(1920,1080,3840,2160);assert np.array_equal(np.floor(x*3840).astype(int),np.arange(1,3840,2));assert np.array_equal(np.floor(y*2160).astype(int),np.arange(1,2160,2))
print('GTAO: 1024 quadrature comparisons, flat plane, occluder, far/invalid rejection, handedness and source grid PASS')
from gtao_reference import accumulated_gtao
n[:,:,2]=1;d.fill(20)
flat_jitter=accumulated_gtao(d,n,1.5,2.5,radius=6)
assert flat_jitter.min()>.99 and np.isfinite(flat_jitter).all()
d[:,w//2:]=18
phases=[gtao(d,n,1.5,2.5,radius=6,phase_index=i) for i in range(4)]
mean=accumulated_gtao(d,n,1.5,2.5,radius=6)
assert np.max(np.abs(mean-np.mean(phases,axis=0)))<.0006
assert np.max(np.abs(phases[0]-phases[1]))>.005
assert mean.min()<.95 and mean.max()<=1
assert np.array_equal(mean,accumulated_gtao(d,n,1.5,2.5,radius=6))
print('Jitter: deterministic four distinct phases, FP16 running mean, flat plane and occluder PASS')
# Cosine-domain shader rewrite must reproduce the original integral, including
# the back-facing hemisphere seam. Independently sample arbitrary horizons.
n=rng.uniform(-np.pi,np.pi,100000);cn=np.cos(n);sn=np.sin(n)
hp=rng.uniform(-1,1,n.size);hm=rng.uniform(-1,1,n.size)
lp=np.where(cn>=0,-sn,-1);lm=np.where(cn>=0,sn,-1)
up=np.where(cn>=0,1,sn);um=np.where(cn>=0,1,-sn)
def arc_cos(c,side):
    ss=np.maximum(1-c*c,0);s=side*np.sqrt(ss);h=side*np.arccos(c)
    return .5*(cn*ss+sn*(h-s*c))
new=np.maximum(arc_cos(np.clip(hp,lp,up),1)-arc_cos(up,1)+arc_cos(np.clip(hm,lm,um),-1)-arc_cos(um,-1),0)
err=np.max(np.abs(new-integrate(n,cn,sn,hp,hm)));assert err<1e-12,err
print('GTAO cosine-domain integral: 100,000 horizon comparisons PASS; max error',err)
