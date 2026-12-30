#!/usr/bin/env python3
"""Read-only RTTI, selector and retail debug-camera ownership evidence."""
import hashlib
import struct
import sys
from pathlib import Path

EXPECTED = '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
CLASSES = (
    (0x8ACE1C, 0x912030, 0x9A7F20, 'TDebugCameraAllCtrl'),
    (0x8ACE58, 0x91207C, 0x9A7F44, 'TDebugCameraMouseCtrl'),
    (0x8ACE94, 0x9120C8, 0x9A7F68, 'TDebugCameraPadCtrl'),
    (0x8ACED0, 0x912114, 0x9A7FD4, 'TDebugCameraKeyBoardCtrl'),
    (0x8ACDE0, 0x912000, 0x9A7FB0, 'TDebugCameraControler'),
)
SPANS = (
    (0x48A44D, '8b46445ba3ac9e9600'),
    (0x48A42D, '50e8bd4a0000'),
    (0x48EF1F, 'c7061cce8a00'),
    (0x48EF3D, 'c700d0ce8a00'),
    (0x48EF64, 'c70094ce8a00'),
    (0x48EF70, '894614'),
    (0x48EF8B, 'c70058ce8a00'),
    (0x48F067, '8b0f8b01ff1084c075'),
    (0x48FB60, 'a1ac9e960050e8d5a92c00'),
    (0x48FCE0, 'a1ac9e9600568b742408578b7c24106a00505756e827a92c00'),
    (0x499F8E, '8b0d68cfd50085c9740ee8d303ffff'),
    (0x48FF72, 'a168cfd50085c0'),
    (0x969EAC, '01000000'),
)
OWNER = 0xD5CF68
# Operand addresses and decoded load opcodes. This is not alias analysis.
OWNER_READS = (
    (0x48FF73, 'a1'), (0x48FFA0, '8b0d'), (0x499F90, '8b0d'),
    (0x499F9F, '8b0d'), (0x499FB9, '8b35'), (0x499FCA, 'a1'),
    (0x49A285, 'a1'), (0x49A2B1, '8b0d'), (0x49A31C, 'a1'),
    (0x49A348, '8b0d'), (0x49A833, 'a1'), (0x49A85F, '8b0d'),
    (0x49AB16, 'a1'), (0x49AB42, '8b0d'),
)
PAD_SLOTS = (0x48FB60, 0x48FB80, 0x572820, 0x48FBA0, 0x48FBC0,
             0x48FBE0, 0x48FC40, 0x48FCE0, 0x48FCA0, 0x48FD30,
             0x48FE10, 0x48FE60, 0x48FF40)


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
        sections.append((base+rva, vsize, size, offset))

    def read(va, n):
        for start, _, size, offset in sections:
            if start <= va and va+n <= start+size:
                return data[offset+va-start:offset+va-start+n]
        raise ValueError(f'not file-backed: {va:08X}')

    def u32(va):
        return struct.unpack('<I', read(va, 4))[0]

    for vt, col, td, name in CLASSES:
        assert u32(vt-4) == col and u32(col) == 0 and u32(col+12) == td
        expected = ('.?AV'+name+'@@\0').encode('ascii')
        assert read(td+8, len(expected)) == expected
    assert struct.unpack('<13I', read(0x8ACE94, 52)) == PAD_SLOTS
    for va, expected in SPANS:
        assert read(va, len(bytes.fromhex(expected))) == bytes.fromhex(expected)
    assert any(start+size <= OWNER and OWNER+4 <= start+vsize for start, vsize, size, _ in sections)
    needle = struct.pack('<I', OWNER)
    refs = []
    for start, _, size, offset in sections:
        raw = data[offset:offset+size]
        i = raw.find(needle)
        while i != -1:
            refs.append(start+i)
            i = raw.find(needle, i+1)
    assert refs == [va for va, _ in OWNER_READS]
    for va, op in OWNER_READS:
        prefix = bytes.fromhex(op)
        assert read(va-len(prefix), len(prefix)+4) == prefix+needle
    print('5 RTTI identities, 13 pad vtable slots, 13 spans, zero-filled owner and 14 owner loads PASS')


if __name__ == '__main__':
    verify(sys.argv[1])
