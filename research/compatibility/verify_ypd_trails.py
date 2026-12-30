"""Pin YPD atlas-frame generation and per-particle trail history in three profiles."""
import hashlib
import struct
import sys
from pathlib import Path
from zipfile import ZipFile

# Resource and emitter relocations are independently identified.
PROFILES = (
 ('97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32',0,0,0x704cd0,0x7eb44c,0x7cd160,0x7cd170,0x8ae04c,0x4aec00,
  '0bb6caa40a3099c5e251ecdaf0927be1 a42bf53df6bbbb8a2d6b1c02692e509b 5ec0f66ee82512113d5aad2c108b06e0 d17385607a970b0e03f7fc5116179509 3b76cea5691c8ecafd2ef4465451d26e 056c0fbfe05a37e2dc13ed681c57333d b4eded757a8176bee560058072b641bb 59143d2433324279594ca5767d2a94e6 66041dc60283bbb3e13b3dc2467aa2d4 594b442f6c44f5b6d1e8ec3307fad117 5c6269ac7feb87faae0a63c686efb17f 11b28f57e5b017b3f514909058456b6c'),
 ('7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd',-0x1e840,-0x1e840,0x7a45b0,0x7ccd74,0x7a4b50,0x7ae920,0x896d84,0x4aeb70,
  'be71685758b0129aeed077b028ef7b8a a42bf53df6bbbb8a2d6b1c02692e509b 8d56a8a055f195b1dfe9993cb718e341 afab5ac0f6d3492b0936ffe9c9756f13 b1eacca4f36eed23439d1f8749eba952 f79bb744aef0fe153aa8d4cfac629dfa 6c12d990585a5219e7ab376292e613e9 c6b409ef9720db3dc061229bafd9c198 46806dba8211eda83632adc323a36668 34f562006af1b296601b78264c3573de d9cdcaa255018ed45c94ee60dfb8146e 6e09a93b8ac016493532aa4f29d14a58'),
 ('e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda',0xe690,0xe620,0x7d13f0,0x7f9d44,0x7d1990,0x7d19a0,0x8c8b6c,0x4b1da0,
  'a00c13b87e3a0c7ec3d12cb8d5fc8e6a a42bf53df6bbbb8a2d6b1c02692e509b 6ceeb67781f9929e4b1afa4618837926 efc318e6950edf529f9c5637f4fc7a33 8d6c15532c6f035f3b88e2d8c7e7ff27 25bc9048c6e636f1b8cfda322576c7b6 72b356d0a9062180f41e506778fcaa00 c82e8d0a30eaaa5cfa921ad35d1b0973 65fcdc99fc70bde4d9be2b6eb719da39 b6970513793a3ce76146ca0731f169b8 0caca191e1c428493b2432b3dc475521 fc46689e37f443495e7d97cd35ea6488'),
)


def verify(data,p):
    sha,d,e,rate,cv,alloc,free,system,uv,hashes=p
    assert hashlib.sha256(data).hexdigest()==sha
    pe=struct.unpack_from('<I',data,60)[0]
    assert data[pe:pe+4]==b'PE\0\0'
    base=struct.unpack_from('<I',data,pe+52)[0]
    first=pe+24+struct.unpack_from('<H',data,pe+20)[0]
    sections=[struct.unpack_from('<4I',data,first+40*j+8) for j in range(struct.unpack_from('<H',data,pe+6)[0])]
    def read(a,n):
        for _,v,l,o in sections:
            if base+v<=a and a+n<=base+v+l:
                pos=o+a-base-v;return data[pos:pos+n]
        raise ValueError(hex(a))
    def u(a):return struct.unpack('<I',read(a,4))[0]
    def edge(a,t,op=0xe8):
        assert read(a,1)==bytes([op]) and a+5+struct.unpack('<i',read(a+1,4))[0]==t,hex(a)
    spans=[(a+d,n) for a,n in ((0x7cb790,0x3a7),(0x7cbf30,0x21),(0x7cbf60,0x25),(0x7cbf90,0x19e),(0x7cc150,0x2f),(0x7cc180,0x54),(0x7cc1e0,0x1fd),(0x7cc3e0,0xbac),(0x7ccf90,0x1c6))]
    spans.extend(((uv,0x7d),(0x7c3b2d+e,0x43),(0x7c4333+e,0x9a)))
    for (a,n),h in zip(spans,hashes.split()):assert hashlib.sha256(read(a,n)).hexdigest()[:32]==h,hex(a)
    assert u(system+0x64)==uv and read(rate,4)==bytes.fromhex('8b410cc3')
    assert u(u(uv+0x53))==0x3f000000
    for a in (0x7cc163,0x7cd01e,0x7cd03b):edge(a+d,rate)
    for a in (0x7cd050,0x7cc2f4,0x7cc0a4):edge(a+d,cv)
    edge(0x7cc17a+d,cv,0xe9)
    for a,t in ((0x7cc1ad,free),(0x7cd07f,alloc),(0x7cd0f3,0x7cbf60+d),(0x7cc224,0x7cbf60+d),(0x7cc460,0x7cbf90+d),(0x7ccb2f,0x7cbf30+d)):edge(a+d,t)
    for a,t in ((0x7c3b4b,0x7cc150+d),(0x7c4364,alloc),(0x7c43b3,0x7ccf90+d),(0x7c6a61,0x7cc1e0+d),(0x7c5bba,0x7cc3e0+d),(0x7c600a,0x7cbf90+d)):edge(a+e,t)
    print('PASS',hex(0x7ccf90+d),'12 spans, 19 direct edges, UV and rate receipts')

if __name__=='__main__':
    with ZipFile(sys.argv[1]) as z:
        off=z.read('PsuIlluminusOff.exe');on=z.read('PsuIlluminus.exe')
        assert on==z.read('PsuIlluminus_Clementine.exe')
    for data,p in zip((off,on,Path(sys.argv[2]).read_bytes()),PROFILES):verify(data,p)
