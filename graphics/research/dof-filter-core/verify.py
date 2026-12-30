"""CPU-equation checks, including actual generated C float constants and FP16 storage."""
import json,re
from pathlib import Path
import numpy as np
from scipy.ndimage import correlate, correlate1d
from gen_weights import P
root=Path(__file__).parent
src=(root/'dof_weights.h').read_text()
def weights(name):
    s=src.split('dof_'+name+'[9][4] = {',1)[1].split('};',1)[0]
    a=np.array([float(x) for x in re.findall(r'([-+\d.e]+)f',s)],np.float32).reshape(9,4)
    return a[np.abs(np.arange(-8,9))]
def disk_kernel(n):
    h,v=weights('h'+str(n)),weights('v'+str(n))
    return h@v.T
def response(n, a, fp16=False):
    h,v=weights('h'+str(n)),weights('v'+str(n)); out=np.zeros_like(a,dtype=np.float32)
    for k in range(2*n):
        tmp=correlate1d(a,h[:,k],axis=1,mode='nearest')
        if fp16: tmp=tmp.astype(np.float16).astype(np.float32)
        out+=correlate1d(tmp,v[:,k],axis=0,mode='nearest')
    return out
def normalize(a):
    q=np.clip((a[...,3]-.15)/.35,0,1); conf=q*q*(3-2*q)
    rgb=np.maximum(0,a[...,:3]/np.maximum(a[...,3:],.15))
    return np.dstack([rgb*conf[...,None],conf])
def alpha(depth,profile):
    t,m,c=(.993,1/.007,1) if profile==1 else (.99,100,.85)
    return np.clip((depth-t)*m,0,c)**3
rng=np.random.default_rng(2026)
x=np.arange(-8,9)/7;r=np.hypot(x[:,None],x[None,:]);target=np.clip((1.07-r)/.14,0,1);target/=target.sum()
report={}
for n in (1,2):
    k=disk_kernel(n); assert abs(k.sum()-1)<1e-6; assert np.max(abs(k-k.T))<1e-8
    max_error=max_half=0
    for _ in range(24):
        a=rng.uniform(0,4,(32,38,4)).astype(np.float32)
        direct=correlate(a,k.T[:,:,None],mode='nearest')
        full=response(n,a); half=response(n,a,True)
        max_error=max(max_error,float(np.max(abs(direct-full)))); max_half=max(max_half,float(np.max(abs(direct-half))))
    assert max_error<1e-5 and max_half<.005
    # Constant HDR background stays constant under normalization (no upper clamp).
    rgb=np.array([4,1.5,.25],np.float32); a=np.zeros((40,40,4),np.float32)
    a[:,:20,:3]=rgb; a[:,:20,3]=1
    filtered=normalize(response(n,a)); m=filtered[...,3]>.001
    ratio=filtered[...,:3][m]/filtered[...,3:][m]; assert np.max(abs(ratio-rgb))<2e-5
    assert np.all(filtered[:,30:]==0)
    # A bright foreground never enters the weighted buffer, regardless of intensity.
    depth=np.ones((40,40),np.float32);depth[:,20:]=.98
    mask=np.clip((depth-.99)*100,0,.85); scene=np.ones((40,40,3),np.float32);scene[:,20:]=200
    prepared=np.dstack([scene*mask[...,None],mask]); blurred=normalize(response(n,prepared))
    assert np.max(blurred[...,:3])<=1.00001
    assert np.all(alpha(depth,0)[:,20:]==0)
    report['disk'+str(n)]={'sum':float(k.sum()),'disk_rmse':float(np.sqrt(np.mean((k-target)**2))),'negative_mass':float(-np.minimum(k,0).sum()),'max_float32_error':max_error,'max_fp16_intermediate_error':max_half,'random_images':24,'hdr_constant_and_foreground_tests':'pass'}
for mode in (0,1):
    d=np.linspace(0,1,10001);a=alpha(d,mode); assert np.all(np.diff(a)>=0);assert a[0]==0 and abs(a[-1]-(.85**3 if mode==0 else 1))<1e-10
report['depth_cases']=20002
print(json.dumps(report,indent=2));(root/'validation.json').write_text(json.dumps(report,indent=2)+'\n')
