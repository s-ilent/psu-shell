"""Read-only three-profile native sampler and texture-loader receipts."""
import hashlib
import re
import struct
import sys
from pathlib import Path
from zipfile import ZipFile

PROFILES = (
 ('97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32',0x71ea90,0x71ff70,0x71ef20,0x54cf84,0x77403f,221,0x73f130,0x9a3af4,
  '8b440a17f6bdf27d09d4de6b5cfdcdb8 ebef65b913d424aa9d1e9ebd89a750e2 31077ddb21f60093f9860ad1ba3b3568 3fb656f5cbb3f26528e9b74c4cbe53ee 9bc3bdd78f9f6076ece74eae1f677cd9 fe761e2754d489c99dc1348e1941c999 145f8bb411e68de54f90d30c01b269f9 dff8bba8b5f57af35361f6e7ff31ac44',
  (0x4fe2c6,0x4fe330,0x72ee22,0x72ee8b),(0x4fe2bf,0x72ee1b),(0x4fe329,0x72ee84)),
 ('7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd',0x71ad80,0x71c150,0x71b210,0x54da68,0x7578f8,120,0x73b380,0x992f8c,
  '899a5061b34d49402d6c828029c45f77 9a0051989873a90d03fffcae3de3f0c7 62c769b1a4aee61f24a90964d678e9ee a0ab343c701c40082a1aba52112943df 1074970899806dde543e1239b5e476b3 b0e043d3e9bb6f66193b7d28aed295d0 33c07f4a87624a7ff6448b9d2b1c24be 75a8d6ffeca0c3860e3adbe6ae41dbeb',
  (0x4fdf66,0x4fdfd0,0x72b002,0x72b06b),(0x4fdf5f,0x72affb),(0x4fdfc9,0x72b064)),
 ('e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda',0x748750,0x749b20,0x748be0,0x559bd8,0x7848a8,120,0x768d50,0x9caa5c,
  '61532bcd618b1f8a264be6c45f112b73 67ab82371fe5a3989a0f1aecb1932b1c 85eb98de6a14f7429bea6aa29c97d035 50c074549c9361e10ff1d291eca73a0d e5ab791531038aa0127b2004d0ca2483 2da5389cc2cd3f46a53bfe1a5dc24ec7 0a134b7f8c64bc1c5b69030bc98a6c97 75a8d6ffeca0c3860e3adbe6ae41dbeb',
  (0x508876,0x5088e0,0x7589f2,0x758a5b),(0x50886f,0x7589eb),(0x5088d9,0x758a54)),
)
EXTRA = {
 0x71ea90: ("5e11687aa26a014cec39db97f75cb412", "a27b18f96c64cc98cb302ecb2c1ea433", "8f0c2d1b7ac1e7c11b80fbc81f1c79d9", "86ea7cd88f00ed9f31748d973f6b6d5d", "5d94f8eaf8e619ff4b050acedbef8087", 111, (0x5d0a0a,0x5d0a3a)),
 0x71ad80: ("10cf714aa659aa23bf7e6a83f930a842", "00a83f754e03bea95a5e2295e1e688f3", "795eed142c0964af8c573bd83de00094", "c11f897beb1d0bc52843d2981dc238e8", "40292833b162c67f5ca2ce6a77532fcb", 118, (0x5d150a,0x5d153a)),
 0x748750: ("aebeadbab50b39a24820e2d838babb86", "f6255fc6fdf32e9e9b0016ba63ba1bb9", "bc0fbfff789af416a7bedbecb3702401", "de00ded3ae12042ba20fd100806ee25d", "db93923f48c41c9fa2bb55fb02192042", 118, (0x5e378a,0x5e37ba)),
}
PRESETS=(1,0,1,2,0,1,1,1,1,1,2,1,2,1,1,2,2,1,3,0,1,3,1,1,3,2,1)


def verify(data,p):
    sha,h,s,t,m,g,gn,thunk,setting,hashes,toggles,material,binds=p
    assert hashlib.sha256(data).hexdigest()==sha
    pe=struct.unpack_from('<I',data,60)[0]
    base=struct.unpack_from('<I',data,pe+52)[0]
    first=pe+24+struct.unpack_from('<H',data,pe+20)[0]
    sections=[struct.unpack_from('<4I',data,first+40*i+8) for i in range(struct.unpack_from('<H',data,pe+6)[0])]
    _,rva,size,raw=sections[0]; start=base+rva; code=data[raw:raw+size]
    def read(a,n):
        for _,v,l,o in sections:
            if base+v<=a and a+n<=base+v+l:
                pos=o+a-base-v;return data[pos:pos+n]
        raise ValueError(hex(a))
    def u32(a):return struct.unpack('<I',read(a,4))[0]
    def calls(a):return [start+i.start() for i in re.finditer(b'\xe8',code) if i.start()+5<=len(code) and start+i.start()+5+struct.unpack_from('<i',code,i.start()+1)[0]==a]
    def refs(a):return [start+i.start() for i in re.finditer(re.escape(struct.pack('<I',a)),code)]
    def edge(a,b):assert read(a,1)==b'\xe8' and a+5+struct.unpack('<i',read(a+1,4))[0]==b
    for (a,n),digest in zip(((h,89),(h+0xd0,141),(s-0x30,44),(s,84),(t,250),(t+0x177,47),(m,0x70),(g,gn)),hashes.split()):
        assert hashlib.sha256(read(a,n)).hexdigest()[:32]==digest,hex(a)
    a,b,c,d,e,mn,shadow=EXTRA[h]
    for addr,n,digest in ((toggles[0]-31,142,a),(toggles[2]-32,142,b),(m,mn,c),(t-0x210,436,d),(h-0x20,26,e)):
        assert hashlib.sha256(read(addr,n)).hexdigest()[:32]==digest,hex(addr)
    assert calls(h-0x20)==list(shadow)
    assert read(shadow[0]-2,2)==b'\x6a\x01'
    assert read(shadow[1]-3,3)==b'\x33\xdb\x53'
    assert struct.unpack('<27I',read(u32(h+0x13),108))==PRESETS
    assert struct.unpack('<3I',read(u32(h+0x46),12))==(1,2,3)
    assert len(calls(s))==8 and len(calls(h))==19 and len(calls(h+0xd0))==2
    assert len(calls(h+0x1f0))==26 and len(calls(s-0x30))==2
    assert calls(h-0x10)==list(toggles)
    for i in range(2):
        edge(material[i],h);edge(binds[i],h+0x1f0)
        assert read(toggles[2*i]-2,2)==b'\x6a\x01' and read(toggles[2*i+1]-2,2)==b'\x6a\x00'
    for off,state in ((0x1b,6),(0x2a,7),(0x39,10),(0x4e,5)):
        edge(h+off,s);assert read(h+off-3,2)==bytes((0x6a,state))
    assert read(s+0x3a,6)==bytes.fromhex('ff9314010000')
    assert refs(u32(h-0xb))==[h-0xb,h+0x120]
    assert len(refs(setting))==2 and len(refs(setting+1))==1
    edge(t+0x1a1,thunk)
    assert read(thunk,2)==b'\xff\x25'
    iat=u32(thunk+2);desc=base+struct.unpack_from('<I',data,pe+128)[0];imports={}
    while True:
        lookup,_,_,dll,ft=struct.unpack('<5I',read(desc,20))
        if not dll:break
        j=0
        while True:
            v=u32(base+(lookup or ft)+4*j)
            if not v:break
            if not v>>31:imports[base+ft+4*j]=read(base+v+2,80).split(b'\0')[0]
            j+=1
        desc+=20
    assert imports[iat]==b'D3DXCreateTextureFromFileInMemoryEx'
    print(f'PASS {h:08X}: 13 spans, presets, cache and material override calls, mode gates, D3DX import')

if __name__=='__main__':
    with ZipFile(sys.argv[1]) as z:
        off=z.read('PsuIlluminusOff.exe');on=z.read('PsuIlluminus.exe')
        assert on==z.read('PsuIlluminus_Clementine.exe')
    for data,p in zip((off,on,Path(sys.argv[2]).read_bytes()),PROFILES):verify(data,p)
