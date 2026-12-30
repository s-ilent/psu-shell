#!/usr/bin/env python3
"""Read-only controller ABI evidence for the supplied 2008 AOTI online client."""
import hashlib
import struct
import sys
from pathlib import Path

EXPECTED = '7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd'
CALLS = (
    (0x7568E5, 0x75A130),  # initialize
    (0x756825, 0x759D10),  # update
    (0x75667B, 0x75A180),  # shutdown
    (0x75679D, 0x759BE0),  # rumble start
    (0x7567B5, 0x759CD0),  # rumble stop
)
SPANS = (
    (0x759860, '8b44240485c07c1083f8027d0b8d04c08d0485a859a500c3b8a859a500c3'),
    (0x759880, '33c93ad18d04c08d0485a859a5008908894808c74004ffffffff89480c89481089481489481889481c7403894820c3'),
    (0x759D2C, 'bfa859a500bda058a500'),
    (0x759D70, '81c58400000083c72483c31c81fda859a500'),
    (0x759DAF, '681001000056ff522485c0'),
    (0x759E89, '8b078b556c8bc8f7d1894f048bc833ce23c123ce8947088b442414894f0c'),
    (0x759EA7, '8b4d70e8d1fbffffd95f10'),
    (0x759EB2, '8b4424188b4d788b5574e8bffbffffd95f14'),
    (0x759ED3, 'e8c8fcffffd95f18'),
    (0x759EE6, 'e8b5fcffffd95f1c'),
    (0x756830, '83fe027d4356e8253000008be88a452083c404a8018bcf741d'),
    (0x75685B, '55568bcfe88cffffff'),
    (0x7566EA, 'd946148b461057d9e0686666663f'),
    (0x756709, 'd9461c686666663fd9e06a00'),
    (0x756741, 'f7c5ffff0f00'),
    (0x756753, '8b04b51822840085c20f95c2'),
    (0x759BE5, '8b74244c69f68400000081c6a058a500'),
    (0x759C19, '389e800000000f8598000000'),
    (0x759C54, '6840010020'),
    (0x759CA7, '68000000806a0150ff521c'),
    (0x759CD0, '8b44240469c08400000005a058a5008b482c85c9'),
    (0x759CF4, '80b88000000001750dc6808000000000'),
    (0x759F5B, '8b0d340da5008b44240c8b106a055150ff5234'),
    (0x75A065, '8b4d20b8010000005f0bc85e894d205d83c42c'),
    (0x75A130, '5633f68bc6e8a6f9ffffe801faffff8bc6e83afaffff8bc6e863f7ffffb2018bc6e82af7ffff4683fe0275d7'),
    (0x75A180, '5733ffe808ffffff4783ff0275f55fc3'),
    (0x756790, '8b4424088b4c24046bc0645051e83e340000'),
    (0x7567A2, '83c408b001c20800'),
    (0x7567B0, '8b44240450e81635000083c404b001'),
    (0x7567BD, 'b001c20400'),
    (0x759B02, 'be48258400'),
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
    assert struct.unpack('<20I', read(0x842548, 80)) == MASKS+(0,)*4
    assert read(0xa559a8, 72, 0x80000000) == bytes(72)
    assert read(0xa50d34, 4, 0x80000000) == bytes(4)
    assert struct.unpack('<5I', read(0x842298, 20)) == (
        0x756790, 0x7567b0, 0x7567d0, 0x7566a0, 0x756890)
    print(f'{Path(path).name}: {len(CALLS)} call edges, {len(SPANS)} instruction spans, '
          '16 action masks, two writable native records, HWND and owner vtable PASS')


if __name__ == '__main__':
    for path in sys.argv[1:]:
        verify(path)
