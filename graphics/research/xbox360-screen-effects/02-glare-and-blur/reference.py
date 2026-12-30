"""Portable mathematical reference; no GPU/texture-format assumptions hidden.
Offsets below are translations in native quad-coordinate units (half-res for glare).
Positive translations move the rendered image right/down, not sampling offsets.
"""
from dataclasses import dataclass
from struct import pack, unpack
from math import isfinite

def f32(x): return unpack('>f', pack('>f', x))[0]

def quantized_alpha(x):
    if not isfinite(x) or not 0 <= x <= 1: raise ValueError('unsupported authored alpha')
    return int(f32(f32(x)*255))/255

@dataclass(frozen=True)
class Glare:
    count1:int=2
    strength1:float=.5
    spacing1:float=f32(2.2)
    count2:int=2
    strength2:float=f32(.2)
    spacing2:float=f32(1.2)


def taps(count, strength, spacing, directions, quality):
    if not (0 <= count <= 4096 and 0 <= quality <= 1 and 0 <= strength <= 1 and isfinite(spacing)):
        raise ValueError('unsupported parameters')
    n=int(f32(f32(count)*f32(quality)))
    out=[(0.,0.,1.)]
    for i in range(1,n):
        a=int(f32(f32(f32(f32(n-i)*f32(strength))*255)/f32(n)))/255
        d=f32(f32(i)*f32(spacing))
        for x,y in directions:
            if not isfinite(x) or not isfinite(y): raise ValueError('nonfinite direction')
            if abs(x)>1e-5 or abs(y)>1e-5:
                out.append((f32(f32(x)*d),f32(f32(y)*d),a))
    return out


def glare_taps(p, directions, quality):
    if not 0 <= quality <= 1: raise ValueError("unsupported quality")
    if quality <= 1e-5: return ([],[])
    return (taps(p.count1,p.strength1,p.spacing1,directions,quality),
            taps(p.count2,p.strength2,p.spacing2,[(-1,-1),(1,-1),(-1,1),(1,1)],quality))


def history_rgb(current, history, opacity, reset=False):
    """Mode 1 only; RGBA history, RGB current; normal SRC_ALPHA/INV_SRC_ALPHA.
    Returned RGB is the value before target conversion; store full actual resolved RGBA on GPU.
    """
    if reset: return tuple(current)
    w=quantized_alpha(opacity)*history[3]
    return tuple(c*(1-w)+h*w for c,h in zip(current,history[:3]))


def glare_composite_rgb(scene, b, c):
    """Final two slot-1 shader draws (white vertex colour), additive source alpha.
    b and c are resolved RGBA, including any target quantization or saturation.
    """
    return tuple(s+x*b[3]+y*c[3] for s,x,y in zip(scene,b[:3],c[:3]))


def bezier(points,t):
    u=1-t
    return tuple(u**3*a+3*t*u*u*b+3*t*t*u*c+t**3*d for a,b,c,d in zip(*points))

if __name__=='__main__':
    # Example directions are illustrative, not recovered default direction records.
    for q in (.33,.66,1): print(q,glare_taps(Glare(),[(1,0),(-1,0)],q))