from pathlib import Path
import sys
import numpy as np
sys.path.insert(0,str(Path(__file__).resolve().parent/'tools'))
from preview_ao import horizon_ao,decode_normal
h,w=96,160; d=np.full((h,w),20.,np.float32); n=np.zeros((h,w,3),np.float32); n[:,:,2]=1
flat=horizon_ao(d,n,1.5,2.5,radius=6)
assert np.allclose(flat,1,atol=1e-6)
# A nearby protrusion must occlude a receiver; a distant background cannot.
d[:,w//2:]=18; near=horizon_ao(d,n,1.5,2.5,radius=6);assert near[:,w//2-5:w//2].min()<.96
assert np.allclose(near[:,0],1)
d[:,w//2:]=2000;far=horizon_ao(d,n,1.5,2.5,radius=6);assert np.allclose(far,1)
d[:,w//2:]=0;missing=horizon_ao(d,n,1.5,2.5,radius=6);assert np.allclose(missing,1)
assert np.allclose(decode_normal(np.array([[[.5,.5],[1,1]]],dtype=np.float32)),[[[0,0,1],[0,0,-1]]])
print('AO reference: flat plane, nearby occlusion, finite-radius rejection, invalid depth, octahedral decode PASS')
from compare_ao import bilateral,sample_grid,report
v=np.ones((8,12),np.float32);v[:,6:]=.25
d=np.ones_like(v)*20;n=np.zeros((*d.shape,3),np.float32);n[:,:,2]=1
smoothed=bilateral(v,d,n);assert smoothed[:,5].min()<1 and smoothed[:,6].max()>.25
assert np.allclose(bilateral(np.ones_like(v),d,n),1)
d[:,6:]=2000;assert np.allclose(bilateral(v,d,n),v)
d[:]=20;n[:,6:,2]=-1;assert np.allclose(bilateral(v,d,n),v)
d[:,6:]=0;assert np.allclose(bilateral(v,d,n)[:,6:],1)
a=np.arange(4*8).reshape(4,8);assert np.array_equal(sample_grid(a,2,1),a[2::4,2::4])
assert report(np.array([0,255]),np.array([0.,1.]))['max_codes']==0
print('AO filter reference: constant field, spatial smoothing, depth and normal discontinuity, invalid samples, grid phase PASS')
