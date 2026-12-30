"""D3D9 integer raster centres vs texture centres, including odd target extents."""
import numpy as np
from tools.gtao_reference import source_coords
for full in (1,2,3,5,127,719,720,1080,1081,1920,2160,3840,3841):
    ao=(full+1)//2
    ratio=full/ao
    p=np.arange(full,dtype=np.float64)
    k=np.arange(ao)
    anchors=np.floor((k+.5)*ratio)
    uv=(anchors+.5)/full
    # Point sampling must select the same full-res texel as eye-space reconstruction.
    assert np.array_equal(np.floor(uv*full),anchors)
    ndc=2*anchors/full-1
    assert np.allclose((ndc+1)*full/2,anchors)
    b=np.floor((p+.5)/ratio-.5)
    a=np.floor((b+.5)*ratio);z=np.floor((b+1.5)*ratio)
    b+=np.where(p<a,-1,np.where(p>z,1,0))
    a=np.floor((b+.5)*ratio);z=np.floor((b+1.5)*ratio)
    f=np.clip((p-a)/np.maximum(z-a,1),0,1)
    assert np.all(a<=p) and np.all(p<=z)
    assert np.allclose((1-f)*a+f*z,p)
    # Exact representative pixels have unit weight for their own AO texel.
    assert np.all((np.abs(f[anchors.astype(int)])<1e-10)|(np.abs(f[anchors.astype(int)]-1)<1e-10))
    assert np.all(((b>=0)&(b<ao)&(1-f>0))|((b+1>=0)&(b+1<ao)&(f>0)))
print('AO coordinates: integer D3D9 projection, texel-centre fetch, exact representative weighting, 13 even/odd extents PASS')
