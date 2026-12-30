"""Verify native POSTEFFECT initialization gates and owner identity, read-only."""
import hashlib
import re
import struct
import sys
from pathlib import Path
from zipfile import ZipFile

PROFILES = (
    ('97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32',0x9a3aef,0x886c78,0x49b2de,0x4c5cc0,(0x49df80,0x49f130,0x4a2580,0x4b2b60),(0x8ad798,0x8ad7d0,0x8ad8c0,0x8ae1a4),(0x49e072,0x49f248,0x4a26d4,0x4b2c32),0xd5cffc,0xd51034,0xd5cfd8),
    ('7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd',0x992f87,0x86f770,0x49b25e,0x4c5a90,(0x49df30,0x49f0a0,0x4a24e0,0x4b2ae0),(0x8964d0,0x896508,0x8965f8,0x896edc),(0x49e022,0x49f1b8,0x4a2634,0x4b2bb2),0xb6320c,0xb565c4,0xb631e8),
    ('e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda',0x9caa57,0x89d770,0x49e26e,0x4c9de0,(0x4a0fe0,0x4a2150,0x4a5590,0x4b5d10),(0x8c82b8,0x8c82f0,0x8c83e0,0x8c8cc4),(0x4a10d2,0x4a2268,0x4a56e4,0x4b5de2),0xb9cbcc,0xb8ebe4,0xb9cba8),
)
NAMES = ('TGlare','TLensflare','TScreenSwing','TTransparent')


def verify(data, profile):
    sha, setting, table, ref, dispatch, gates, vts, ctors, flagbase, res, depth = profile
    assert hashlib.sha256(data).hexdigest() == sha
    pe = struct.unpack_from('<I',data,60)[0]
    assert data[pe:pe+4] == b'PE\0\0'
    base = struct.unpack_from('<I',data,pe+52)[0]
    first = pe+24+struct.unpack_from('<H',data,pe+20)[0]
    sections = [struct.unpack_from('<4I',data,first+40*j+8) for j in range(struct.unpack_from('<H',data,pe+6)[0])]
    _,rva,size,raw = sections[0]
    start,code = base+rva,data[raw:raw+size]
    def read(a,n):
        for _,v,l,o in sections:
            if base+v<=a and a+n<=base+v+l:
                p=o+a-base-v
                return data[p:p+n]
        raise ValueError(hex(a))
    def pack(a): return struct.pack('<I',a)
    def u32(a): return struct.unpack('<I',read(a,4))[0]
    def refs(a): return [start+m.start() for m in re.finditer(re.escape(pack(a)),code)]
    def edge(a,t): assert read(a,1)==b'\xe8' and a+5+struct.unpack('<i',read(a+1,4))[0]==t
    assert read(ref-6,10)==bytes.fromhex('b808000000b9')+pack(table)
    edge(ref+4,dispatch)
    assert read(dispatch,45)==bytes.fromhex('568bf1578d3cc63bf77318eb038d49008b0685c07406ffd084c0740c83c6083bf772ed5fb0015ec35f32c05ec3')
    assert refs(setting)==[g+o for g,o in zip(gates,(0x33,0x2c,0x5f,0x1f))]
    for i,(g,vt,ctor,name,fo,n,clear,mask,count) in enumerate(zip(gates,vts,ctors,NAMES,(0,8,36,108),(67,62,111,47),(0x3d,0x36,0x69,0x29),(0xfe,0xef,0xfe,0xfe),(6,24,15,5))):
        flag=flagbase+fo
        assert u32(table+8*(i+3))==g
        assert read(ctor,6)==b'\xc7\x06'+pack(vt)
        typename=('.?AV'+name+'@@\0').encode()
        assert read(u32(u32(vt-4)+12)+8,len(typename))==typename
        assert u32(g+2)==flag and len(refs(flag))==count
        assert read(g+clear-2,7)==b'\x83\x25'+pack(flag)+bytes([mask])
        assert read(g+n-1,1)==b'\xc3'
        # Exact common gate bodies, including resource checks and branch destinations.
        bodies=(
            b'\x8b\x0d'+pack(flag)+bytes.fromhex('b8010000000bc8890d')+pack(flag)+b'\x8b\x0d'+pack(res)+bytes.fromhex('85c974258b0d')+pack(res+16)+bytes.fromhex('85c9741b8b0d')+pack(res+24)+bytes.fromhex('85c974118a0d')+pack(setting)+bytes.fromhex('84c974078325')+pack(flag)+bytes.fromhex('fec3'),
            b'\x83\x0d'+pack(flag)+b'\x10\xa1'+pack(res+16)+bytes.fromhex('85c0742ba1')+pack(res+24)+bytes.fromhex('85c07422803d')+pack(depth)+bytes.fromhex('087219a0')+pack(res+76)+bytes.fromhex('84c07910a0')+pack(setting)+bytes.fromhex('84c074078325')+pack(flag)+bytes.fromhex('efb001c3'),
            b'\x8b\x15'+pack(flag)+b'\x8b\x0d'+pack(res)+bytes.fromhex('b8010000000bd085c98915')+pack(flag)+bytes.fromhex('74518b0d')+pack(res+16)+bytes.fromhex('85c974478b0d')+pack(res+24)+bytes.fromhex('85c9743d8b0d')+pack(res+76)+bytes.fromhex('f6c50874328b0d')+pack(res+88)+bytes.fromhex('81e1c000000080f9c075218b15')+pack(res+92)+bytes.fromhex('81e2c00000003ad175118a0d')+pack(setting)+bytes.fromhex('84c974078325')+pack(flag)+bytes.fromhex('fec3'),
            b'\x8b\x0d'+pack(flag)+bytes.fromhex('b8010000000bc8890d')+pack(flag)+b'\x8b\x0d'+pack(res+16)+bytes.fromhex('85c974118a0d')+pack(setting)+bytes.fromhex('84c974078325')+pack(flag)+bytes.fromhex('fec3'),
        )
        assert len(bodies[i])==n and read(g,n)==bodies[i]
        draw=u32(vt+0x10)
        if i==0:
            assert read(draw+0x12,9)==b'\xf6\x05'+pack(flag)+b'\x01\x75\x76'
            assert read(u32(vt+0x14)+0x26,7)==b'\xf6\x05'+pack(flag)+b'\x01'
        elif i==1:
            assert read(draw+0x14,9)==b'\x8a\x0d'+pack(flag)+b'\xf6\xc1\x12'
        elif i==2:
            assert read(draw+0x5b,5)==b'\xa0'+pack(flag)
            assert read(draw+0x60,2)==b'\xa8\x03'
            assert read(u32(vt+0x14)+0x67,7)==b'\xa0'+pack(flag)+b'\xa8\x03'
        else:
            # The two virtual methods tail-jump/call helpers instead of reading directly.
            helper=g+0x2a0
            assert read(helper,7)==b'\xf6\x05'+pack(flag)+b'\x03'
            assert read(helper+0x60,5)==b'\xa0'+pack(flag)
        print(name,hex(g),hex(vt),'PASS')


if __name__=='__main__':
    with ZipFile(sys.argv[1]) as z:
        off=z.read('PsuIlluminusOff.exe'); on=z.read('PsuIlluminus.exe')
        assert on==z.read('PsuIlluminus_Clementine.exe')
    for data,p in zip((off,on,Path(sys.argv[2]).read_bytes()),PROFILES): verify(data,p)
