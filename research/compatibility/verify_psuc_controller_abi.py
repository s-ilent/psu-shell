#!/usr/bin/env python3
"""Read-only controller ABI evidence for the supplied PSUC.exe (Clementine reference)."""
import hashlib
import struct
import sys
from pathlib import Path

EXPECTED = 'e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda'
CALLS = (
    (0x7838A5, 0x7870B0),  # initialize
    (0x7837E5, 0x786C90),  # update
    (0x78363B, 0x787100),  # shutdown
    (0x78375D, 0x786B60),  # rumble start
    (0x783775, 0x786C50),  # rumble stop
)
SPANS = (
    (0x7867E0, '8b44240485c07c1083f8027d0b8d04c08d0485b8dda800c3b8b8dda800c3'),
    (0x786800, '33c93ad18d04c08d0485b8dda8008908894808c74004ffffffff89480c89481089481489481889481c7403894820c3'),
    (0x786CAC, 'bfb8dda800bdb0dca800'),
    (0x786CF0, '81c58400000083c72483c31c81fdb8dda800'),
    (0x786D2F, '681001000056ff522485c0'),
    (0x786E09, '8b078b556c8bc8f7d1894f048bc833ce23c123ce8947088b442414894f0c'),
    (0x786E27, '8b4d70e8d1fbffffd95f10'),
    (0x786E32, '8b4424188b4d788b5574e8bffbffffd95f14'),
    (0x786E53, 'e8c8fcffffd95f18'),
    (0x786E66, 'e8b5fcffffd95f1c'),
    (0x7837F0, '83fe027d4356e8e52f00008be88a452083c404a8018bcf741d'),
    (0x78381B, '55568bcfe88cffffff'),
    (0x7836AA, 'd946148b461057d9e0686666663f'),
    (0x7836C9, 'd9461c686666663fd9e06a00'),
    (0x783701, 'f7c5ffff0f00'),
    (0x783713, '8b04b5e801870085c20f95c2'),
    (0x786B65, '8b74244c69f68400000081c6b0dca800'),
    (0x786B99, '389e800000000f8598000000'),
    (0x786BD4, '6840010020'),
    (0x786C27, '68000000806a0150ff521c'),
    (0x786C50, '8b44240469c08400000005b0dca8008b482c85c9'),
    (0x786C74, '80b88000000001750dc6808000000000'),
    (0x786EDB, '8b0d3c91a8008b44240c8b106a055150ff5234'),
    (0x786FE5, '8b4d20b8010000005f0bc85e894d205d83c42c'),
    (0x7870B0, '5633f68bc6e8a6f9ffffe801faffff8bc6e83afaffff8bc6e863f7ffffb2018bc6e82af7ffff4683fe0275d7'),
    (0x787100, '5733ffe808ffffff4783ff0275f55fc3'),
    (0x783750, '8b4424088b4c24046bc0645051e8fe330000'),
    (0x783762, '83c408b001c20800'),
    (0x783770, '8b44240450e8d634000083c404b001'),
    (0x78377D, 'b001c20400'),
    (0x786A82, 'be18058700'),
)
MASKS = (1, 2, 4, 8, 16, 32, 256, 512, 1024, 2048, 64, 128,
         0x10000000, 0x80000000, 0x20000000, 0x40000000)


def verify(path):
    data = Path(path).read_bytes()
    if hashlib.sha256(data).hexdigest() != EXPECTED:
        raise ValueError('unsupported executable hash')
    pe = struct.unpack_from('<I', data, 0x3c)[0]
    assert data[pe:pe+4] == b'PE\0\0'
    assert struct.unpack_from('<H', data, pe+4)[0] == 0x14c
    count = struct.unpack_from('<H', data, pe+6)[0]
    opt_size = struct.unpack_from('<H', data, pe+20)[0]
    assert struct.unpack_from('<H', data, pe+24)[0] == 0x10b
    base = struct.unpack_from('<I', data, pe+52)[0]
    sections = []
    for i in range(count):
        off = pe+24+opt_size+40*i
        _, vsize, rva, raw, offset = struct.unpack_from('<8sIIII', data, off)
        flags = struct.unpack_from('<I', data, off+36)[0]
        sections.append((base+rva, vsize, raw, offset, flags))

    def read(va, n, required=0):
        for start, vsize, raw, off, flags in sections:
            if start <= va and va+n <= start+min(vsize, raw):
                assert flags & required == required, hex(va)
                return data[off+va-start:off+va-start+n]
        raise ValueError(f'unbacked VA {va:08X}')

    # This reconstructed client does not mark the first section executable.
    assert sections[0][0] == 0x401000 and sections[0][4] == 0xc0000040
    for site, target in CALLS:
        op, rel = struct.unpack('<Bi', read(site, 5))
        assert op == 0xe8 and site+5+rel == target, hex(site)
    for va, signature in SPANS:
        expected = bytes.fromhex(signature)
        assert read(va, len(expected)) == expected, hex(va)
    assert struct.unpack('<20I', read(0x870518, 80)) == MASKS+(0,)*4
    assert read(0xa8ddb8, 72, 0x80000000) == bytes(72)
    assert read(0xa8913c, 4, 0x80000000) == bytes(4)
    assert struct.unpack('<5I', read(0x870268, 20)) == (
        0x783750, 0x783770, 0x783790, 0x783660, 0x783850)
    print(f'{Path(path).name}: {len(CALLS)} call edges, {len(SPANS)} instruction spans, '
          '16 action masks, two writable native records, HWND and owner vtable PASS')


if __name__ == '__main__':
    if len(sys.argv) != 2:
        raise SystemExit('usage: verify_controller_abi.py PSUC.exe')
    verify(sys.argv[1])
