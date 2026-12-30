"""Read-only exact native receipts for the dormant primary music adapter."""
import hashlib
import struct
import sys
from zipfile import ZipFile

SHA = '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
SITES = ((0x76df5c,'e87f200900',0x7fffe0),
         (0x80094c,'e8ef050000',0x800f40),
         (0x800dd2,'e8590f0000',0x801d30),
         (0x74c14c,'5051ff523c',None),
         (0x749a0e,'e8bd380000',0x74d2d0))
SPANS = '''007430e0 92 b2b08f451ecc29701a17594255d2bef7fe13924300e7ca3dc4ee895645ceb3ac
007499f0 43 0f112d9bddb1cc10f7f7cd7453dc4bf9cba28f2a95eda65dbcfd729396cb9126
0074c0e0 129 e98fe3aa95aa48d696ea1651a76ad6546d34c3cdc95da359750ecb72666ad173
00800940 70 016501a3cd61bec0eda8066eadaf7b10e3bb52871e3fc3efa8c034bd682cbcaa
00800f40 131 76f8ddfb6a67f218088858b044076caa941d973465def8013d9fde022b3d9527
00800e70 32 c855d35e3c2ac42a1d5c3718f4d325375400566dbf9eaa63e19192458090f347
007fffe0 46 d059eae440bd74079999bdbca8c69aafe388d0d537006679befd52ecfe2c7414
00801420 114 d4068a059c894a395a0b5729a0bfce8458fd033534e57312ea5c5dd704cfe03e
00801d30 119 3003ebef0bc4aa9adba6bfc8fb9835db5e1544ba334580508252e6a49c419405
008017c9 131 cf535cfeee6f4030fff7330cbba065adc311540e8640036fd27a6d84248a323e
0080184c 78 7630d8b5b8c9815cf5eab47103a6952b27404a14df3047ee1e012e6305a5abf0
00803c80 36 289837aaeed4a673fbc9eb562394a51d62d9cb6dd5beb40f6a10fd66b7ac8d3b
007422a0 30 df7ecddab962019b9ba86556939dc434b8f7e0e6d5138dc55d8dd67d8ec14be7
007422c0 30 e5922e5438cb1146b0cfd566053396d7a3439eaa304661e4362e541ad9138051
00800bd0 85 a504a8fec4e6412d4ce93d685bb1ff71e031b28f1c93575a33aec737a1b83bb7
00748040 163 185506a55a5615f7d6bd8cb382a39848e8ae8ae41983fc6c66fb1b527518abb9
007480f0 163 336790c7d01c1cc9b4317fa1c76a4432f56fd7238a5db542d9305d14497b1c73
008038c0 21 dee3ec1ced5a032d62b39185010577cbbb3b0f09bf3638828d87534fc60afb16
00803a50 88 e8f5dea4812f5d94302c11de037769176d263f070129cad4f844b1f11acaed21
00803ab0 92 c96fba07d4f6739274cb8a96d6503db2b0aa6aa54da68c9bffb94f3ef6c70dc7
00803de0 30 89c922b9e4f944816240b7616b165b998ca221d41eb687e72a45ea304a0a59e1
007fffd0 13 d89c7c6d732fbf58616fe02f25830612e2d1f2802c74d076f3d4372623f7146f
00800bd0 163 c6423579be9b03da57e27ae0d1cc22ed261d4bb322c5600852038b065959593b'''
CALLS = ((0x800e79,0x7503e0),(0x800e7f,0x800de0),(0x800e87,0x8022d0),
         (0x800e39,0x800d60),(0x800021,0x800940),(0x800c0c,0x800940),
         (0x800973,0x801550),(0x801913,0x800f40),(0x80193b,0x800f40),(0x801963,0x800f40),
         (0x801d84,0x801420),(0x74311d,0x7499f0),(0x743133,0x7499f0),
         (0x749a0e,0x74d2d0),(0x74d2f9,0x74c0e0),
         (0x8038c1,0x7503e0),(0x803a54,0x7503e0),(0x803ab4,0x7503e0),
         (0x803ded,0x8038c0),(0x7fffd6,0x800bd0),(0x800c0c,0x800940),
         (0x7499f0,0x7422a0))


def verify(archive):
    with ZipFile(archive) as z:
        b=z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(b).hexdigest()==SHA
    pe=struct.unpack_from('<I',b,60)[0]; opt=pe+24
    assert b[pe:pe+4]==b'PE\0\0'
    machine,count=struct.unpack_from('<HH',b,pe+4)
    assert machine==0x14c and struct.unpack_from('<H',b,opt)[0]==0x10b
    size=struct.unpack_from('<H',b,pe+20)[0]
    assert struct.unpack_from('<I',b,opt+28)[0]==0x400000
    sections=[struct.unpack_from('<IIII',b,opt+size+40*i+8) for i in range(count)]
    def read(a,n):
        for _,va,rs,raw in sections:
            off=a-0x400000-va
            if 0<=off<=rs-n:
                assert raw+off+n<=len(b)
                return b[raw+off:raw+off+n]
        raise AssertionError(hex(a))
    for a,code,target in SITES:
        assert read(a,5)==bytes.fromhex(code),hex(a)
        if target is not None:
            assert a+5+struct.unpack('<i',read(a+1,4))[0]==target
    for line in SPANS.splitlines():
        a,n,sha=line.split()
        assert hashlib.sha256(read(int(a,16),int(n))).hexdigest()==sha,line
    for a,t in CALLS:
        op,rel=struct.unpack('<Bi',read(a,5))
        assert op==0xe8 and a+5+rel==t,hex(a)
    assert read(0x748094,6)==bytes.fromhex('ff159c318500')
    assert read(0x748144,6)==bytes.fromhex('ff15a0318500')
    assert read(0x5e9310,1)==b'\xc3'  # NOT a synchronization primitive here.
    assert struct.unpack('<I',read(0x86d644,4))[0]==0x803c80
    print(f'{len(SITES)} candidate writes, {len(SPANS.splitlines())} native spans, {len(CALLS)} call edges, no-op and vtable PASS')


if __name__=='__main__':
    verify(sys.argv[1])
