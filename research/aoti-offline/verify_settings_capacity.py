"""Read-only receipts for native detail and model capacity investigation."""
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

    def dword(va):
        return struct.unpack('<I', read(va, 4))[0]

    def call(va, target):
        op, rel = struct.unpack('<Bi', read(va, 5))
        assert op == 0xe8 and va + 5 + rel == target, hex(va)

    # RTTI complete-object locator and the draw slot of TDepthOfField.
    assert dword(0x8AD754) == 0x912F18
    assert struct.unpack('<5I', read(0x912F18, 20)) == (0, 0, 0, 0x9A8704, 0x912F2C)
    assert read(0x9A870C, len(b'.?AVTDepthOfField@@\0')) == b'.?AVTDepthOfField@@\0'
    assert dword(0x8AD768) == 0x49D980
    exact(0x49B39C, 'd9 1d e4 a8 96 00')
    exact(0x49D9A7, 'db 47 08 d8 0d e4 a8 96 00')
    call(0x49D9B0, 0x7EB44C)
    exact(0x49D9B5, '85 c0 89 44 24 1c 0f 8e b3 05 00 00')
    exact(0x49DF31, 'd9 44 24 2c 8b 44 24 24 d8 40 04 8b 44 24 1c 48 89 44 24 1c d9 5c 24 2c 0f 85 81 fc ff ff')
    # Both a reserve backing store and an auxiliary allocation use this capacity.
    exact(0x53CF26, '8b 35 30 d0 96 00 69 f6 00 48 03 00 6a 20 56')
    call(0x53CF47, 0x753960)
    exact(0x5421C3, '8b 4e 24 03 c8 83 f9 60 0f 8f 92 00 00 00')
    exact(0x542213, '69 c9 90 01 00 00 83 c1 04 51')
    call(0x542222, 0x753790)
    # Special-mode save, temporary capacity 11 and bounded restore.
    exact(0x46D790, 'a1 2c d0 96 00 a3 50 82 96 00')
    exact(0x46D7AA, 'c7 05 2c d0 96 00 0b 00 00 00')
    exact(0x46D853, 'a1 50 82 96 00')
    exact(0x46D888, '83 f8 60 7e 05 b8 60 00 00 00 a3 2c d0 96 00')
    exact(0x46FDBA, '8b 15 30 d0 96 00 b8 0b 00 00 00 2b c2')
    call(0x46FDCC, 0x5421A0)
    # The low-LOD read can be overridden without changing the two pool inputs.
    exact(0x4770A7, '8b b0 cc 06 00 00')
    exact(0x4770B2, '8b b8 d0 06 00 00')
    exact(0x4770BD, '8b 90 d4 06 00 00 03 d6')
    exact(0x4770D3, '8b c7 8b ce')
    call(0x4770D7, 0x4F32C0)
    exact(0x4F32DE, '8d 14 01 83 fa 64 76 07 b8 64 00 00 00 2b c1')
    # Scene special case explicitly forces the stock 1.0; keep this unmodified.
    exact(0x54D72F, 'dd d8 d9 05 94 99 90 00')
    print('TDepthOfField identity/pass count, LOD reserve/auxiliary/restore capacity and scene override receipts PASS')


if __name__ == '__main__':
    verify(sys.argv[1])
