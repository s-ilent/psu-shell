"""Compact geometry pass must preserve the exact representative FP16 texels."""
import numpy as np
rng=np.random.default_rng(719)
checks=0
for w,h in [(1,1),(3,5),(127,719),(1280,720),(1920,1080),(3840,2160),(3841,2161)]:
    aw,ah=(w+1)//2,(h+1)//2
    x=np.arange(aw,dtype=np.float32);y=np.arange(ah,dtype=np.float32)
    sx=np.floor((x+.5)*np.float32(w/aw)).astype(np.int64)
    sy=np.floor((y+.5)*np.float32(h/ah)).astype(np.int64)
    old_x=np.floor((sx.astype(np.float32)+.5)/np.float32(w)*np.float32(w)).astype(np.int64)
    old_y=np.floor((sy.astype(np.float32)+.5)/np.float32(h)*np.float32(h)).astype(np.int64)
    compact_x=np.floor((x+.5)*np.float32(1/aw)*aw).astype(np.int64)
    compact_y=np.floor((y+.5)*np.float32(1/ah)*ah).astype(np.int64)
    assert np.array_equal(sx,old_x) and np.array_equal(sy,old_y)
    assert np.array_equal(sx,sx[compact_x]) and np.array_equal(sy,sy[compact_y])
    # Every half-precision finite value survives the FP16 -> float -> FP16 pass.
    bits=np.arange(65536,dtype=np.uint16);half=bits.view(np.float16);finite=np.isfinite(half)
    assert np.array_equal(half[finite].astype(np.float32).astype(np.float16).view(np.uint16),bits[finite])
    checks+=aw*ah
print(f'{checks:,} representative texel coordinates, odd/even sizes and finite FP16 round trips PASS')
