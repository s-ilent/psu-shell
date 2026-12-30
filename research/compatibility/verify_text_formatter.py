"""Read-only pinned formatter and PSUC IME name-mode receipts."""
import hashlib
import re
import struct
import sys
from pathlib import Path
from zipfile import ZipFile

PROFILES = (
    ('97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32',0x4c35c0,0x96b2c8,'4bda17 5758c2 6545cc','d485caf53e9f85eed2fdc0dfb671ca50c61df5d4ef02a7af95bd4869d4dff13b'),
    ('7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd',0x4c3470,0x95a760,'4bd907 576172 654a9c','b9cd6ac940ab7e9d90adb0fbf88662fc8340ff539286bc32276168e3e35ae057'),
    ('e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda',0x4c77c0,0x9927c0,'4c1b27 583242 5a2978 66b657','4dfd99649ca6dc258959322b9ed8583fd3d58f0298ad26f302caaa4746ddb8d3'),
)

def verify(data, i):
    sha, fmt, table, sites, digest = PROFILES[i]
    assert hashlib.sha256(data).hexdigest() == sha
    pe = struct.unpack_from('<I',data,60)[0]
    base = struct.unpack_from('<I',data,pe+52)[0]
    first = pe+24+struct.unpack_from('<H',data,pe+20)[0]
    sections = [struct.unpack_from('<4I',data,first+40*j+8) for j in range(struct.unpack_from('<H',data,pe+6)[0])]
    _,rva,size,raw = sections[0]
    start,code = base+rva,data[raw:raw+size]
    def read(a,n):
        for _,v,length,off in sections:
            if base+v <= a and a+n <= base+v+length:
                pos=off+a-base-v
                return data[pos:pos+n]
        raise ValueError(hex(a))
    def u32(a):
        return struct.unpack('<I',read(a,4))[0]
    def span(a,n,h):
        assert hashlib.sha256(read(a,n)).hexdigest()==h,hex(a)
    def edge(a,t):
        op,rel=struct.unpack('<Bi',read(a,5))
        assert op==0xe8 and a+5+rel==t
    def literals(a):
        return [start+m.start() for m in re.finditer(re.escape(struct.pack('<I',a)),code)]
    span(fmt,989,digest)
    span(fmt+0x3e0,110,'07f7fc97f998e96039184f7a13aa6dc6b992490db12accde15f2a36de7c16626')
    span(table,1006,'fede1fbeba67603a9f1ed9a568438a003a0dc6d3d88fa7390b38e39ead37bd3d')
    assert literals(table)==[fmt+0xd3,fmt+0xf3]
    assert [start+j for j,x in enumerate(code[:-4]) if x==0xe8 and start+j+5+struct.unpack_from('<i',code,j+1)[0]==fmt]==[int(x,16) for x in sites.split()]
    if i==2:
        for a,n,h in ((0x5bba8b,13,'af4e9c1f488927b13b0afc6f4e19377db4e0f7a787c28a07a70b4392c279a29b'),(0x4c1490,67,'f321b5d427bfda37fbcb1db5ed58088cf01e14a42f9bda75bcd4e777707fbd9e'),(0x4c9599,62,'183ae080236464222de10b949dfd1ce3cbc1e1448235354b281a6577bef9503f'),(0x5a2459,45,'21d14f7d12bdc8573b803ab6fc26b5ced61ccfd29444b1d86e757ed7dfd38561'),(0x5a2920,226,'1c0315eab145ae2cfe924171eeab270b2e6bb9ff783ca8c885ea7ef874975c6f'),(0x5a2a10,18,'c95e6d713eb710d170b721b85999bb25d7428b2d86610cdb8a7306eb93ee4850')):
            span(a,n,h)
        assert read(u32(u32(0x8d5c54-4)+12)+8,len(b'.?AVTMainMenuSub@@\0'))==b'.?AVTMainMenuSub@@\0'
        edge(0x5a2a1b,0x5a2920)
        edge(0x5bba93,0x4c1490)
        edge(0x4c95ad,0x7d138c)
        edge(0x4c95d2,0x7d1356)
        imports={}
        desc=base+struct.unpack_from('<I',data,pe+128)[0]
        while True:
            lookup,_,_,dll,t=struct.unpack('<5I',read(desc,20))
            if not dll: break
            j=0
            while True:
                v=u32(base+(lookup or t)+4*j)
                if not v: break
                if not v>>31: imports[base+t+4*j]=read(base+v+2,80).split(b'\0')[0]
                j+=1
            desc+=20
        for a,iat,name in ((0x7d138c,0x86d0a4,b'ImmGetOpenStatus'),(0x7d1356,0x86d084,b'ImmSetOpenStatus')):
            assert read(a,6)==b'\xff\x25'+struct.pack('<I',iat) and imports[iat]==name
    print(f'Profile {i}: 25 formatter entries, parser span, hexadecimal helper and caller census PASS')

if __name__=='__main__':
    with ZipFile(sys.argv[1]) as z:
        off=z.read('PsuIlluminusOff.exe')
        on=z.read('PsuIlluminus.exe')
        assert on==z.read('PsuIlluminus_Clementine.exe')
    for i,data in enumerate((off,on,Path(sys.argv[2]).read_bytes())):
        verify(data,i)
