"""CPU reference of the linear optical/GT7 SDR path, not shader execution."""
import math
import random


def clamp(x, lo, hi):
    return min(max(x, lo), hi)


def smooth(lo, hi, x):
    t = clamp((x-lo)/(hi-lo), 0, 1)
    return t*t*(3-2*t)


def mix(a, b, t):
    return tuple(x+(y-x)*t for x,y in zip(a,b))


def dot(a,b):
    return sum(x*y for x,y in zip(a,b))


def mat(c, rows):
    return tuple(dot(c,row) for row in rows)


REC709 = (.2126,.7152,.0722)
REC2020 = (.2627,.6780,.0593)
TO2020 = ((.62740390,.32928304,.04331306),(.06909729,.91954040,.01136231),(.01639144,.08801331,.89559525))
TO709 = ((1.66049100,-.58764114,-.07284986),(-.12455047,1.13289990,-.00834942),(-.01815076,-.10057890,1.11872966))


def decode(c,gamma):
    return tuple(max(x,0)**gamma for x in c)


def extract(code,gamma,threshold,knee):
    c=decode(code,gamma)
    t=max(threshold,0)**gamma
    k=max(.5*(max(threshold+knee,0)**gamma-max(threshold-knee,0)**gamma),1e-5)
    l=dot(c,REC709)
    s=clamp(l-t+k,0,2*k)
    a=clamp(max(l-t,s*s/(4*k))/max(l,1e-5),0,1)
    return tuple(x*a for x in c)


def gamut(c,weights):
    y=clamp(dot(c,weights),0,250)
    lo,hi=min(c),max(c)
    t=1
    if lo<0: t=min(t,y/max(y-lo,1e-6))
    if hi>250: t=min(t,(250-y)/max(hi-y,1e-6))
    return tuple(y+(x-y)*t for x in c)


def pq(n):
    v=clamp(n/10000,0,1)**.1593017578125
    return ((.8359375+18.8515625*v)/(1+18.6875*v))**78.84375


def invpq(p):
    v=clamp(p,0,1)**(1/78.84375)
    return 10000*(max(v-.8359375,0)/(18.8515625-18.6875*v))**(1/.1593017578125)


def ictcp(c):
    v=tuple(pq(x/4096) for x in mat(c,((1688,2146,262),(683,2951,462),(99,309,3688))))
    return ((v[0]+v[1])*.5,dot(v,(6610,-13613,7003))/4096,dot(v,(17933,-17390,-543))/4096)


def from_ictcp(c):
    v=tuple(invpq(x) for x in mat(c,((1,.00860904,.11102963),(1,-.00860904,-.11102963),(1,.56003134,-.32062717))))
    return mat(v,((3.43660669,-2.50645212,.06984543),(-.79132956,1.98360045,-.19227089),(-.02594990,-.09891371,1.12486361)))


def curve(x):
    knee,mid,k=111,53.8,185.333333333
    w=smooth(0,mid,x)
    toe=mid*(max(x,0)/mid)**1.28*(1-w)+x*w
    return toe if x<knee else knee+k*(1-math.exp(-max(x-knee,0)/k))


def gt7(rgb):
    c=tuple(x*250 for x in mat(tuple(max(x,0) for x in rgb),TO2020))
    skew=tuple(curve(x) for x in c)
    u,v=ictcp(c),ictcp(skew)
    fade=1-smooth(.98,1.16,u[0]/pq(250))
    mapped=mix(skew,from_ictcp((v[0],u[1]*fade,u[2]*fade)),.6)
    if max(rgb)==min(rgb): mapped=skew
    return tuple(x/250 for x in gamut(mat(gamut(mapped,REC2020),TO709),REC709))


def srgb(x):
    x=clamp(x,0,1)
    return 12.92*x if x<.0031308 else 1.055*x**(1/2.4)-.055


def composite(code,bloom,gamma,saturation,strength):
    c=tuple(x+strength*y for x,y in zip(decode(code,gamma),bloom))
    y=dot(c,REC709)
    graded=tuple(max(0,x) for x in mix((y,y,y),c,saturation))
    return tuple(srgb(x) for x in gt7(graded))


def main():
    # Neutral ramp: over-range linear energy must reach the shoulder rather
    # than saturating at the scene's original UNORM limit.
    neutral=[composite((1,1,1),(b,b,b),2.35,1,1)[0] for b in (0,.05,.1,.2,.4,1,2,4)]
    assert all(a<=b+1e-10 for a,b in zip(neutral,neutral[1:]))
    assert neutral[2]>neutral[0]+.01
    assert neutral[4]>neutral[2]+.01
    assert neutral[-1]>.999
    assert max(abs(x) for x in composite((0,0,0),(0,0,0),2.35,1,1))<1e-12
    rng=random.Random(0x505355)
    n=0
    for gamma in (1,1.8,2.35,3):
        for threshold in (0,.25,.7,1):
            for knee in (0,.1,.3,1):
                for _ in range(100):
                    code=tuple(rng.random() for _ in range(3))
                    a=extract(code,gamma,threshold,knee)
                    assert all(0<=x<=y+1e-12 for x,y in zip(a,decode(code,gamma)))
                    bloom=tuple(rng.random()*4 for _ in range(3))
                    for sat in (0,1,1.5):
                        out=composite(code,bloom,gamma,sat,.35)
                        assert all(math.isfinite(x) and -1e-10<=x<=1+1e-10 for x in out)
                        if sat==0: assert max(out)-min(out)<1e-6
                        n+=1
    # Decode-before-average is material for nonuniform samples. The authored
    # glow snapshot still uses the native average and is explicitly approximate.
    assert (0**2.35+1**2.35)*.5 > .5**2.35
    print(f"PASS {n} finite/gamut-bounded colour cases; neutral shoulder: " + ", ".join(f"{x:.6f}" for x in neutral))


if __name__ == '__main__':
    main()
