"""Read-only AOTI receipts for additional native graphics consumers."""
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
        off = z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(off).hexdigest() == OFF_SHA
    read = mapped(off)

    def exact(va, code):
        data = bytes.fromhex(code)
        assert read(va, len(data)) == data, hex(va)

    def word(va):
        return struct.unpack('<I', read(va, 4))[0]

    def call(va, target):
        op, rel = struct.unpack('<Bi', read(va, 5))
        assert op == 0xe8 and va + 5 + rel == target, hex(va)

    # Reduced/Compressed flag, texture type dispatch, and D3DX format argument.
    exact(0x774131, 'c7 45 d8 00 80 00 00 eb 0d 83 7d 10 02 75 07 c7 45 d8 00 80 00 00')
    exact(0x77414b, '8b 55 d8 83 ca 01 52')
    call(0x77416b, 0x71ef20)
    exact(0x71f045, '8b 46 18 25 ff 00 00 00 83 c0 fe')
    exact(0x71f058, '0f b6 88 34 f1 71 00 ff 24 8d 28 f1 71 00')
    assert struct.unpack('<3I', read(0x71f128, 12)) == (0x71f066, 0x71f075, 0x71f092)
    assert read(0x71f134, 19) == bytes([0,2,1,0,2,2,2,2,2,2,2,2,2,2,2,2,2,0,1])
    exact(0x71f066, '8b 44 24 30 84 e4 79 16 bb 44 58 54 31 eb 22')
    exact(0x71f075, '8b 44 24 30 84 e4 79 07 bb 44 58 54 33 eb 13')
    exact(0x71f084, 'a9 00 00 01 00 74 0c bb 1a 00 00 00 eb 05 bb 15 00 00 00')
    exact(0x71f0ad, '6a ff 6a ff 6a 01 53 6a 00 50')
    call(0x71f0c1, 0x73f130)
    call(0x71f0ee, 0x73f136)
    exact(0x73f130, 'ff 25 58 34 85 00 ff 25 54 34 85 00')
    # Establish actual imports, rather than guessing the API by argument shape.
    pe = struct.unpack_from('<I', off, 0x3c)[0]
    opt = pe + 24
    base = struct.unpack_from('<I', off, opt + 28)[0]
    imports = base + struct.unpack_from('<I', off, opt + 104)[0]
    found = {}
    for i in range(256):
        lookup, _, _, name, iat = struct.unpack('<5I', read(imports + i*20, 20))
        if not name:
            break
        if read(base + name, 13) != b'd3dx9_33.dll\0':
            continue
        for j in range(256):
            value = word(base + lookup + j*4)
            if not value:
                break
            if base + iat + j*4 in (0x853454, 0x853458):
                found[base + iat + j*4] = read(base + value + 2, 48).split(b'\0')[0]
    assert found == {0x853454: b'D3DXCreateTextureFromFileInMemory',
                     0x853458: b'D3DXCreateTextureFromFileInMemoryEx'}
    # RATE also controls a bounded list of records in an RTTI-backed player model.
    exact(0x420793, '33 db')
    exact(0x4207b3, 'c7 46 50 58 e2 89 00')
    assert word(0x89e254) == 0x90d320
    assert word(0x90d32c) == 0x9a5d48
    name = b'.?AVTObjLODModelPlayer@@\0'
    assert read(0x9a5d50, len(name)) == name
    exact(0x420807, '8b 0d f8 3a 9a 00 2b cb 74 21 49 74 0e 49 75 21')
    exact(0x420817, '0f bf 10 89 96 f0 01 00 00 eb 16')
    exact(0x420822, '0f bf 00 99 2b c2 d1 f8 89 86 f0 01 00 00 eb 06')
    exact(0x420832, '89 9e f0 01 00 00')
    exact(0x42083f, '8b be f0 01 00 00 3b fb 0f 8e fb 00 00 00 8b c7 6b c0 2c 83 c0 04')
    call(0x420857, 0x753790)
    # CALC_MOTION zero gates a model loading flag and related storage.
    exact(0x4f52b0, '8a 48 07 84 c9 75 0a 8b 48 28 85 c9 75 03 b0 01 c3 32 c0 c3')
    exact(0x4f6b1c, 'b8 ec 3a 9a 00')
    call(0x4f6b21, 0x4f52b0)
    exact(0x4f6b26, '84 c0 74 04 6a 10 eb 02 6a 00 57 56')
    call(0x4f6b32, 0x726020)
    exact(0x4f5710, 'a1 14 3b 9a 00 85 c0 0f 85 88 00 00 00')
    exact(0x4f5e69, 'a1 14 3b 9a 00 85 c0 75 2e')
    exact(0x555728, 'a1 14 3b 9a 00 85 c0 75 12 68 58 02 00 00')
    # Original POSTEFFECT byte guards four separate effect flag paths.
    for va, code in [(0x49dfb1, '8a 0d ef 3a 9a 00 84 c9 74 07 83 25 fc cf d5 00 fe'),
                     (0x49f15b, 'a0 ef 3a 9a 00 84 c0 74 07 83 25 04 d0 d5 00 ef'),
                     (0x4a25dd, '8a 0d ef 3a 9a 00 84 c9 74 07 83 25 20 d0 d5 00 fe'),
                     (0x4b2b7d, '8a 0d ef 3a 9a 00 84 c9 74 07 83 25 68 d0 d5 00 fe')]:
        exact(va, code)
    print('Native remaining settings: DXT formats/imports, player-model detail count, motion gates and four post-effect flag paths PASS')


if __name__ == '__main__':
    verify(sys.argv[1])
