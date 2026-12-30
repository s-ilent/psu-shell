"""CPU reference tests for pyramid kernels and normalized-size level selection.
Not shader compilation or GPU equivalence testing."""
import math

def down(a,peak):
    return [(1-peak)*sum(c)/4+peak*max(c) for c in zip(*a)]
def extract(c,t,k):
    l=sum(x*y for x,y in zip(c,(.2126,.7152,.0722)))
    k=max(k,1e-5); s=min(2*k,max(0,l-t+k)); w=min(1,max(l-t,s*s/(4*k))/max(l,1e-5))
    return [x*w for x in c]
def tent(a):
    return sum(a[y*3+x]*(2-abs(x-1))*(2-abs(y-1)) for y in range(3) for x in range(3))/16
n=0
for p in (0,.25,.5,1):
 for c in (0,.125,.5,1,2):
  assert all(abs(x-c)<1e-8 for x in down([(c,)*3]*4,p));n+=1
  assert abs(tent([c]*9)-c)<1e-8;n+=1
 assert abs(down([(1,0,0)]+[(0,0,0)]*3,p)[0]-(.25+.75*p))<1e-8;n+=1
for i in range(101):
 x=i/100; v=extract((x,x,x),.7,.15)[0]
 assert 0<=v<=x;n+=1
 if i:assert v>=last-1e-8;n+=1
 last=v
# Five relative-resolution stages; no fixed pixel-width kernel.
for w,h in ((1280,720),(1920,1080),(3840,2160),(7680,4320)):
 levels=[((w+(1<<i)-1)//(1<<i),(h+(1<<i)-1)//(1<<i)) for i in range(1,6)]
 for i,(a,b) in enumerate(levels,1):
  assert abs(a/w-2**-i)<1/w+1e-9 and abs(b/h-2**-i)<1/h+1e-9;n+=1
print(f'{n} bloom CPU reference checks PASS')
