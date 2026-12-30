"""Static reference, not an Xbox GPU emulator. RGB only for selective blur."""
from math import trunc
from dataclasses import dataclass


def resolve_control(flags, msaa_enum):
    """Common resolve helper 82403d10, supported source/sample flag subset."""
    if msaa_enum not in (0,1,2):
        raise ValueError('expected 1x/2x/4x enum')
    if flags & 0x70 == 0:
        flags |= (0x10,0x50,0x70)[msaa_enum]
    command = 3 if flags & 0x2000 else (0 if flags & 7 == 4 else 1)
    return ((flags & 0x377)-0x10) | (command << 20)


def decode_control(word):
    return dict(source=word&7, sample=(word>>4)&7,
                clear_colour=bool(word&0x100),clear_depth=bool(word&0x200),
                command=(word>>20)&3)


def triangle(p):
    f=p-trunc(p)
    if f>=.5: f=1-f
    return 2*f-.5


def swing_xy(x,y,width,height,phase,cols=16,rows=12,amplitude=.6,period=128.):
    if min(width,height,cols,rows,period)<=0:
        raise ValueError('positive grid parameters required')
    u=x+triangle((2*x+y+phase*period)/period)*amplitude*width/cols
    v=y+triangle((2*y+x+phase*period)/period)*amplitude*height/rows
    return max(0,min(width,u)),max(0,min(height,v))


def swing_mesh(width,height,phase,cols=16,rows=12,amplitude=.6,period=128.):
    """Regular position, displaced sampling UV; original half-texel offset."""
    return [(x,y,(u+.5)/width,(v+.5)/height)
            for j in range(rows+1) for i in range(cols+1)
            for x,y in [(i*width/cols,j*height/rows)]
            for u,v in [swing_xy(x,y,width,height,phase,cols,rows,amplitude,period)]]


@dataclass(frozen=True)
class GlareRuntime:
    count1: int
    strength1: float
    spacing1: float
    count2: int
    strength2: float
    spacing2: float
    direction_count: int
    direction_pointer: int

    @classmethod
    def from_runtime_bytes(cls, raw):
        """Big-endian live 32-byte object; NOT an on-disk YNR parser."""
        import struct
        return cls(*struct.unpack('>iffiffiI',raw))


def selective_rgb(extracted_rgb, extracted_alpha, opacity, history_valid, path,
                  sample=lambda c:c, store=lambda c:c):
    """Pass model for one RGB pixel. Inputs are AFTER extraction/first resolve.
    Alpha of extracted texture is supplied explicitly. sample/store callbacks
    can model sampling or format conversion; by default these are identity.
    Not a complete image simulation; no claim of Xenos raster equivalence.
    Returns intermediate RGB and final additive contribution (not scene).
    """
    if path not in ('alpha','stencil'): raise ValueError(path)
    if not 0<=opacity<=1: raise ValueError('bounded opacity only')
    q=trunc(255*(1-opacity))/255
    s=sample(extracted_rgb)
    factor=extracted_alpha*q if history_valid else 1.
    b=store(tuple(v*factor for v in s))
    t1=store(b)
    destination=b if path=='alpha' else (0.,0.,0.)
    c=store(tuple(a-z for a,z in zip(sample(t1),destination)))
    t2=store(c)
    return dict(B=b,T1=t1,subtraction_destination=destination,T2=t2,
                additive_contribution=sample(t2) if history_valid else (0.,0.,0.))