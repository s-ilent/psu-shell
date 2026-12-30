"""Bounded SHADOW_LEVEL reference census on the three supplied images."""
import hashlib
import re
import struct
import sys
from pathlib import Path
from zipfile import ZipFile

PROFILES = (
    ('97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32', 0x5d05d0, 0xd5e8ec, 0xa6b198, 0x758ef3, 0x5d020a, 0x5d04e9, (0x4f340e,0x512bf2,0x51c3f0,0x54e630,0x54e78f,0x54e803,0x54e962,0x5d08b3,0x5d0a4c,0x623048)),
    ('7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd', 0x5d10d0, 0xb64b0c, 0xa4f840, 0x74445c, 0x5d0d0a, 0x5d0fe9, (0x4f303e,0x512c32,0x51c6b0,0x54f120,0x54f27f,0x54f2f3,0x54f452,0x5d13b3,0x5d154c,0x623fc8)),
    ('e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda', 0x5e3350, 0xb9e504, 0xa87c48, 0x771ff0, 0x5e2f6a, 0x5e3271, (0x4fd99e,0x51de32,0x527ae0,0x55b2a0,0x55b3ff,0x55b473,0x55b5d2,0x5e3633,0x5e37cc,0x6395c8)),
)


def verify(data, profile):
    sha, getter, owner, config, store, init, copy, calls = profile
    assert hashlib.sha256(data).hexdigest() == sha
    pe = struct.unpack_from('<I', data, 60)[0]
    base = struct.unpack_from('<I', data, pe+52)[0]
    first = pe+24+struct.unpack_from('<H', data, pe+20)[0]
    sections = [struct.unpack_from('<4I', data, first+40*i+8) for i in range(struct.unpack_from('<H', data, pe+6)[0])]
    _, v, n, o = sections[0]
    code = data[o:o+n]
    start = base+v
    def refs(addr):
        return [(i, base+v+m.start()) for i, (_,v,n,o) in enumerate(sections) for m in re.finditer(re.escape(struct.pack('<I', addr)), data[o:o+n])]
    def rel(op):
        return tuple(start+m.start() for m in re.finditer(bytes([op]), code) if m.start()+5 <= len(code) and start+m.start()+5+struct.unpack_from('<i', code, m.start()+1)[0] == getter)
    def read(a,n):
        return code[a-start:a-start+n]
    assert rel(0xe8) == calls and not rel(0xe9)
    assert not refs(getter)
    assert len(refs(owner)) == 18 and all(i == 0 for i,_ in refs(owner))
    assert refs(config) == [(0,store)] and all(not refs(config+i) for i in range(1,4))
    assert read(init,10) == bytes.fromhex('8b88e006000085c97470')
    assert read(copy,12) == bytes.fromhex('8b88e0060000898e88000000')
    assert read(calls[1]+5,5) == bytes.fromhex('83f8057cf4')
    assert read(calls[2]+5,8) == bytes.fromhex('83e800744d487437')
    assert read(calls[9]+5,5) == bytes.fromhex('83f8047d02')
    print('PASS', hex(getter), '10 calls, 0 tail jumps, 0 getter pointers, 18 owner operands, 1 config operand, five gate receipts')


if __name__ == '__main__':
    with ZipFile(sys.argv[1]) as z:
        off=z.read('PsuIlluminusOff.exe')
        on=z.read('PsuIlluminus.exe')
        assert on == z.read('PsuIlluminus_Clementine.exe')
    for data,p in zip((off,on,Path(sys.argv[2]).read_bytes()),PROFILES):
        verify(data,p)
