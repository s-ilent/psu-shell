"""Check normalized kernel and wider reconstruction on an impulse. CPU approximation, not GPU proof."""
import numpy as np
from scipy.ndimage import map_coordinates
from pathlib import Path
k=[(0,0,.125)]+[(x,y,.0625) for x,y in ((-2,0),(2,0),(0,-2),(0,2))]+[(x,y,.03125) for x in (-2,2) for y in (-2,2)]+[(x,y,.125) for x in (-1,1) for y in (-1,1)]
assert len(k)==13 and sum(w for _,_,w in k)==1 and sum(x*w for x,y,w in k)==0 and sum(y*w for x,y,w in k)==0

def sample(a,w,h,dx=0,dy=0):
 yy,xx=np.meshgrid((np.arange(h)+.5)*a.shape[0]/h-.5+dy,(np.arange(w)+.5)*a.shape[1]/w-.5+dx,indexing='ij')
 return map_coordinates(a,[yy,xx],order=1,mode='nearest',prefilter=False)
def pyramid(a,wide):
 levels=[]
 for i in range(5):
  h,w=(a.shape[0]+1)//2,(a.shape[1]+1)//2
  if i==0 or not wide:
   taps=np.stack([sample(a,w,h,x,y) for x in (-.5,.5) for y in (-.5,.5)])
   a=.75*taps.mean(0)+.25*taps.max(0)
  else: a=sum(sample(a,w,h,x,y)*v for x,y,v in k)
  levels.append(a)
 for a in levels[-2::-1]:
  h,w=a.shape;r=1.5 if wide else 1;weight=.8 if wide else .65
  coarse=sum(sample(levels[-1],w,h,x*r,y*r)*(2-abs(x))*(2-abs(y))/16 for x in (-1,0,1) for y in (-1,0,1))
  levels[-1]=(1-weight)*a+weight*coarse
 return sample(levels[-1],256,256)
a=np.ones((256,256));assert np.max(abs(pyramid(a,True)-1))<1e-10
b=np.zeros_like(a);b[124:132,124:132]=1
old,new=pyramid(b,False),pyramid(b,True)
y,x=np.indices(b.shape);r=np.hypot(x-127.5,y-127.5)
for name,v in [('old',old),('wide',new)]:
 assert v.min()>=0 and v.max()<=1
 print(name,'peak',round(v.max(),5),'RMS radius',round(np.sqrt((v*r*r).sum()/v.sum()),3),'outer mean',round(v[(r>24)&(r<64)].mean(),6))
assert (new*r*r).sum()/new.sum()>(old*r*r).sum()/old.sum()
print('Normalized wide bloom CPU reference PASS')
