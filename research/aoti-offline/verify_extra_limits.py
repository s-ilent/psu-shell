"""Read-only receipts for native shadow, object-particle and light limits."""
# Shared repository tools; keep local helper precedence.
import sys as _tools_sys
from pathlib import Path as _ToolsPath
_tools_sys.path.append(str(_ToolsPath(__file__).resolve().parents[2] / 'tools'))
import hashlib
from pathlib import Path
import struct
import sys
from zipfile import ZipFile

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from verify_settings_native import mapped, OFF_SHA


def verify(archive):
    with ZipFile(archive) as z:
        image = z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(image).hexdigest() == OFF_SHA
    read = mapped(image)

    def exact(va, code):
        data = bytes.fromhex(code)
        assert read(va, len(data)) == data, hex(va)

    def word(va):
        return struct.unpack('<I', read(va, 4))[0]

    def call(va, target):
        op, rel = struct.unpack('<Bi', read(va, 5))
        assert op == 0xe8 and va + 5 + rel == target, hex(va)

    for table, col, td, name in [
        (0x8c2aec, 0x91c2c0, 0x9ac390, 'TShadowMap'),
        (0x8b2ef4, 0x916634, 0x9aa1ec, 'TObjParticleManager'),
        (0x8b2f2c, 0x91669c, 0x9aa210, 'TObjParticleManagerBase'),
        (0x8b5b9c, 0x9185b4, 0x9aaf08, 'TVehicleParticleManager'),
        (0x8b22b0, 0x915898, 0x9a9c7c, 'TLightManager'),
    ]:
        assert word(table-4) == col
        assert word(col+12) == td
        label = ('.?AV' + name + '@@\0').encode('ascii')
        assert read(td+8, len(label)) == label

    # Texture creation and depth creation use the same 1024 square dimensions.
    assert struct.unpack('<3I', read(0x8c2b18, 12)) == (111, 114, 21)
    call(0x477021, 0x5d01e0)
    call(0x47725e, 0x5d0390)
    exact(0x5d0313, '6a 00 68 00 e9 d5 00 6a 00 56 6a 01 6a 01 68 00 04 00 00 68 00 04 00 00 57 ff 50 5c')
    exact(0x5d034e, '6a 00 68 f4 e8 d5 00 6a 01 6a 00 6a 00 50 68 00 04 00 00 68 00 04 00 00 57 ff 52 74')
    exact(0x5d0375, '68 fc e8 d5 00 6a 00 50 a3 40 da d5 00 ff 51 48')
    exact(0x5d03a2, '8b 08 50 ff 51 08 89 35 00 e9 d5 00')
    exact(0x5d03b3, '3b c6 74 0c 8b 10 50 ff 52 08 89 35 f4 e8 d5 00')
    exact(0x5d03c3, 'a1 fc e8 d5 00 3b c6 74 0c 8b 08 50 ff 51 08 89 35 fc e8 d5 00')
    call(0x4f342a, 0x5d08b0)
    call(0x4f3439, 0x5d0a30)
    exact(0x5d0996, '8b 0d fc e8 d5 00 8b 06 51 6a 00 56 ff 90 94 00 00 00')
    exact(0x5d09b4, 'b8 00 04 00 00 89 44 24 18 89 44 24 1c')
    exact(0x5d09de, 'ff 92 bc 00 00 00')
    # Post-shadow screen-space drawing also has fixed dimensions, do not assume
    # it can be left unchanged. Shared 1024 float has non-shadow consumers.
    exact(0x5d0ae2, 'd9 05 30 9e 90 00')
    assert word(0x909e30) == 0x44800000
    for va in (0x5d0b2c, 0x5d0b70, 0x5d0bc0, 0x5d0c5c, 0x5d0cbe, 0x5d0ced,
               0x5d0d3d, 0x5d0d9c, 0x5d0dc4, 0x5d0df7, 0x5d0e1f, 0x5d0e2a,
               0x5d0e7a, 0x5d0ead, 0x5d0ed5, 0x5d0f08, 0x5d0f30, 0x5d0f3b):
        prefix = read(va, 3)
        assert prefix in (b'\xc7\x44\x24', b'\xc7\x84\x24')
        assert word(va + (4 if prefix[1] == 0x44 else 7)) == 0x44800000, hex(va)
    exact(0x5d0f66, 'ff 91 4c 01 00 00')
    exact(0x7298f5, 'd8 0d 30 9e 90 00')
    # Material-dependent scale, likely related to shadow texels. Do not modify
    # until the flag-to-texture/shader association is demonstrated.
    exact(0x734a94, '25 00 00 30 00 74 26 3d 00 00 10 00 74 13 3d 00 00 20 00 75 22')
    exact(0x734aa9, 'c7 05 8c cd d6 00 00 00 80 3a')
    exact(0x734ab5, 'c7 05 8c cd d6 00 00 00 80 3b')
    exact(0x734ac1, 'c7 05 8c cd d6 00 00 00 80 3f')
    exact(0x727282, '68 80 cd d6 00')

    # Object particle manager: 128 heap-backed tracking records, 16 bytes each.
    exact(0x50c893, '68 80 00 00 00 56')
    call(0x50c899, 0x50c420)
    exact(0x50c8a5, 'c7 06 f4 2e 8b 00')
    exact(0x50c8be, '89 35 f4 dd d5 00')
    exact(0x50c44a, '8b 44 24 24 89 46 20 c7 06 2c 2f 8b 00')
    exact(0x50c460, '8b 5e 20 8b cb c1 e1 04 51')
    call(0x50c469, 0x753790)
    exact(0x50c480, '68 a0 c3 50 00 53 6a 10 57')
    call(0x50c489, 0x4025b0)
    exact(0x50c496, '89 7e 24')
    exact(0x50c7f1, '8b 71 24 33 c0 85 f6 74 1f 8b 51 20')
    exact(0x50c804, '8b 39 23 79 04 83 ff ff 74 0d 40 83 c1 10 3b c2 7c ee')
    call(0x50c6a6, 0x50c7f0)
    exact(0x50c66c, '8b 47 20 45 83 c6 10 3b e8 7c 89')
    exact(0x50c568, '8b 46 20 43 83 c7 10 3b d8 7c bd')
    call(0x50c57d, 0x762640)
    # Vehicle manager is different: same base allocator but an embedded 48*8 table.
    exact(0x55f752, '6a 30 53')
    call(0x55f755, 0x50c420)
    exact(0x55f76c, '89 8b bc 01 00 00 89 83 b8 01 00 00 c7 03 9c 5b 8b 00')
    exact(0x55f785, '8d 7e 08 c7 06 ff ff ff ff c7 46 04 ff ff ff ff b9 5e 00 00 00 f3 a5')
    assert 0x38 + 48*8 == 0x1b8

    # High-level light manager selects three slots; lower-level renderer exposes eight.
    exact(0x4f23ef, '6a 44')
    exact(0x4f21a7, 'c7 00 b0 22 8b 00')
    exact(0x4f24aa, '8b 73 30 eb 12 83 ff 01 75 05 8b 73 34 eb 08 83 ff 02 75 07 8b 73 38')
    exact(0x4f24f2, '66 83 fd 03')
    exact(0x4f2558, '8b 4f 20 eb 12 83 fe 01 75 05 8b 4f 24 eb 08 83 fe 02 75 07 8b 4f 28')
    exact(0x4f2596, '83 fd 03 7c b5')
    call(0x4f24e2, 0x72fb70)
    exact(0x72fb70, '8b 44 24 04 83 f8 08 7d 6b 69 c0 c8 00 00 00')
    exact(0x72fc10, '8b 44 24 04 83 f8 08 0f 8d da 00 00 00')
    print('Extra limits: 5 RTTI identities, 1024 shadow target/viewport and auxiliary coordinates, 128 object and 48 vehicle records, 3/8 light slot boundaries PASS')


if __name__ == '__main__':
    verify(sys.argv[1])
