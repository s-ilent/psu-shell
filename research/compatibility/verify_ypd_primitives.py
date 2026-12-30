"""Verify YPD primitive channel builders and distinct draw sinks."""
import hashlib
import struct
import sys
from pathlib import Path
from zipfile import ZipFile
from verify_ypd_layout import P, H, verify

ROWS = (
    (0x71d160,0x71dd40,'d0e7ed9a0083a51f0376f6f3fdf7fba8 7c869a1cbe260f5d30965380c7386466 caf6f22901b7e101ea1f79479132fba2 c9636eb9355b48c307957ee5708f3348 597e8a3120e0bf784a2158a0eecfb3a6 09688f8cf667707019b9abed79f258e0 22e832c97aedf7c9cfdaa1903a004b33 09688f8cf667707019b9abed79f258e0 f76ec37219d25ce39f4be7933672e173 c6078135084f337ba9ea8085d31a7fed'),
    (0x719450,0x71a030,'3dab268caf27438bae3d6917f68ec5ea 3d17554876167615eff24d90d93a030e db5f205331b41efeef270268a2f9235a 5425cf2916d3edea945484ff36e574d2 dc08bc10459733c3a4cc45cf0960399a 178142627fe8125da809c2ffecaa5ea6 9e927d7d06900453c1c920cfe479ed61 178142627fe8125da809c2ffecaa5ea6 6768f1607f68de1b2804f22db0fb6334 748b59b6d2d88b57b07fdc31f537f2c0'),
    (0x746e20,0x747a00,'3ab04017d15374542e5a2a2e8403488c ca95a92edd523712f01c28200c69fc6f a1d8d6d734e1a64873c2ca2c3d92724e 7778b55b5ecf83b64bf209bb202517bf a94fd1abb49af7a5e3200f2d7d41da61 f88ff3e032b79680aeb064de3964f8e1 ff4a8232fc11a4fd687bc00a77921105 f88ff3e032b79680aeb064de3964f8e1 b3f9e9c6ab7463207eac44be4834af05 10465d90b1824a90281fa25697d73cc5'),
)


def primitives(data, p, row):
    sink2, sink3, hashes = row
    pe = struct.unpack_from('<I',data,60)[0]
    base = struct.unpack_from('<I',data,pe+52)[0]
    first = pe+24+struct.unpack_from('<H',data,pe+20)[0]
    sections = [struct.unpack_from('<4I',data,first+40*i+8) for i in range(struct.unpack_from('<H',data,pe+6)[0])]
    def read(a,n):
        for _,r,l,o in sections:
            if base+r<=a and a+n<=base+r+l:
                pos=o+a-base-r
                return data[pos:pos+n]
        raise ValueError(hex(a))
    def u(a): return struct.unpack('<I',read(a,4))[0]
    def dest(a):
        assert read(a,1)==b'\xe8'
        return a+5+struct.unpack('<i',read(a+1,4))[0]
    h=u(p[3]+0x70)
    spans=[]
    draws=[]
    for i,off in enumerate((0x52,0x91,0xcc,0x107)):
        ctor=dest(h+off)
        vt=u(ctor+read(ctor,108).index(b'\xc7\x06')+2)
        init,draw=u(vt+4),u(vt+8)
        spans.extend(((init,(0xcd,0xe8,0x172,0x182)[i]),(draw,27 if i<2 else 23)))
        assert dest(draw+(0x12 if i<2 else 0xe))==(sink2 if i<2 else sink3)
        draws.append(draw)
    assert draws[2]==draws[3] and len(set(draws))==3
    spans.extend(((sink2,0xc0),(sink3,0x92)))
    assert ' '.join(hashlib.sha256(read(a,n)).hexdigest()[:32] for a,n in spans)==hashes
    assert read(sink2+0xae,8)==bytes.fromhex('c1ea08c1e5180bea')
    assert read(sink3+0x82,8)==bytes.fromhex('c1e908c1e5180be9')
    print('PASS primitives',hex(h),'10 spans, 4 draw slots/edges, 2 color conversions')


if __name__=='__main__':
    with ZipFile(sys.argv[1]) as z:
        off=z.read('PsuIlluminusOff.exe');on=z.read('PsuIlluminus.exe')
        assert on==z.read('PsuIlluminus_Clementine.exe')
    for data,p,h,row in zip((off,on,Path(sys.argv[2]).read_bytes()),P,H,ROWS):
        verify(data,p,h)
        primitives(data,p,row)
