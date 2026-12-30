import numpy as np
from skin_reference import skin_mask, diffuse_lut, response, dual_response
idx=np.arange(256,dtype=np.uint8).reshape(16,16)
assert not skin_mask(idx,[(128,64,(0,1),'organic')]).any()
for a in range(78):
    for b in range(78):
        for stage,start,count,channel,slots in [('organic',128,64,0,range(6)),('cast',160,32,1,range(55,58))]:
            m=skin_mask(idx,[(start,count,(a,b),stage)],complete=True).reshape(256,2)
            want=np.zeros((256,2),dtype=np.uint8)
            if a in slots and b in slots:want[start:start+count,channel]=255
            assert np.array_equal(m,want)
for start in range(256):
    for count in (1,256-start):
        m=skin_mask(idx,[(128,64,(0,1),'organic'),(start,count,(55,56),None)],complete=True).reshape(256,2)
        want=np.zeros((256,2),dtype=np.uint8);want[128:192,0]=255;want[start:start+count]=0
        assert np.array_equal(m,want)
for start,count in ((-1,1),(256,1),(0,0),(255,2)):
    try:skin_mask(idx,[(start,count,(),None)],complete=True)
    except ValueError:pass
    else:raise AssertionError('invalid range accepted')
t=diffuse_lut(); x=np.linspace(-1,1,t.shape[1]);assert t.shape==(16,128,3)
assert np.isfinite(t).all() and (t>=0).all() and (t<=1).all()
assert np.allclose(t[0],np.maximum(x,0)[:,None])
assert np.allclose(t[:,-1,:],1) and np.allclose(t[:,0,:],0)
assert np.min(np.diff(t,axis=1))>=-1e-6
assert t[-1,63,0]>t[-1,63,1]>t[-1,63,2]>0
n=0
for i,l in enumerate(x):
    for j in range(t.shape[0]):
        a=t[j,i];pair=(a,a)
        for v in (0,.5,1):
            base=max(l,0)
            assert np.allclose(response(l,v,a,0,1,1),base)
            assert np.allclose(response(l,v,a,1,0,1),base)
            organic=dual_response(l,v,pair,(1,0),1,.15,1,.3)
            cast=dual_response(l,v,pair,(0,1),1,.15,1,.3)
            assert np.allclose(organic,response(l,v,a,1,1,.15))
            assert np.allclose(cast,cast[0])
            assert np.allclose(dual_response(l,v,pair,(0,0),1,.15,1,.3),base)
            assert np.allclose(dual_response(l,v,pair,(.25,.5),1,.15,1,.3),.25*base+.25*organic+.5*cast)
            assert np.allclose(dual_response(l,v,pair,(1,1),1,.15,1,.3),.5*(organic+cast))
            assert np.allclose(dual_response(l,v,pair,(.5,.5),0,.15,0,.3),base)
            assert (organic>=0).all() and (organic<=1).all() and (cast>=0).all() and (cast<=1).all();n+=1
print('12168 bank pairs, 512 overlap cases, 4 invalid ranges;',n,'dual-response samples and LUT invariants PASS')
