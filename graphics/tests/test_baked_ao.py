#!/usr/bin/env python3
"""Differential CPU oracle for baked scene equations against immutable assembly.
Not an HLSL compiler or GPU test. The simulator executes all original pixel
and vertex instructions; proposed equations are independently expressed here.
"""
import argparse
import sys
import zipfile
from pathlib import Path
import numpy as np
sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'tools'))
from generate_native_shaders import parse, reg

N=4096
rng=np.random.default_rng(867)
lanes='xyzw'
variants=['SceneC1T0','SceneC2T0','SceneC1T1','SceneC2T1','SceneC1T2','SceneC1T2_Desert','SceneC2T2','SceneT1','SceneUserMatCallback','SceneUserMatCallback_Desert','SceneC2T1Add']

def sample(slot,uv,shadow):
    if slot==3:return np.repeat(shadow[:,None],4,axis=1)
    u,v=uv[:,0],uv[:,1]
    return np.stack([(np.sin(u*(i+1)*1.7+v*2.3+slot*.7)+1)*.5 for i in range(4)],axis=1)

def execute(program, inputs, constants, shadow):
    pixel,defs,_,_,inst,outputs,temps,_,_=program
    R={**constants,**inputs,**{c:np.broadcast_to(np.array(v,dtype=np.float32),(N,4)) for c,v in defs.items()}}
    R.update({k:np.zeros((N,4)) for k in [*outputs,*temps]})
    def src(s):
        neg,n,sw=reg(s);sw=sw*4 if len(sw)==1 else sw
        a=R[n][:,[lanes.index(i) for i in sw]]
        return -a if neg else a
    for op,args in inst:
        _,d,m=reg(args[0]);a=src(args[1]);b=src(args[2]) if len(args)>2 and not args[2].startswith('s') else None
        c=src(args[3]) if len(args)>3 else None
        if op=='mov':v=a
        elif op=='add':v=a+b
        elif op=='mul':v=a*b
        elif op=='mad':v=a*b+c
        elif op=='dp4':v=np.repeat(np.sum(a*b,axis=1)[:,None],4,axis=1)
        elif op=='cmp':v=np.where(a>=0,b,c)
        elif op=='lrp':v=a*b+(1-a)*c
        elif op in ('texld','texldp'):v=sample(int(args[2][1:]),a if op=='texld' else a/a[:,3:4],shadow)
        else:raise AssertionError(op)
        idx=[lanes.index(i) for i in m];R[d][:,idx]=v[:,idx]
    return {k:np.clip(R[k],0,1) if not pixel and k.startswith('oD') else R[k] for k in outputs}

def vertex_model(name,ins,C):
    p=ins['v0']; rows=lambda start:np.stack([np.sum(p*C['c'+str(i)],axis=1) for i in range(start,start+4)],axis=1)
    r,s=rows(0),rows(4)
    d=np.zeros((N,4));colour=ins.get('v1',d)
    o={'oPos':rows(12)}
    t=0 if name.endswith('T0') else 2 if ('T2' in name or 'Callback' in name) else 1
    if name in ('SceneC1T2','SceneUserMatCallback'):colour=colour*C['c28'];d=C['c29']
    elif name=='SceneC1T2_Desert':d=C['c29']
    elif name in ('SceneC2T0','SceneC2T2'):d=ins['v2']
    elif name=='SceneT1':colour=C['c29']
    o['oD0']=np.clip(colour,0,1);o['oD1']=np.clip(d,0,1)
    if t==0:o.update(oT0=r,oT1=s)
    else:
        u=ins['v1' if name=='SceneT1' else 'v3' if name=='SceneC2T2' else 'v2']
        o['oT0']=np.column_stack((u[:,:2]+C['c33'][:,:2],np.zeros((N,2))))
        if t==1:o.update(oT1=r,oT2=s)
        else:
            u=ins['v4' if name=='SceneC2T2' else 'v3'];o['oT1']=np.column_stack((u[:,:2]+C['c33'][:,2:4],np.zeros((N,2))))
            o.update(oT2=r,oT3=s)
    return o

def pixel_model(name,ins,shadow,vis):
    c=ins['v0'];t=0 if name.endswith('T0') else 2 if ('T2' in name or 'Callback' in name) else 1
    r=ins['t'+str(t)];s=ins['t'+str(t+1)]
    add=np.zeros((N,3));base=c.copy()
    if name=='SceneC2T0':base=c*ins['v1']
    if t==1:base=c*sample(0,ins['t0'],shadow)
    if t==2:
        a=sample(0,ins['t0'],shadow);b=sample(1,ins['t1'],shadow);uv1=sample(0,ins['t1'],shadow)
        if name=='SceneC1T2':base=np.column_stack((a[:,:3]*ins['v1'][:,3:4]*(1-b[:,3:4])*c[:,:3],c[:,3]))
        elif name=='SceneUserMatCallback':base=np.column_stack((a[:,:3]*c[:,:3]*uv1[:,3:4],c[:,3]*uv1[:,3]))
        elif name=='SceneUserMatCallback_Desert':base=np.column_stack((a[:,:3]*c[:,:3],c[:,3]*uv1[:,3]));add=b[:,:3]
        else:base=np.column_stack((a[:,:3]*(1-b[:,3:4])+b[:,:3]*b[:,3:4],a[:,3]))*c
    delta=shadow*r[:,3]-r[:,2];pen=np.where(delta<0 if name=='SceneC2T1' else delta<=0,(np.maximum(delta,np.float32(-1.6))*np.float32(.666665971)+1)*np.float32(.0799999982),0)
    multiplier=np.where(r[:,2]-np.float32(.850000024)*r[:,3]>=0,1-4*pen,1)
    return np.column_stack(((base[:,:3]*(1-.65*(1-vis))+add)*multiplier[:,None],base[:,3])),base,add,multiplier

def main():
    ap=argparse.ArgumentParser();ap.add_argument('--archive',type=Path,required=True);a=ap.parse_args()
    with zipfile.ZipFile(a.archive) as z:
        for name in variants:
            pv=parse(z.read(name+'_vso vso.msasm').decode('cp1252'));pp=parse(z.read(name+'_pso pso.msasm').decode('cp1252'))
            ins={k:rng.uniform(-.5,1.5,(N,4)) for k in pv[2]};C={f'c{i}':rng.uniform(-1,1,(N,4)) for i in range(34)}
            ref=execute(pv,ins,C,np.zeros(N));new=vertex_model(name,ins,C)
            for k,v in ref.items():np.testing.assert_allclose(v,new[k],atol=1e-12,rtol=1e-12,err_msg=name+' '+k)
            ins={k:rng.uniform(0,1,(N,4)) for k in pp[2]};t=0 if name.endswith('T0') else 2 if ('T2' in name or 'Callback' in name) else 1
            r=ins['t'+str(t)];r[:,3]=1;r[:,2]=rng.uniform(.5,3,N);shadow=rng.uniform(0,1,N)
            # Include exact shadow equality, fade equality, and both clamp sides.
            r[:4,2]=[1,.850000024,2.6,2.5];r[:4,2]=np.float32(r[:4,2]);shadow[:4]=[1,np.float32(.850000024),0,0]
            expected=execute(pp,ins,{},shadow)['oC0'];full,base,add,multiplier=pixel_model(name,ins,shadow,1)
            np.testing.assert_allclose(expected,full,atol=2e-7,rtol=2e-7,err_msg=name)
            for vis in [0,.25,.5,.75,1]:
                actual,_,_,_=pixel_model(name,ins,shadow,vis)
                np.testing.assert_allclose(actual[:,3],full[:,3],atol=0,rtol=0)
                np.testing.assert_allclose(full[:,:3]-actual[:,:3],base[:,:3]*.65*(1-vis)*multiplier[:,None],atol=2e-7,rtol=2e-7)
            print(name,'PASS')
    print(f'{len(variants)*N} vertex and {len(variants)*N} pixel assembly differential cases; {len(variants)*N*5} visibility cases PASS')
if __name__=='__main__':main()
