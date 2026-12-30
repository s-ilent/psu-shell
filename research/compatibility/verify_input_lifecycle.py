#!/usr/bin/env python3
"""Read-only lifecycle receipts; never modifies an executable or admits a profile."""
import hashlib
import struct
import sys
from pathlib import Path

# Name, stdcall cleanup, PSUC VA/bytes, online VA/bytes, prefix start.
# Except the direct factory CALL, omit only the two-byte vtable load and
# replace the three-byte indirect CALL with a five-byte relative CALL.
SITES = (
    ('factory', 20, 0x774FA7, 'e8be850900', 0x7473D7, 'e8ae920900', 5),
    ('factory_release', 4, 0x774FB9, '8b0850ff5108', 0x7473E9, '8b0850ff5108', 2),
    ('mouse_create', 16, 0x784D81, '8b0868ec26880050ff510c', 0x757DD1, '8b0868ec46850050ff510c', 2),
    ('mouse_release', 4, 0x784DD1, '8b1050ff5208', 0x757E21, '8b1050ff5208', 2),
    ('mouse_state', 12, 0x784E1B, '8b10516a1450ff5224', 0x757E6B, '8b10516a1450ff5224', 2),
    ('joystick_create', 16, 0x786EB0, '8b08578d542410528d5424445250ff510c', 0x759F30, '8b08578d542410528d5424445250ff510c', 2),
    ('joystick_state', 12, 0x786D28, '8b168d44241450681001000056ff5224', 0x759DA8, '8b168d44241450681001000056ff5224', 2),
    ('joystick_release', 4, 0x78703F, '8b0656ff5008', 0x75A0BF, '8b0656ff5008', 2),
    ('enum', 20, 0x7870E1, '8b086a016a0068607078006a0450c705a8dca80000000000ff5110', 0x75A161, '8b086a016a0068e0a075006a0450c7059858a50000000000ff5110', 2),
    ('keyboard_create', 16, 0x787146, '8b0850ff510c', 0x75A1C6, '8b0850ff510c', 2),
    ('keyboard_release', 4, 0x7871E4, '8b1050ff5208', 0x75A264, '8b1050ff5208', 2),
)
# Context includes argument setup, guards and continuation where applicable.
CONTEXT = (
    (0x774F90, 'a13891a8006a00684091a800688c278800680008000050e8be850900c3', 0x7473C0, 'a1300da5006a0068380da500688c478500680008000050e8ae920900c3'),
    (0x774FB0, 'a14091a80085c074108b0850ff5108c7054091a80000000000c3', 0x7473E0, 'a1380da50085c074108b0850ff5108c705380da50000000000c3'),
    (0x784D70, '568bf16a0056c70600000000a14091a8008b0868ec26880050ff510c8b0685c0741c', 0x757DC0, '568bf16a0056c70600000000a1380da5008b0868ec46850050ff510c8b0685c0741c'),
    (0x784DC0, '568bf18b0685c074148b0850ff51208b068b1050ff5208c706000000005ec3', 0x757E10, '568bf18b0685c074148b0850ff51208b068b1050ff5208c706000000005ec3'),
    (0x784E15, '8b0685c0741c8b10516a1450ff522485c0740f8b068b0850ff511c3d1e00078074f1b0015ec20400', 0x757E65, '8b0685c0741c8b10516a1450ff522485c0740f8b068b0850ff511c3d1e00078074f1b0015ec20400'),
    (0x786E84, '568bf069f68400000081c6b0dca8008d2cc08b462c5733ff3bc78d2cadb8dda8000f854e010000a14091a8008b08578d542410528d5424445250ff510c85c00f85300100008b44240c688c24880089462c', 0x759F04, '568bf069f68400000081c6a058a5008d2cc08b462c5733ff3bc78d2cada859a5000f854e010000a1380da5008b08578d542410528d5424445250ff510c85c00f85300100008b44240c688c44850089462c'),
    (0x786D1F, '85c07cc883f8017fc38b168d44241450681001000056ff522485c075a4', 0x759D9F, '85c07cc883f8017fc38b168d44241450681001000056ff522485c075a4'),
    (0x787010, '568bf769f68400000081c6b0dca8008b462c85c0741f8b463085c074068b0850ff51088b462c8b1050ff52208b762c8b0656ff50088bc7e8e4f7ffffb2018bc75e', 0x75A090, '568bf769f68400000081c6a058a5008b462c85c0741f8b463085c074068b0850ff51088b462c8b1050ff52208b762c8b0656ff50088bc7e8e4f7ffffb2018bc75e'),
    (0x7870DC, 'a14091a8008b086a016a0068607078006a0450c705a8dca80000000000ff51105ec3', 0x75A15C, 'a1380da5008b086a016a0068e0a075006a0450c7059858a50000000000ff51105ec3'),
    (0x787110, '81ec48020000a1e000970056576a0068e0dea80089842454020000a14091a800b907000000be68058700bfe0dea80068dc268800f3a58b0850ff510ca1e0dea80085c05f5e7515', 0x75A190, '81ec48020000a1d080930056576a0068d05aa50089842454020000a1380da500b907000000be98258400bfd05aa50068dc468500f3a58b0850ff510ca1d05aa50085c05f5e7515'),
    (0x7871D0, 'a1e0dea80085c074118b0850ff5120a1e0dea8008b1050ff52085657b907000000be68058700bfe0dea800f3a55f5ec3', 0x75A250, 'a1d05aa50085c074118b0850ff5120a1d05aa5008b1050ff52085657b907000000be98258400bfd05aa500f3a55f5ec3'),
)
PROFILES = {
    'e20cd54047b3c6780dd95c6af417d75286136423b8a68b4b79a52b0cff92efda':
        ('PSUC', 0, 0x80d56a, 0x86d05c, 0x88278c, 0x8826ec, 0x8826dc),
    '7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd':
        ('AOTI online', 1, 0x7e068a, 0x83f05c, 0x85478c, 0x8546ec, 0x8546dc),
}
GUIDS = ('308079bf3a48a24daa995d64ed369700', '602b1d6fa0d5cf11bfc7444553540000',
         '612b1d6fa0d5cf11bfc7444553540000')


def verify(path):
    data = Path(path).read_bytes()
    profile = PROFILES.get(hashlib.sha256(data).hexdigest())
    if profile is None:
        raise ValueError('unsupported executable hash')
    label, index, thunk, iat, iid, mouse, keyboard = profile
    pe = struct.unpack_from('<I', data, 0x3c)[0]
    assert data[pe:pe+4] == b'PE\0\0'
    assert struct.unpack_from('<H', data, pe+4)[0] == 0x14c
    count, = struct.unpack_from('<H', data, pe+6)
    opt_size, = struct.unpack_from('<H', data, pe+20)
    assert struct.unpack_from('<H', data, pe+24)[0] == 0x10b
    base, = struct.unpack_from('<I', data, pe+52)
    assert base == 0x400000
    sections = []
    for i in range(count):
        _, vsize, rva, raw, off = struct.unpack_from('<8sIIII', data, pe+24+opt_size+i*40)
        sections.append((base+rva, min(vsize, raw), off))

    def read(va, n):
        for start, size, off in sections:
            if start <= va and va+n <= start+size:
                return data[off+va-start:off+va-start+n]
        raise ValueError(f'unbacked VA {va:08X}')

    def word(va):
        return struct.unpack('<I', read(va, 4))[0]

    def string(va):
        out = bytearray()
        for i in range(256):
            b = read(va+i, 1)
            if b == bytes(1):
                return bytes(out).decode('ascii')
            out.extend(b)
        raise ValueError('unterminated import name')

    # Prove the thunk by resolving the actual import descriptor and named
    # import, not by assuming an address delta or a populated runtime IAT.
    assert read(thunk, 6) == b'\xff\x25'+struct.pack('<I', iat)
    imp, imp_size = struct.unpack_from('<II', data, pe+24+104)
    matches = []
    for off in range(0, imp_size-19, 20):
        oft, ts, chain, name, ft = struct.unpack('<5I', read(base+imp+off, 20))
        if not any((oft, ts, chain, name, ft)):
            break
        if ft and base+ft == iat:
            entry = word(base+(oft or ft))
            assert entry and not entry & 0x80000000
            matches.append((string(base+name).lower(), string(base+entry+2)))
    assert matches == [('dinput8.dll', 'DirectInput8Create')]
    for va, h in zip((iid, mouse, keyboard), GUIDS):
        assert read(va, 16) == bytes.fromhex(h)
    for row in CONTEXT:
        va, h = row[index*2:index*2+2]
        assert read(va, len(bytes.fromhex(h))) == bytes.fromhex(h), hex(va)
    # Construct candidate spans in memory only using a dummy destination.
    # All native pushes and other side effects must survive, with exact
    # original span length. No actual patch or executable is emitted.
    target = 0x12345678
    for name, cleanup, ps_va, ps_hex, on_va, on_hex, skip in SITES:
        va, h = (ps_va, ps_hex) if index == 0 else (on_va, on_hex)
        orig = bytes.fromhex(h)
        assert read(va, len(orig)) == orig, name
        if name == 'factory':
            assert orig[0] == 0xe8 and va+5+struct.unpack('<i', orig[1:])[0] == thunk
            prefix = b''
        else:
            assert orig[:2] in (b'\x8b\x08', b'\x8b\x10', b'\x8b\x16', b'\x8b\x06')
            assert orig[-3] == 0xff and orig[-1] == {'factory_release':8,'mouse_create':12,'mouse_release':8,'mouse_state':36,'joystick_create':12,'joystick_state':36,'joystick_release':8,'enum':16,'keyboard_create':12,'keyboard_release':8}[name]
            prefix = orig[skip:-3]
        patch = prefix+b'\xe8'+struct.pack('<i', target-va-len(prefix)-5)
        assert len(patch) == len(orig)
        assert patch[:len(prefix)] == prefix and patch[len(prefix)] == 0xe8
        assert va+len(patch)+struct.unpack('<i', patch[-4:])[0] == target
        print(f'{label}: {name:18} {va:08X} +{len(orig):2} stdcall={cleanup:2} prefix={prefix.hex() or "-"}')
    print(f'{label}: 11 lifecycle sites, 11 contexts, 3 GUIDs, named factory import and 11 candidate spans PASS')


if __name__ == '__main__':
    if len(sys.argv) < 2:
        raise SystemExit('usage: verify_input_lifecycle.py PSUC.exe [PsuIlluminus.exe]')
    for path in sys.argv[1:]:
        verify(path)
