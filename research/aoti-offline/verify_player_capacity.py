"""Read-only receipts for the fixed LOD list and dynamic player resource pools."""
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
        b = bytes.fromhex(code)
        assert read(va, len(b)) == b, hex(va)

    def word(va):
        return struct.unpack('<I', read(va, 4))[0]

    def call(va, target):
        op, rel = struct.unpack('<Bi', read(va, 5))
        assert op == 0xe8 and va + 5 + rel == target, hex(va)

    # The three primary RTTI identities and complete-object locators.
    for table, col, td, name in [
        (0x8b2338, 0x915928, 0x9a9cb4, 'TPlayerLODCtrl'),
        (0x8b46c0, 0x9173fc, 0x9aa7ac, 'TPlayerDrawingResourceManager'),
        (0x8b4710, 0x917444, 0x9aa7d8, 'TPlayerDrawingResourceNbl'),
    ]:
        assert word(table-4) == col
        assert struct.unpack('<4I', read(col, 16)) == (0, 0, 0, td)
        label = ('.?AV' + name + '@@\0').encode('ascii')
        assert read(td+8, len(label)) == label
    # Fixed 100-record banks: header + 100*20 bytes + three 20-byte heads.
    exact(0x4f2b06, '68 78 10 00 00')
    call(0x4f2b0b, 0x762820)
    exact(0x4f2b99, 'c7 06 38 23 8b 00')
    exact(0x4f2bed, '8d 46 50 c7 46 44 8f c2 35 3f c7 46 48 01 00 00 00 c7 46 4c 00 00 00 00 e8 36 fe ff ff 8d 86 60 08 00 00 e8 2b fe ff ff')
    for site, offset in [(0x4f2a44, 0x7d4), (0x4f2a6b, 0x7e8), (0x4f2a8d, 0x7fc)]:
        exact(site, 'c7 80 ' + struct.pack('<I', offset).hex() + ' ff ff ff ff')
    exact(0x4f306b, '83 f9 64 89 54 24 08 8d 90 fc 07 00 00 56 89 54 24 14 73 0f 8d 14 89 41 8d 54 90 04 89 08')
    exact(0x4f2e6d, '8b 4d 4c 8b 45 48 8b d1 69 d2 10 08 00 00 89 45 4c 8d 44 2a 50 89 4d 48')
    assert 4 + 100*20 == 0x7d4 and 0x7d4 + 3*20 == 0x810
    assert 0x50 + 2*0x810 == 0x1070
    # Dynamic manager and its primary record array (count cookie + 0x190*count).
    exact(0x541419, '6a 44')
    call(0x54141b, 0x762820)
    call(0x54143c, 0x541490)
    exact(0x541449, 'a3 9c de d5 00')
    exact(0x5414bb, '8b 0d 30 d0 96 00 a1 28 d0 96 00 8b f9 8b d7 69 d2 90 01 00 00 83 c2 04 52')
    exact(0x5414f8, '89 4e 24 89 1d 98 de d5 00')
    call(0x541501, 0x753790)
    exact(0x541516, '68 80 d3 53 00 68 00 d0 53 00 57 8d 68 04 68 90 01 00 00 55 89 38')
    call(0x54152c, 0x7e81e6)
    exact(0x541541, '89 6e 20')
    # Record destructors use stored allocation cookies; both arrays are freed.
    exact(0x5415e8, '39 35 9c de d5 00 75 06 89 1d 9c de d5 00')
    exact(0x54160d, '8b 48 fc 8d 78 fc 68 80 d3 53 00 51 68 90 01 00 00 50')
    call(0x54161f, 0x7e82a6)
    call(0x541625, 0x762640)
    exact(0x54163a, '8b 50 fc 8d 78 fc 68 80 d3 53 00 52 68 90 01 00 00 50')
    call(0x54164c, 0x7e82a6)
    call(0x541652, 0x762640)
    # Allocation-backed secondary 12-byte record table.
    exact(0x542879, 'a1 2c d0 96 00 8d 0c 40 c1 e1 02 6a 20 51 89 1f 89 47 04')
    call(0x54288c, 0x7537b0)
    exact(0x54289a, '89 5f 04')
    exact(0x5429d8, '8b 73 24 3b f5 74 16 8b 0e 51')
    call(0x5429e2, 0x753930)
    call(0x5429ea, 0x762640)
    # Per-record ordinal gates the 215040-byte shared arena slice.
    exact(0x53d0c9, '3b 15 30 d0 96 00')
    exact(0x53d0e8, '7d 0a 81 8d 88 01 00 00 00 00 00 08')
    exact(0x53d2ce, '8b 85 88 01 00 00 a9 00 00 00 08 74 30 8b 0d 50 35 d5 00 8b 15 54 35 d5 00 81 c1 00 48 03 00 3b ca 7f 1a a1 58 35 d5 00 89 45 6c 05 00 48 03 00 a3 58 35 d5 00 89 0d 50 35 d5 00')
    exact(0x53cf26, '8b 35 30 d0 96 00 69 f6 00 48 03 00 6a 20 56')
    call(0x53cf47, 0x753960)
    exact(0x53cf71, '89 35 54 35 d5 00 5e a3 58 35 d5 00')
    call(0x53cf99, 0x753ae0)
    # Normal reserve/limit, 11-entry special mode, and nonpositive aux requests.
    exact(0x46d790, 'a1 2c d0 96 00 a3 50 82 96 00 a1 9c de d5 00 85 c0 c6 05 a0 de d5 00 01 75 0a c7 05 2c d0 96 00 0b 00 00 00')
    exact(0x46d888, '83 f8 60 7e 05 b8 60 00 00 00')
    exact(0x46fdba, '8b 15 30 d0 96 00 b8 0b 00 00 00 2b c2 85 f6 74 1b 50')
    call(0x46fdcc, 0x5421a0)
    exact(0x5421bd, '0f 8e e6 00 00 00')
    exact(0x5421c3, '8b 4e 24 03 c8 83 f9 60 0f 8f 92 00 00 00')
    print('Player capacity: 3 RTTI identities, fixed 100-record banks, dynamic arrays, arena, destructor and special-mode receipts PASS')


if __name__ == '__main__':
    verify(sys.argv[1])
