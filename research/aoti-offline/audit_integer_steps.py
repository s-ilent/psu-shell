"""B-R: read-only pinned offline integer-step audit and timeout candidate model."""
import collections
import hashlib
import re
import struct
import subprocess
import sys
import tempfile
from pathlib import Path
from zipfile import ZipFile

SHA = '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
# Exact FLD -> native truncating conversion edges. 64F91C crosses a conditional.
EDGES = {
    0x4063d5: (0x4063dd, 'clamp', 'minimum 1 then angular offset *192'),
    0x40dca0: (0x40dca8, 'clamp', 'minimum 1 then angular offset *192'),
    0x417727: (0x417730, 'period-repaired', '360 / truncated relative step'),
    0x45fe4f: (0x45fe55, 'stall', '3*step calls to 4602D0, modulo-4 outer gate'),
    0x46000e: (0x460014, 'stall', 'same modulo-4 gated work loop'),
    0x48de90: (0x48de96, 'parity-candidate', 'zero iterations still returns base coefficient; two 120 updates equal one 60 for fixed target'),
    0x4de6f6: (0x4de6ff, 'zero-operand', 'angle argument step*owner+A0*5000'),
    0x4dea83: (0x4dea8c, 'zero-operand', 'angle argument (step*owner+A0+index)*5000'),
    0x4dec45: (0x4dec4e, 'zero-operand', 'angle argument step*owner+A0*5000'),
    0x4e0a49: (0x4e0a4f, 'clamp', 'table index 1..4 else 1; +1C8 advance 0.5 instead of 0.25 at 120'),
    0x4e6a50: (0x4e6a56, 'clamp', 'same table coefficient returned to sole direct caller 4E0C44'),
    0x525e89: (0x525e8f, 'stall', 'integration iteration limit ESI'),
    0x532b11: (0x532b17, 'stall', 'angular accumulator recurrence'),
    0x5827f9: (0x5827ff, 'stall', 'numeric ramp countdown +110'),
    0x5c2a23: (0x5c2a29, 'timeout-candidate', 'timeout +10B0 never advances'),
    0x5c3522: (0x5c3541, 'period-repaired', '12 / signed byte step'),
    0x5c3568: (0x5c356e, 'period-repaired', '6 / signed byte step'),
    0x5c35cf: (0x5c35d5, 'period-repaired', '12 / signed byte step'),
    0x5c38d2: (0x5c38f1, 'period-repaired', '12 / signed byte step'),
    0x5c3918: (0x5c391e, 'period-repaired', '6 / signed byte step'),
    0x5c397f: (0x5c3985, 'period-repaired', '12 / signed byte step'),
    0x5ec4a6: (0x5ec4ac, 'mode-state', 'save converted step +5C before forced 30'),
    0x5ed3e1: (0x5ed3e7, 'predicate-repaired', 'forced-30 entry compare step == 1'),
    0x5fe969: (0x5fe96f, 'predicate-repaired', 'forced-30 entry compare step == 1'),
    0x5fed65: (0x5fed6b, 'mode-state', 'constructor duration formula branch'),
    0x612aae: (0x612ab4, 'mode-state', 'constructor +170 selects 4, 2 or 1'),
    0x64e1ff: (0x64e205, 'period-repaired', '60 / truncated step'),
    0x64e297: (0x64e29d, 'period-repaired', '60 / truncated step'),
    0x64f91c: (0x64f934, 'period-repaired', 'conditional 60 / truncated step'),
    0x64fa41: (0x64fa49, 'period-repaired', '60 / truncated step'),
    0x651f29: (0x651f2f, 'zero-operand', 'selects table entry 0, then divides float by step'),
    0x6b7a09: (0x6b7a0f, 'stall', 'numeric ramp countdown +D0'),
}
IDIV = (0x41b30c,0x41baee,0x41c17c,0x41c590,0x4205a4,0x437d5f,0x437ea8,
        0x45e070,0x469a97,0x477678,0x4a5d25,0x517f60,0x5278e5,0x55b30f,
        0x58e86b,0x5fc1fb,0x62a34b,0x62b094,0x62b217,0x6baff4,0x6bb074,0x6bb083,0x707b7a)
FIDIV = (0x436f89,0x4e2025,0x4e4e73,0x4e6028,0x4e603a,0x4e604c,0x4e605e,0x62a0b6,0x62a673,0x62ad8d)
RATES = (15,20,25,30,60,120)


def verify(data, off):
    asm = subprocess.check_output(['objdump','-d','-Mintel','--no-show-raw-insn',str(off)],text=True)
    rows = [(int(m[1],16),m[2]) for line in asm.splitlines() if (m:=re.match(r'^\s*([0-9a-f]+):\s+(.+)$',line))]
    ins = dict(rows)
    refs = collections.Counter(s.split()[0] for _,s in rows if '0x9a3834' in s)
    assert refs == {'fld':141,'fdiv':21,'fsub':12,'mov':9,'fmul':8,'fstp':2}
    found = {}
    for i,(va,s) in enumerate(rows):
        if not (s.startswith('fld ') and '0x9a3834' in s):
            continue
        for addr,t in rows[i+1:i+33]:
            if t == 'call   0x7eb44c':
                found[va] = addr
                break
            if t.startswith(('call','ret','j','f','int3')):
                break
    assert found == {a:b for a,(b,_,_) in EDGES.items() if a!=0x64f91c}
    assert ins[0x64f932] == 'je     0x64f974' and ins[0x64f934] == 'call   0x7eb44c'
    assert tuple(a for a,s in rows if s.startswith('idiv ') and '0x9a3830' in s) == IDIV
    assert tuple(a for a,s in rows if s.startswith('fidiv ') and '0x9a3830' in s) == FIDIV
    assert tuple(a for a,s in rows if '+0x10b0]' in s) == (0x5c2478,0x5c29ed,0x5c2a19,0x5c2a2e)
    def read(va,n):
        p=va-0x401000+0x400
        return data[p:p+n]
    for va,raw in ((0x5c21cd,'68b8100000'),(0x5c2478,'899db0100000'),(0x5c29ed,'81bdb010000058020000'),
                   (0x5c2a19,'c785b010000000000000'),(0x5c2a23,'d90534389a00'),(0x5c2a29,'e81e8a2200'),(0x5c2a2e,'0185b0100000')):
        assert read(va,len(raw)//2)==bytes.fromhex(raw)
    assert [a for a,s in rows if s=='call   0x5c23d0']==[0x5c21f7]
    assert struct.unpack_from('<I',data,0x8bf614-0x853000+0x451c00)[0]==0x5c2670
    assert not any(start<int(m[1],16)<start+n for _,s in rows if (m:=re.fullmatch(r'(?:j\w+|call)\s+0x([0-9a-f]+)',s)) for start,n in ((0x5c29ed,10),(0x5c2a29,5)))
    # Separate ramp owners: same-sized fields elsewhere do not establish aliasing.
    assert ins[0x582644]=='call   0x582760' and ins[0x582810]=='mov    DWORD PTR [esi+0x110],edx'
    assert ins[0x6b7a20]=='mov    DWORD PTR [esi+0xd0],edx'
    assert struct.unpack_from('<I',data,0x8ed688-0x853000+0x451c00)[0]==0x6b7950
    assert [a for a,s in rows if s=='call   0x48de90']==[0x48dcc9,0x48dd0c,0x48dd78,0x48dd97,0x48ddb3,0x48de3c]
    assert [a for a,s in rows if s=='call   0x4e6a50']==[0x4e0c44]
    assert struct.unpack_from('<4f',data,0x8879a8-0x853000+0x451c00)==(0.5,1.0,1.5,2.0)
    assert ins[0x48de9b]=='fld    DWORD PTR [esp+0x4]' and ins[0x48df2b]=='jle    0x48df41'
    assert ins[0x48df37]=='fsub   st,st(1)' and ins[0x48df39]=='fmul   DWORD PTR [esp+0x4]' and ins[0x48df3d]=='faddp  st(1),st'
    assert ins[0x5823c1]=='mov    DWORD PTR [esi],0x8b8dc4' and ins[0x582c8e]=='mov    DWORD PTR [ebp+0x0],0x8b8f64'
    for a,(b,kind,desc) in EDGES.items():
        print(f'{a:08X}\t{b:08X}\t{kind}\t{desc}')
    print(f'{sum(refs.values())} direct relative-rate references; {len(EDGES)} conversion edges ({dict(collections.Counter(k for _,k,_ in EDGES.values()))}); {len(IDIV)} IDIV / {len(FIDIV)} FIDIV PASS')


def timeout(state,step,limit,external=False):
    # Native order: trigger (strictly greater) or external event, reset, increment.
    fired=external or state>limit
    return (0 if fired else state)+step,fired


def model():
    checks=0
    # Exact old decisions for the existing rates, including the original 25Hz truncation.
    for rate in RATES[:-1]:
        step=60//rate
        for state in range(0,606):
            for external in (False,True):
                a,fire=timeout(state,step,600,external)
                b,fire2=timeout(2*state,2*step,1200,external)
                assert b==2*a and fire==fire2
                checks+=1
    # A constant 120Hz update must advance, rather than freeze or double speed.
    for rate in (60,120):
        state=0
        for tick in range(1,1204):
            state,fired=timeout(state,120//rate,1200)
            if fired:
                assert tick==(602 if rate==60 else 1202)
                break
        else:
            raise AssertionError('timeout stalled')
    # Independent reference in half-frame units, mixed rates, early external triggers.
    import random
    rng=random.Random(0x5c2a29)
    state=reference=0
    events=0
    for _ in range(1000000):
        rate=rng.choice(RATES)
        external=rng.randrange(4096)==0
        step=1 if rate==120 else 2*(60//rate)
        state,fired=timeout(state,step,1200,external)
        due=external or reference>1200
        reference=step if due else reference+step
        assert fired==due and state==reference and 0<=state<=1208
        events+=fired
        checks+=1
    print(f'{checks} timeout model decisions, {events} mixed-rate dispatches PASS; no native installation')
    # 48DE90 starts at p, not zero. One iteration at 60 gives 2p-p*p;
    # at 120 zero iterations still returns p. For an unchanged target,
    # composing two 120 updates gives the same effective coefficient.
    for i in range(65537):
        p=i/65536
        assert p+(1-p)*p == 1-(1-p)**2
    print('65537 exact binary-fraction smoothing identities PASS; fixed target only')


if __name__=='__main__':
    with ZipFile(sys.argv[1]) as z:
        data=z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(data).hexdigest()==SHA
    with tempfile.TemporaryDirectory() as tmp:
        off=Path(tmp)/'off.exe'
        off.write_bytes(data)
        verify(data,off)
    model()
