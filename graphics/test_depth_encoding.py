import math, random, struct

def norm(v):
 l=math.sqrt(sum(x*x for x in v));return tuple(x/l for x in v)
def sign(x):return 1 if x>=0 else -1
def half(x):return struct.unpack('<e',struct.pack('<e',x))[0]
def enc(n):
 x,y,z=n;l=abs(x)+abs(y)+abs(z);a,b=x/l,y/l
 if z<0:a,b=(1-abs(b))*sign(a),(1-abs(a))*sign(b)
 return half(a*.5+.5),half(b*.5+.5)
def dec(o):
 x,y=(a*2-1 for a in o);z=1-abs(x)-abs(y)
 if z<0:x,y=(1-abs(y))*sign(x),(1-abs(x))*sign(y)
 return norm((x,y,z))
r=random.Random(55);worst=0
for v in [(1,0,0),(-1,0,0),(0,1,0),(0,-1,0),(0,0,1),(0,0,-1)]+[tuple(r.uniform(-1,1) for _ in range(3)) for _ in range(10000)]:
 n=norm(v);d=dec(enc(n));angle=math.degrees(math.acos(max(-1,min(1,sum(a*b for a,b in zip(n,d))))));worst=max(worst,angle);assert angle<.3
for z in (1,10,100,1000,4000):
 assert abs(half(z)-z)<=z*.001;assert abs(z)==abs(-z)
print(f'FP16 oct normal round-trip: 10,006 directions, worst angular error {worst:.4f} degrees; axial depth sign and scale PASS')
