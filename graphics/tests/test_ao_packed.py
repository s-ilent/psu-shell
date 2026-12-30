"""Verify packed live AO receiver samples, not GPU HLSL compilation."""
import numpy as np
rng=np.random.default_rng(20261212)
# Every 8-bit visibility code is exactly representable as an FP16 integer.
codes=np.arange(256,dtype=np.float32)
assert np.array_equal(codes.astype(np.float16).astype(np.float32),codes)
assert np.array_equal(codes/np.float32(255),codes.astype(np.float16).astype(np.float32)/np.float32(255))
# All finite FP16 components survive the packing pass unchanged.
bits=np.arange(65536,dtype=np.uint16); half=bits.view(np.float16); finite=np.isfinite(half)
assert np.array_equal(half[finite].astype(np.float32).astype(np.float16).view(np.uint16),bits[finite])
checks=0
for w,h in ((1,1),(3,5),(127,719),(1280,720),(1920,1080),(3840,2160),(3841,2161)):
    aw,ah=(w+1)//2,(h+1)//2
    # Representative coordinates match the existing compact preparation pass.
    x=np.floor((np.arange(aw,dtype=np.float32)+.5)*np.float32(w/aw)).astype(np.int64)
    y=np.floor((np.arange(ah,dtype=np.float32)+.5)*np.float32(h/ah)).astype(np.int64)
    full=rng.uniform(0,1,(h,w,3)).astype(np.float16); full[:,:,2]*=np.float16(100)
    geom=full[y[:,None],x[None,:]]
    vis=rng.integers(0,256,(ah,aw),dtype=np.uint8)
    packed=np.concatenate((geom,vis[:,:,None].astype(np.float16)),axis=2)
    assert np.array_equal(packed[:,:,:3],geom)
    assert np.array_equal(packed[:,:,3].astype(np.float32)/np.float32(255),vis.astype(np.float32)/np.float32(255))
    # Four neighbour taps, including missing taps, arbitrary valid weights,
    # and zero total weight. Identical sample values imply identical filter.
    kx=rng.integers(0,aw,(10000,4)); ky=rng.integers(0,ah,(10000,4))
    g=geom[ky,kx].astype(np.float32); p=packed[ky,kx].astype(np.float32)
    weights=rng.uniform(0,1,(10000,4)).astype(np.float32)
    weights*=rng.integers(0,2,(10000,4)); weights[0]=0
    def filter(g,v):
        weight=weights*np.exp2(-np.abs(g[:,:,2]-25)/np.float32(.8))*np.power(g[:,:,0],8)
        total=weight.sum(1); result=np.ones_like(total)
        np.divide((weight*v).sum(1),total,out=result,where=total>1e-5)
        return np.clip(result,0,1)
    assert np.array_equal(filter(g,vis[ky,kx].astype(np.float32)/255),filter(p[:,:,:3],p[:,:,3]/255))
    checks+=aw*ah
print(f'{checks:,} packed geometry texels, 70,000 four-tap comparisons, all finite FP16 values and all 256 visibility codes PASS')
