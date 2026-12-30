import numpy as np
from scipy.optimize import least_squares
# Fit sampled radial disk with softened edge, radius 7 samples, support [-8,8].
x=np.arange(-8,9)/7.; r2=x[:,None]**2+x[None,:]**2
r=np.sqrt(r2); target=np.clip((1.07-r)/.14,0,1); target/=target.sum()
# Optimize relative to max target. Penalize negative lobes and gain variance.
def make(p):
    out=np.zeros_like(r2)
    for a,b,c,d in p.reshape(-1,4): out+=np.exp(-a*r2)*(c*np.cos(b*r2)+d*np.sin(b*r2))
    return out
rng=np.random.default_rng(13)
for n in [1,2]:
    best=None
    for i in range(36):
        p=np.column_stack([rng.uniform(.1,4,n),rng.uniform(.5,5,n),rng.uniform(-1,1,n),rng.uniform(-1,1,n)]).ravel()
        def fun(p):
            z=make(p); return np.r_[((z-target/target.max())).ravel(), (np.minimum(z,0)*1.25).ravel(), (z.sum()-1/target.max())*.3]
        sol=least_squares(fun,p,bounds=(np.tile([.05,0,-10,-10],n),np.tile([12,15,10,10],n)),max_nfev=500)
        err=np.linalg.norm(fun(sol.x))
        if best is None or err<best[0]: best=(err,sol.x)
    p=best[1].reshape(-1,4); z=make(p); p[:,2:]/=z.sum(); z=make(p.ravel()); print(n,repr(p.tolist()),'rmse',np.sqrt(np.mean((z-target)**2)), 'negative mass',-np.minimum(z,0).sum(),'peak',z.max(),'center',z[8,8], 'sum',z.sum())
    np.savez(f'fit{n}.npz',p=p,kernel=z,target=target)
