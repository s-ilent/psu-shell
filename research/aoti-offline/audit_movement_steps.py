"""B-R movement/turning/spawn cadence: pinned PE evidence and discrete models."""
import hashlib
import random
import re
import struct
import subprocess
import sys
import tempfile
from pathlib import Path
from zipfile import ZipFile

SHA = '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'


def verify(data, off):
    asm = subprocess.check_output(['objdump','-d','-Mintel','--no-show-raw-insn',str(off)], text=True)
    rows = [(int(m[1],16),m[2]) for line in asm.splitlines() if (m:=re.match(r'^\s*([0-9a-f]+):\s+(.+)$',line))]
    ins = dict(rows)
    for target,sites in ((0x525df0,[0x51dd6b,0x51e06d,0x51e388]),(0x532ad0,[0x52d2b5,0x52d9da]),(0x532aa0,[0x533368]),(0x4602d0,[0x45fe6a,0x460023])):
        assert [a for a,s in rows if re.fullmatch(r'(?:call|jmp)\s+0x%x'%target,s)] == sites
        assert not data.count(struct.pack('<I',target))
    def read(va,n):
        p=va-0x401000+0x400
        return data[p:p+n]
    for va,raw in ((0x525df0,'8b822c020000'),(0x525e89,'d90534389a00'),(0x525e8f,'e8b8552c00'),(0x5260eb,'e890392500'),(0x532b17,'e830892b00'),(0x532b40,'668bc5662b86'),(0x532b74,'898ec8060000'),(0x51af8c,'668b86220200'),(0x51af9a,'668986220200'),(0x45fe3d,'2503000080'),(0x45fe55,'e8f2b53800'),(0x45fe6a,'e861040000'),(0x45ffff,'81e203000080'),(0x460014,'e833b43800'),(0x460023,'e8a8020000'),(0x45fdd5,'d83d2c389a00'),(0x45fe8e,'d83d2c389a00')):
        assert read(va,len(raw)//2)==bytes.fromhex(raw)
    def f32(va):
        return struct.unpack_from('<f',data,va-0x853000+0x451c00)[0]
    assert [f32(a) for a in (0x909994,0x9099b4,0x90998c,0x909ca0,0x909a5c,0x909ee4)] == [1.0,0.25,0.0,120.0,20.0,3840.0]
    assert [f32(a) for a in (0x909ec0,0x90a044)] == [3.3333332538604736,6.666666507720947]
    assert struct.unpack_from('<ii',data,0x9aa5e4-0x92f000+0x52da00)==(2048,256)
    assert ins[0x51af93]=='cmp    ax,0x7fff' and ins[0x51af97]=='jae    0x51afa1'
    assert len([a for a,s in rows if '+0x222]' in s])==74
    assert [a for a,s in rows if '0x9aa5e4' in s or '0x9aa5e8' in s]==[0x532b26,0x532b2c]
    assert ins[0x779a84]=='fld    DWORD PTR [eax]' and ins[0x779a96]=='fadd   DWORD PTR [ecx+0x8]'
    print('Eight direct call edges, 17 instruction receipts, constants, saturating state age and 74 offset references PASS')


def angle_step(angle, target, velocity, acceleration=256, limit=2048):
    # Native 16-bit signed difference; zero takes the subtract branch.
    negative = ((target-angle)&0xffff)>=0x8000
    velocity = min(velocity+acceleration,limit) if negative else max(velocity-acceleration,-limit)
    return (angle+velocity)&0xffffffff,velocity


def model():
    # Displacement in integer numerator units over 2*N. A legacy sample
    # has weight 2; two high-rate half samples hold the same envelope index.
    position=0
    for n,amplitude in ((15,2),(60,3)):
        for age in range(n+2):
            for component in range(-128,129):
                expected=2*max(n-age,0)*amplitude*component
                halves=sum(max(n-(a//2),0)*amplitude*component for a in (2*age,2*age+1))
                assert halves==expected
                position+=1
        # Continuous endpoint samples at 120 differ from legacy rectangle sum.
        assert sum(max(2*n-a,0) for a in range(2*n))*amplitude != 4*sum(n-a for a in range(n))*amplitude
    # Scheduler contract: exactly two qualifying visits per old visit, same
    # target; one full native recurrence and one hold, not fractional forces.
    rng=random.Random(0x532ad0)
    angular=0
    for _ in range(200000):
        a=rng.getrandbits(32);t=rng.randrange(65536);v=rng.randrange(-2048,2049)
        old=angle_step(a,t,v)
        hi=(a,v)
        for phase in (0,1):
            if phase==0: hi=angle_step(hi[0],t,hi[1])
        assert hi==old
        angular+=1
    assert angle_step(0,0,0)==(0xffffff00,-256)
    assert angle_step(0,0x8000,0)==(256,256)
    # Saturated age parity would never execute another even-age recurrence.
    assert all(min(0x7fff+i,0x7fff)&1 for i in range(256))
    # Spawn attempts are indivisible. A doubled remaining count and modulus
    # eight preserve endpoint phase on corresponding visits at fixed rate.
    spawn=0
    for duration in range(1,513):
        for left in range(duration):
            for gated in (False,True):
                old=3 if left%4==0 and (not gated or (duration-left)*6<duration) else 0
                new=3 if (2*left)%8==0 and (not gated or (2*duration-2*left)*6<2*duration) else 0
                assert old==new
                assert (2*left+1)%8!=0
                spawn+=1
    # Native float coefficients are slightly below 10/3 and 20/3.
    short,long=3.3333332538604736,6.666666507720947
    assert (int(60*short+0.5),int(120*short+0.5))==(200,400)
    assert (int(60*long),int(120*long))==(399,799)
    assert 799!=2*399
    assert next(i for i in range(1,9) if (399-i)%4==0)==3
    assert next(i for i in range(1,17) if (799-i)%8==0)==7
    print(f'{position} displacement numerator pairs, {angular} angular recurrence pairs, {spawn} spawn gate comparisons PASS')
    print('Negative controls: continuous envelope sampling differs; saturated age parity stalls; no native patch or gameplay claim')


if __name__=='__main__':
    with ZipFile(sys.argv[1]) as z:
        data=z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(data).hexdigest()==SHA
    with tempfile.TemporaryDirectory() as tmp:
        off=Path(tmp)/'off.exe';off.write_bytes(data);verify(data,off)
    model()
