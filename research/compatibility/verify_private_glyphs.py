"""Read-only receipts for private-use glyph dispatch and font-cache ABI."""
import hashlib
import struct
import sys
from pathlib import Path
from zipfile import ZipFile

# SHA, layout gate, width call, cache call, enqueue call, metric lookup,
# bitmap lookup, cache lookup, populate, resource bind, layout bind, fit call.
PROFILES = (
    ('97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32', 0x4b82a0,0x4b84d6,0x4b86b6,0x4b874e,0x4ba410,0x4b8dc0,0x4b8e50,0x4b8fd0,0x4b9130,0x4ba4a0,0x4bffe8),
    ('7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd', 0x4b8100,0x4b8336,0x4b8516,0x4b85ae,0x4ba270,0x4b8c20,0x4b8cb0,0x4b8e30,0x4b8f90,0x4ba300,0x4bfea8),
    ('e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda', 0x4bb520,0x4bb756,0x4bb935,0x4bb9cd,0x4bd6c0,0x4bc040,0x4bc0d0,0x4bc270,0x4bc3e0,0x4bd750,0x4c42a8),
)
CACHE_HASH = ('71f19adc61c2c30be3c895db00b20b025cc785f0c7143f64d83b6b42ad40490d',)*2 + ('2e0a1e6cc8d44b6fa6840cb4ff019f2cbc0c12ac197a9e11b242b01dc6691918',)


def verify(data, i):
    sha, gate, width, cc, enqueue, metric, seek, cache, populate, bind, layout, fit = PROFILES[i]
    assert hashlib.sha256(data).hexdigest() == sha
    pe = struct.unpack_from('<I',data,60)[0]
    assert data[pe:pe+4] == b'PE\0\0'
    base = struct.unpack_from('<I',data,pe+52)[0]
    first = pe+24+struct.unpack_from('<H',data,pe+20)[0]
    sections = [struct.unpack_from('<4I',data,first+40*j+8) for j in range(struct.unpack_from('<H',data,pe+6)[0])]
    def read(a,n):
        for _,v,length,off in sections:
            if base+v <= a and a+n <= base+v+length:
                p=off+a-base-v
                return data[p:p+n]
        raise ValueError(hex(a))
    def u32(a): return struct.unpack('<I',read(a,4))[0]
    def check(a,h): assert read(a,len(bytes.fromhex(h)))==bytes.fromhex(h),hex(a)
    def edge(a,t):
        op,rel=struct.unpack('<Bi',read(a,5))
        assert op==0xe8 and a+5+rel==t,hex(a)
    check(gate,'663d00f68d347b0f82e0010000663dfff80f87d6010000')
    check(width-8,'8d347b33db668b1e')
    check(fit-14,'6681fb00f672076681fbfff87630')
    edge(width,metric); edge(fit,metric); edge(cc,cache)
    edge(enqueue,(0x4b6f10,0x4b6d70,0x4ba180)[i])
    body='8d043e992bc2d1f833d28d4c45008a340103c88a51018bca663bd974173bfe740e663bd976058d7801ebd58bf0ebd1b8760200008d4c45008a5408025f8854240c8b54240c5e5d83c408c3'
    check(metric+0x43,body); check(seek+0x30,body)
    assert hashlib.sha256(read(cache,400 if i==2 else 368)).hexdigest()==CACHE_HASH[i]
    check(cache,'538b5c240c558b6c240c' if i==2 else '538b5c240855568bf0')
    for off in ((0x158,0x161,0x17c,0x193) if i==2 else (0x138,0x141,0x15a,0x16f)):
        check(cache+off,'c20c00' if i==2 else 'c20800')
    for a in ((0x4bc241,0x4bc258) if i==2 else (cache+0x14f,cache+0x164)):
        edge(a,populate)
    for a in ((0x4bc2bc,0x4bc2e7) if i==2 else (populate+0x41,populate+0x6c)):
        edge(a,seek)
    for a in (bind,layout):
        assert read(u32(u32(a+7)),12)==b'segafon.bin\0'
        assert read(u32(u32(a+38)),9)==b'sega.bin\0'
        edge(a+0x15,(0x755f60,0x742fe0,0x770b10)[i])
        edge(a+0x2e,(0x755f60,0x742fe0,0x770b10)[i])
    print(f'Profile {i}: glyph gate, fit, shared lookup bodies, cache ABI and resource edges PASS')


if __name__=='__main__':
    with ZipFile(sys.argv[1]) as z:
        off=z.read('PsuIlluminusOff.exe')
        on=z.read('PsuIlluminus.exe')
        assert on==z.read('PsuIlluminus_Clementine.exe')
    for i,data in enumerate((off,on,Path(sys.argv[2]).read_bytes())): verify(data,i)
