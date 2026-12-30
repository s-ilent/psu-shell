"""Read-only YPD modifier dispatch, timed evaluators, and child allocation receipts."""
import hashlib
import struct
import sys
from pathlib import Path
from zipfile import ZipFile
from verify_particle_capacity import PROFILES, verify

SPANS = ((0x7c4440,0xce),(0x7c4510,0x1e7),(0x7c4990,0x2e1),
         (0x7c4c80,0x21c),(0x7c4ea0,0x28b),(0x7c5130,0x3a0),
         (0x7c54d0,0x157),(0x7c6516,0x241),(0x7c67ce,0x85),
         (0x7c699c,0xe9),(0x7c5fce,0x49),(0x7c4350,0x7d))
HASHES = (
 '89997d8c5894c427b0f71a2433ecd455 059e4c58deca656f0adc10f7fc8da95e 35959c579861f41c7ea9de8e717bd4c8 88b03aa3153f5dd7430ea0fdfd8c44ce d07f20cdd3b8994819909b96656ec322 41cfa9f66e1c8ad38dc218f6f5d4d4f3 e40ad98b894697f9f878c358e9fe36e2 8b784b567e185454468a28d9ca0279df a5b73dc9565ced78f2aa7f6507f2c9e0 eb8186bbe8e31d92a87fb2f2349bc9bd b47da9d30f1268a840f0c1118dc9cc27 42fad9692bf1ede615a565cef841bbb6',
 '89997d8c5894c427b0f71a2433ecd455 340d7b4ae2f08acedff6348764154efd 529776e74e9412d8f8748403f7b21c70 592f1aee0c50703ffa9b88cc0d46afb6 0b88c3ea227001dad62feb00edb860ae cab6b730493d44f2198e9e5d4732629d c03876149ee14cdcc390868777b06498 665e132bb9816256a82124a868f66037 a5b73dc9565ced78f2aa7f6507f2c9e0 eb8186bbe8e31d92a87fb2f2349bc9bd b47da9d30f1268a840f0c1118dc9cc27 fc2644677218911b9d5193a929f332bc',
 '89997d8c5894c427b0f71a2433ecd455 3c77b8c1260bf7e4b05ef790f1198a43 940976a8bf1133f838e092fd242f72e5 b4bc7081aed7ce933efc692178632d46 af7d38ade70df58cff55b9c393255a3d 9c15ef5f5a6e48a5fa34d7094a69eea6 bc4aeb7719c0bba749720d2a352139d2 de615699db16efd6fe3173695dbe4118 a5b73dc9565ced78f2aa7f6507f2c9e0 2c612d351a5442bb0dd8903bcf99bf5a 30ff15b06e6ef118bccc29933a5fd13e d2e49f0121760086906fbf3233a3ca48',
)
SELECTOR = ((0x7cbf90,'15caf14c7021c5b27ecb3b62c80873bf'),
            (0x7ad750,'15b935d4e62494b96ac44341a8115875'),
            (0x7da620,'da28b92e9ba57eddef7acb0b1da048dc'))
TARGETS=(0x7c65d2,0x7c65e6,0x7c65f8,0x7c66fb,0x7c6638,0x7c6649,
         0x7c665d,0x7c666f,0x7c66ac,0x7c66ba,0x7c66fb,0x7c66fb,0x7c66fb,0x7c66c9)


def modifiers(data,i):
    p=PROFILES[i]
    verify(data,p)
    d=p[1]
    pe=struct.unpack_from('<I',data,60)[0]
    base=struct.unpack_from('<I',data,pe+52)[0]
    first=pe+24+struct.unpack_from('<H',data,pe+20)[0]
    sections=[struct.unpack_from('<4I',data,first+40*j+8) for j in range(struct.unpack_from('<H',data,pe+6)[0])]
    def read(a,n):
        for _,v,l,o in sections:
            if base+v<=a and a+n<=base+v+l:
                pos=o+a-base-v;return data[pos:pos+n]
        raise ValueError(hex(a))
    def u(a): return struct.unpack('<I',read(a,4))[0]
    def edge(a,t):
        assert read(a,1)==b'\xe8' and a+5+struct.unpack('<i',read(a+1,4))[0]==t,hex(a)
    for (a,n),h in zip(SPANS,HASHES[i].split()):
        assert hashlib.sha256(read(a+d,n)).hexdigest()[:32]==h,hex(a+d)
    sel,h=SELECTOR[i]
    assert hashlib.sha256(read(sel,0x199)).hexdigest()[:32]==h
    assert struct.unpack('<15i',read(u(0x7c3805+d),60))==(-1,0,0,0,1,2,2,2,2,3,3,4,5,-1,3)
    assert struct.unpack('<4I',read(u(0x7c387c+d),16))==(11,4,12,13)
    assert u(0x7c65ce+d)==0x7c6c64+d
    assert tuple(x-d for x, in struct.iter_unpack('<I',read(0x7c6c64+d,56)))==TARGETS
    for a,t in ((0x7c65ad,0x7c4510),(0x7c674c,0x7c4510),(0x7c67fb,0x7c4c80),(0x7c684e,0x7c4ea0),(0x7c69ad,0x7c5130),(0x7c6a35,0x7c54d0),(0x7c6a80,0x7c4990)):
        edge(a+d,t+d)
    for a in (0x7c65dc,0x7c65ee,0x7c6600,0x7c663f,0x7c6653,0x7c6665,0x7c6677,0x7c66b3,0x7c66c2,0x7c66d1):
        edge(a+d,0x7c4440+d)
    edge(0x7c600a+d,sel)
    print('PASS modifiers',i,'13 spans, 33 table entries, 18 edges')

if __name__=='__main__':
    with ZipFile(sys.argv[1]) as z:
        off=z.read('PsuIlluminusOff.exe'); on=z.read('PsuIlluminus.exe')
        assert on==z.read('PsuIlluminus_Clementine.exe')
    for i,data in enumerate((off,on,Path(sys.argv[2]).read_bytes())):
        modifiers(data,i)
