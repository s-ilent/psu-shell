"""Bounded mathematical reference for the recovered PSU console effects.
Not a GPU emulator. No assumptions about visibility texture channel routing.
"""
from dataclasses import dataclass
from math import trunc
import struct

def clamp(x,lo=0.,hi=1.): return max(lo,min(hi,x))

def visibility_reduce_ideal(samples):
    """64 modulated samples, ONE/ONE ADD, bounded UNORM idealization.
    Input represents sampled mask values, NOT necessarily 64 original depth texels.
    """
    samples=tuple(samples)
    if len(samples)!=64 or any(not 0<=s<=1 for s in samples): raise ValueError('64 bounded samples required')
    return clamp(sum(samples)*4/255)

def reduction_quads(width,height):
    if min(width,height)<=0: raise ValueError('dimensions')
    return [((0,0,1,1),((x+.5)/width,(y+.5)/height,(x+1.5)/width,(y+1.5)/height),0x04040404) for y in range(8) for x in range(8)]

def flare_position(light_xy,screen_size,position):
    return tuple(p+position*(s*.5-p) for p,s in zip(light_xy,screen_size))

def rgba8(c):
    return tuple(max(0,min(255,trunc(x*255))) for x in c)

@dataclass(frozen=True)
class FogLayer:
    extent: float
    vertical_offset: float
    inner_rgba: tuple
    outer_rgba: tuple
    min_weight: float
    angle_threshold: float
    @classmethod
    def from_bytes(cls,b):
        if len(b)!=48: raise ValueError('48-byte runtime record required')
        v=struct.unpack('>12f',b)
        return cls(v[0],v[1],v[2:6],v[6:10],v[10],v[11])
    def weight(self,absolute_dot):
        t=self.angle_threshold
        d=0. if t>=1 else clamp((abs(absolute_dot)-t)/(1-t))
        return d+(1-d)*self.min_weight
    def colours(self,absolute_dot):
        w=self.weight(absolute_dot)
        return tuple(rgba8((*c[:3],c[3]*w)) for c in (self.inner_rgba,self.outer_rgba))
    def strip(self,base,dir_xz,ratio,span,sign):
        """Inputs are already camera-derived; span is f1 of 821A02D8.
        Reproduce six vertices, not the unverified upstream camera helper chain.
        """
        if self.extent<=0: return []
        x,y,z=base; dx,dz=dir_xz
        extent=max(self.extent,ratio)
        sx=-100*extent*dz*span; sz=100*extent*dx*span
        inner_y=y+ratio*sign
        outer_y=inner_y-self.vertical_offset*sign
        centers=[(x-ratio*span*dx,inner_y,z-ratio*span*dz),(x+ratio*dx,inner_y,z+ratio*dz),(x+extent*dx,outer_y,z+extent*dz)]
        return [(cx+side*sx,cy,cz-side*sz,0 if i<2 else 1) for i,(cx,cy,cz) in enumerate(centers) for side in (-1,1)]

def volume_groups_enabled(flags): return flags&3==0

def volume_post_reset(flags,group28_count): return volume_groups_enabled(flags) and bool(group28_count)