"""Read-only receipts for the model resource ID boundary at ordinal 96."""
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

    def call(va, target):
        op, rel = struct.unpack('<Bi', read(va, 5))
        assert op == 0xe8 and va + 5 + rel == target, hex(va)

    # Shared resources are initialized before model use, with explicit IDs.
    assert struct.unpack('<3I', read(0x88a7f8, 12)) == (0x429, 0x42a, 0xba7)
    exact(0x534e40, '68 2f 0c 00 00 68 29 04 00 00')
    call(0x534e5e, 0x4f7880)
    exact(0x534e63, '68 2f 0c 00 00 68 2a 04 00 00')
    call(0x534e72, 0x4f7880)
    exact(0x544178, '8b b3 f8 a7 88 00 81 fe 29 04 00 00 7c 37 81 fe 2a 04 00 00')
    call(0x5441b5, 0x4f6970)
    exact(0x4f6973, 'a1 28 33 d5 00')
    exact(0x4f699a, '8b 00 8b 04 b0 85 c0 74 07 ff 40 20')
    # Model ordinal IDs and corresponding release loops index the same registry.
    exact(0x535c1b, '8b c6 6b c0 0b 83 c0 09')
    exact(0x535c53, '8b c6 6b c0 0b 83 c0 0a')
    exact(0x540940, '8b 87 ac 00 00 00')
    exact(0x540951, '6b c0 0b 8d 74 28 09')
    exact(0x540958, '8b 0d 28 33 d5 00')
    exact(0x540977, '8b 11 8b 3c b2')
    exact(0x540c20, '8b 80 ac 00 00 00')
    exact(0x540c31, '6b c0 0b 8d 44 38 09')
    exact(0x540c0b, '8b 15 28 33 d5 00')
    exact(0x540c51, '8b 0a 8b 34 81')
    exact(0x540c8e, '47 83 ff 0b 7c 83')
    stock = {11*i + 9 + j for i in range(96) for j in range(11)}
    expanded = {11*i + 9 + j for i in range(120) for j in range(11)}
    reserved = {0x429, 0x42a, 0xba7}
    assert not stock & reserved
    assert expanded & reserved == {0x429, 0x42a}
    assert 11*95+19 == 0x428 and 11*96+9 == 0x429
    print('Model resource namespace: original registry/ordinal/release receipts PASS; 120 slots overlap reserved 0x429 and 0x42A')


if __name__ == '__main__':
    verify(sys.argv[1])
