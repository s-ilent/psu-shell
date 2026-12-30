"""Pinned AOTI offline frame and descriptor evidence; no writes or native execution."""
import hashlib
import struct
import sys
from zipfile import ZipFile

SPANS = '''76f540 558bec83ec28894dd8
76faf0 558bec83ec2c894dd4
770280 558bec83ec2c894dd4
76f5bd 8a4d1c518b5518528d45f6508d4df4518b550c528b4dd8e8f7140000
76f698 8d4df4518d55e0528b45d88b108b4dd8ff520c
76fc00 8a4520508b4d1c518d55ee528d45ec508b4d10518b4dd4e8b40e0000
76fc28 8d45ec508d4dd8518b55d48b028b4dd4ff500c
76fc94 8a4d20518b551c528d45ee508d4dec518b5510528b4dd4e8200e0000
76fd47 8d4dec518d55d8528b45d48b108b4dd4ff520c
770340 8a551c528b4518508d4dee518d55ec528b450c508b4dd4e874070000
7703b2 8d55ec528d45d8508b4dd48b118b4dd4ff520c
770472 8a451c508b4d18518d55ee528d45ec508b4d0c518b4dd4e842060000
770518 8d4dec518d55d8528b45d48b108b4dd4ff520c
76f7cd 66c745f4000066c745f60000
76feb2 66c745ec000066c745ee0000
776510 558bec83e4f081ecb0000000
776672 6a008d44240c508b4d088b510452e86b970500'''

def verify(path):
    with ZipFile(path) as z:
        b=z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(b).hexdigest()=='97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
    pe=struct.unpack_from('<I',b,60)[0]; opt=pe+24
    count=struct.unpack_from('<H',b,pe+6)[0]; size=struct.unpack_from('<H',b,pe+20)[0]
    assert struct.unpack_from('<I',b,opt+28)[0]==0x400000
    secs=[struct.unpack_from('<IIII',b,opt+size+40*i+8) for i in range(count)]
    def read(a,n):
        for _,va,rs,raw in secs:
            o=a-0x400000-va
            if 0<=o<=rs-n:return b[raw+o:raw+o+n]
        raise AssertionError(hex(a))
    for row in SPANS.splitlines():
        a,code=row.split(); expected=bytes.fromhex(code)
        assert read(int(a,16),len(expected))==expected,row
    for a in (0x76f5d4,0x76fc17,0x76fcab,0x770357,0x770489):
        op,rel=struct.unpack('<Bi',read(a,5));assert op==0xe8 and a+5+rel==0x770ad0
    assert struct.unpack('<I',read(0x85a35c,4))[0]==0x776510
    for a in (0x76f873,0x76ff1d,0x770014):assert read(a,3)==b'\xff\x52\x0c'
    op,rel=struct.unpack('<Bi',read(0x776680,5));assert op==0xe8 and 0x776685+rel==0x7cfdf0
    print(f'{len(SPANS.splitlines())} native spans, five XYZ encoder edges, three neutral dispatches, vtable and descriptor call PASS')

if __name__=='__main__':verify(sys.argv[1])
