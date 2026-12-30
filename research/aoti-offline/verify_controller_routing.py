#!/usr/bin/env python3
"""Verify native logical-input routing and pair-query consumers (read-only)."""
import hashlib
import struct
import sys
from pathlib import Path

EXPECTED = '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
PAIR01 = (0x5740A1, 0x57C96F, 0x5914F1, 0x5AA498, 0x5B8CC3,
          0x5FCAB0, 0x5FCB9C, 0x64E0BD, 0x66DC52,
          0x66E89C, 0x6ABDB4)
PAIR23 = (0x4713E0, 0x569471, 0x5740F2, 0x57C97E, 0x59152A, 0x598BA1,
          0x5AA771, 0x5B8CB5, 0x5CA788, 0x66DC63, 0x66E8AD, 0x6ABDF6)
CLASSES = (
    (0x8B7BE0, 0x919408, 0x9AB3E0, 0x57C900, 'TWindowMsgManager'),
    (0x8BE394, 0x91B758, 0x9ABF54, 0x5B8C80, 'TStatusDispMission'),
    (0x8EC1E4, 0x9220D0, 0x9AE914, 0x6AB8F0, 'TLobbyCounterManager'),
    (0x8A34B0, 0x9112CC, 0x9A787C, 0x4713C0, 'TOptionCtrl'),
)
SPANS = (
    (0x4BB1A0, 'e8db020000'),
    (0x4BB48A, '33d2b894d2d500bb04000000'),
    (0x4BB4A0, '899034feffff'),
    (0x4BB4EE, '4205ec0100004b75a9'),
    (0x4BB2A7, '33c0e8c2000000'),
    (0x4BB2B5, '6a005657b801000000e8ad000000'),
    (0x4BB2D7, 'b802000000e88f000000'),
    (0x4BB2E8, '6a005657b803000000e87a000000'),
    (0x4BB380, '558bfe8bd3e8b6050000'),
    (0x4BB96E, '69d2ec0100008b82c8d0d500'),
    (0x4BB99C, '50e8ceeb2900'),
    (0x57C964, '5783ceffbf0004000033c0e82ce9f3ff'),
    (0x5B8CBE, '83ceff33c0e8d825f0ff'),
    (0x46E821, '6a0133db538d44241c508d4c242451e8ebbd2e00'),
)


def verify(exe):
    data = Path(exe).read_bytes()
    assert hashlib.sha256(data).hexdigest() == EXPECTED
    pe = struct.unpack_from('<I', data, 0x3c)[0]
    count = struct.unpack_from('<H', data, pe+6)[0]
    opt_size = struct.unpack_from('<H', data, pe+20)[0]
    base = struct.unpack_from('<I', data, pe+52)[0]
    sections = []
    for i in range(count):
        name, vsize, rva, size, offset = struct.unpack_from('<8sIIII', data, pe+24+opt_size+40*i)
        sections.append((name.rstrip(b'\0'), base+rva, vsize, size, offset))

    def read(va, n):
        for _, start, _, size, offset in sections:
            if start <= va and va+n <= start+size:
                return data[offset+va-start:offset+va-start+n]
        raise ValueError(f'not file-backed: {va:08X}')

    def u32(va):
        return struct.unpack('<I', read(va, 4))[0]

    for vt, col, td, fn, name in CLASSES:
        assert u32(vt-4) == col and u32(col) == 0 and u32(col+12) == td
        expected = ('.?AV'+name+'@@\0').encode('ascii')
        assert read(td+8, len(expected)) == expected and u32(vt+4) == fn
    for va, value in SPANS:
        expected = bytes.fromhex(value)
        assert read(va, len(expected)) == expected, hex(va)
    assert len(PAIR01) == 11 and len(PAIR23) == 12
    for sites, target in ((PAIR01, 0x4BB2A0), (PAIR23, 0x4BB2D0)):
        for va in sites:
            op, rel = struct.unpack('<Bi', read(va, 5))
            assert op == 0xe8 and va+5+rel == target
    # Initializer walks four records and writes via a displaced pointer.
    assert 0xD5D294-0x1CC == 0xD5D0C8
    for i in range(4):
        va = 0xD5D0C8+i*0x1EC
        assert any(start+size <= va and va+4 <= start+vsize for _,start,vsize,size,_ in sections)
    # Literal reference forms are reads, not proof against displaced writes.
    _, start, _, size, offset = next(s for s in sections if s[0] == b'.text')
    raw = data[offset:offset+size]
    needle = struct.pack('<I', 0xD5D0C8)
    import re
    refs = [m.start() for m in re.finditer(re.escape(needle), raw)]
    assert len(refs) == 205
    indexed = sum(raw[i-2:i] in (b'\x8b\x82', b'\x8b\x80', b'\x8b\xb0') for i in refs)
    assert indexed == 19
    assert all(raw[i-1:i] == b'\xa1' or raw[i-2:i] in (
        b'\x8b\x82', b'\x8b\x80', b'\x8b\xb0', b'\x8b\x35', b'\x8b\x0d',
        b'\x8b\x15', b'\x8b\x1d', b'\x8b\x3d', b'\x8b\x05') for i in refs)
    print('4 RTTI owners, 14 native spans, 23 decoded pair-call sites, four selector fields and 205 literal loads (19 indexed) PASS')


if __name__ == '__main__':
    verify(sys.argv[1])
