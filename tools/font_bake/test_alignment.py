"""Synthetic checks for native decode, common affine fitting and exceptional placement."""
import numpy as np
from calibrate_alignment import decode, ink_box, predict, robust_fit, placement
a=decode(bytes([0x1b])*64,4)
assert a.shape==(16,16) and list(a[0])==[0,1,2,3,0,1,2,3]+[0]*8
assert np.array_equal(ink_box(a),[2,0,8,16])
assert ink_box(np.zeros((16,16))) is None
boxes=np.array([[.1,-.2,.8,.7],[.2,0,.9,.9],[-.1,-.1,.7,.8],[0,0,.5,.6]])
params=(15.6,.2,13.83)
native=np.array([predict(b,*params) for b in boxes])
assert np.allclose(robust_fit(boxes,native),params,atol=1e-8)
box=np.array([0.,0.,900.,800.]);ref=np.array([0.,1.,8.,14.])
sx,sy,dx,dy=placement(0x25,9,1000,1000,box,ref,*params)
assert sx<sy and np.isclose(sx*900,8) and dx==0
assert placement(0x2044,4,1000,1000,box,ref,*params)==(params[0]/1000,params[0]/1000,params[1],params[2])
assert placement(0x41,4,1000,1000,box,ref,*params)==(params[0]/1000,params[0]/1000,params[1],params[2])
print('native decode, robust affine recovery, narrow exceptions and overhang preservation PASS')
