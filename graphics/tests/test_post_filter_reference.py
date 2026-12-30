"""CPU model for exact linear-sampling identities. Not GPU or shader execution."""
from pathlib import Path
import math
import random
import re

ROOT = Path(__file__).resolve().parents[1]
rng = random.Random(0x505355)
def lerp(a,b,t):
    return a+(b-a)*t
def sample(a,x,y):
    h,w=len(a),len(a[0])
    i,j=math.floor(x),math.floor(y)
    tx,ty=x-i,y-j
    def at(x,y):
        return a[max(0,min(h-1,y))][max(0,min(w-1,x))]
    return lerp(lerp(at(i,j),at(i+1,j),tx),lerp(at(i,j+1),at(i+1,j+1),tx),ty)
def tent9(a,x,y):
    return sum(sample(a,x+i,y+j)*(2-abs(i))*(2-abs(j))
               for i in (-1,0,1) for j in (-1,0,1))/16
def pair(x):
    b=math.floor(x);t=x-b;w=.75-.5*t
    return b-1+(.5-.25*t)/w,b+1+.25*t/(1-w),w
def tent4(a,x,y):
    l,r,w=pair(x);t,b,v=pair(y)
    return (sample(a,l,t)*w*v+sample(a,r,t)*(1-w)*v+
            sample(a,l,b)*w*(1-v)+sample(a,r,b)*(1-w)*(1-v))
def box4(a,x,y):
    return sum(sample(a,x+i,y+j) for i in (-.5,.5) for j in (-.5,.5))*.25
src=(ROOT/"shaders/post/bloom.hlsl").read_text()
weights=[float(v) for v in re.findall(r"Read\(uv-d\*\d+\.0\)\)\*(\d+\.\d+);",src)]
centre=float(re.search(r"float3 c=Read\(uv\)\*(\d+\.\d+);\s*c\+=OpticalAxisSides",src).group(1))
assert len(weights)==8
refw=[math.exp(-i*i/22) for i in range(1,9)]
total=1+2*sum(refw)
assert abs(centre+6*sum(weights)-1)<1e-8
axes=((1,0),(.5,.866025404),(-.5,.866025404))
def streak(a,x,y,new):
    c=sample(a,x,y)
    side=0
    for ax,ay in axes:
        for k,w in enumerate(weights if new else refw,1):
            dx,dy=ax*k*2.8,ay*k*2.8
            side+=(sample(a,x+dx,y+dy)+sample(a,x-dx,y-dy))*w
    return c*centre+side if new else (3*c+side)/(3*total)
nt=nb=ns=0;et=eb=es=0
for w,h in ((1,1),(2,4),(8,6),(17,13),(32,20)):
    for pattern in range(4):
        a=[[1.0 if pattern==0 else (8.0 if x==w//2 and y==h//2 else 0.0) if pattern==1 else
            (1.0 if x>=w//2 else 0.0) if pattern==2 else rng.uniform(-2,8)
            for x in range(w)] for y in range(h)]
        # Arbitrary reconstruction phases, including clamped edges.
        for _ in range(200):
            x=rng.uniform(-.5,w-.5);y=rng.uniform(-.5,h-.5)
            et=max(et,abs(tent9(a,x,y)-tent4(a,x,y)));nt+=1
            es=max(es,abs(streak(a,x,y,False)-streak(a,x,y,True)));ns+=1
        # Exact 2:1 reduction only: destination centres land at .5+2*i.
        if w%2==0 and h%2==0:
            for y in range(h//2):
                for x in range(w//2):
                    eb=max(eb,abs(box4(a,2*x+.5,2*y+.5)-sample(a,2*x+.5,2*y+.5)));nb+=1
assert et<1e-12 and eb<1e-12 and es<1e-8
print(f"PASS {nt} tent phases max error {et:.3g}; {nb} exact reductions {eb:.3g}; {ns} streak samples {es:.3g}")
