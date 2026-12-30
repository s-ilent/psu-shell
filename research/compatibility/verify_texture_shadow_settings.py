"""Pinned, read-only texture-mode and shadow-level comparison for #44."""
import hashlib
import re
import struct
import sys
from pathlib import Path
from zipfile import ZipFile

# sha, runtime base, texture sink and caller, shadow getter, constructor copy,
# shadow owner, config getter, all direct shadow getter call candidates.
PROFILES = (
    ('97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32',
     0x9a3aec, 0x71ef20, 0x77416b, 0x5d05d0, 0x5d04e0, 0xd5e8ec, 0x758530,
     '4f340e 512bf2 51c3f0 54e630 54e78f 54e803 54e962 5d08b3 5d0a4c 623048'),
    ('7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd',
     0x992f84, 0x71b210, 0x75799a, 0x5d10d0, 0x5d0fe0, 0xb64b0c, 0x7439f0,
     '4f303e 512c32 51c6b0 54f120 54f27f 54f2f3 54f452 5d13b3 5d154c 623fc8'),
    ('e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda',
     0x9caa54, 0x748be0, 0x78494a, 0x5e3350, 0x5e3268, 0xb9e504, 0x771530,
     '4fd99e 51de32 527ae0 55b2a0 55b3ff 55b473 55b5d2 5e3633 5e37cc 6395c8'),
)
MODE = (
    'c745d800000000837d10007502eb1c837d10017509c745d800800000eb0d837d10027507c745d8008000008b4de0518b55d883ca01520fb745ec506a00668b4df051668b55e8528b4594508b4dfc51',
    '8b4c246833c085c9740f83f901740583f9027505b8008000008b5424605283c801508b4424206a006a0057565053',
)
FORMAT = '8b44243084e47916bb44585431eb228b44243084e47907bb44585433eb13a900000100740cbb1a000000eb05bb15000000'
# Offsets within the instructions immediately after each direct getter call.
GATES = ((6, '85c00f95c0'), (0, '83f8057c'), (0, '83e800744d487437'),
         (6, '85c0'), (0, '85c07412'), (0, '85c0'), (0, '85c0'),
         (0, '85c00f8468010000'), (0, '85c00f84e7050000'), (0, '83f8047d'))


def verify(image, i):
    sha, runtime, sink, call, getter, ctor, owner, config, sites = PROFILES[i]
    assert hashlib.sha256(image).hexdigest() == sha
    pe = struct.unpack_from('<I', image, 60)[0]
    assert image[pe:pe+4] == b'PE\0\0'
    base = struct.unpack_from('<I', image, pe+52)[0]
    first = pe+24+struct.unpack_from('<H', image, pe+20)[0]
    sections = [struct.unpack_from('<4I', image, first+40*j+8)
                for j in range(struct.unpack_from('<H', image, pe+6)[0])]
    _, rva, size, raw = sections[0]
    assert rva == 0x1000 and size == (0x44f800, 0x43c000, 0x46a000)[i]
    start, code = base+rva, image[raw:raw+size]

    def read(a, n):
        for _, v, length, off in sections:
            if base+v <= a and a+n <= base+v+length:
                pos = off+a-base-v
                return image[pos:pos+n]
        raise ValueError(hex(a))

    def check(a, h):
        expected = bytes.fromhex(h)
        assert read(a, len(expected)) == expected, hex(a)

    def calls(target):
        return [start+j for j in range(len(code)-4) if code[j] == 0xe8 and
                start+j+5+struct.unpack_from('<i', code, j+1)[0] == target]

    def edge(a, target):
        op, rel = struct.unpack('<Bi', read(a, 5))
        assert op == 0xe8 and a+5+rel == target, hex(a)

    def literals(a):
        return [start+m.start() for m in re.finditer(re.escape(struct.pack('<I', a)), code)]

    mode = MODE[bool(i)]
    check(call-len(bytes.fromhex(mode)), mode)
    assert calls(sink) == [call]
    check(sink+0x103, '5556bb15000000')
    check(sink+0x146, FORMAT)
    check(sink+0x177, '8b4424100fb74e1e8d5620520fb7561c6a006a006a006aff6aff6a01536a0050a1')
    check(sink+0x214, '00020100020202020202020202020202020001')
    assert len(literals(runtime+0x14)) == (19 if i == 2 else 18)
    assert len(literals(runtime+0x34)) == 5
    if i == 2:
        check(0x4dff83, '8b0d68aa9c008b1750515552')
        edge(0x4dff8f, 0x773dd0)
        edge(0x773dee, 0x7847d0)
    edge(ctor, config)
    check(ctor+5, '3bc374248b88e0060000898e880000008b90e406000089968c0000008b80e8060000898690000000')
    check(getter+0x4d, '8b8088000000c333c0c3')
    expected = [int(a, 16) for a in sites.split()]
    assert calls(getter) == expected
    for a, (offset, prefix) in zip(expected, GATES):
        check(a+5+offset, prefix)
    assert hashlib.sha256(read(expected[2], 90)).hexdigest() == (
        "73eb009e03dbf22a0815ee3411e3acffda0856b4bdfcafad19422fd58a6de897",
        "690ebc6b3ad76b88a0e60ee463e8d5c6859211122760f81624995a8753a894f5",
        "357179cb1f9e6a4a8e8a9bee4d8e481ce40196964deef935b0f07f41d4171eba",
    )[i]
    party = (0x504c30, 0x504a40, 0x50f670)[i]
    party_owner = (0xd5ddb0, 0xb63fc0, 0xb9d9b0)[i]
    edge(expected[2]+0x1d, party)
    assert read(party, 55) == (b'\x56\x8b\x35' + struct.pack('<I', party_owner) +
        bytes.fromhex('85f6742885d2750432c05ec332c90fbec18d0440c1e00639543038740bfec180f9067cea32c05ec3b0015ec3b0015ec3'))
    assert len(literals(owner)) == 18
    print(f'Profile {i}: texture mode/format/size and 10 shadow gates PASS; '
          f'{len(literals(runtime+0x14))} texture and 18 shadow-owner raw operands')


if __name__ == '__main__':
    with ZipFile(sys.argv[1]) as z:
        offline = z.read('PsuIlluminusOff.exe')
        online = z.read('PsuIlluminus.exe')
        assert online == z.read('PsuIlluminus_Clementine.exe')
    for i, image in enumerate((offline, online, Path(sys.argv[2]).read_bytes())):
        verify(image, i)
