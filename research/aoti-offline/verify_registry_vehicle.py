"""Pinned executable receipts for vehicle effect dimensions and shared object registry.

No patching or native execution. Raw operand census is checked against the
previously decoded absolute-address instruction sites (not indirect aliases).
"""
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

    def call(va, target):
        op, rel = struct.unpack('<Bi', read(va, 5))
        assert op == 0xe8 and va + 5 + rel == target, hex(va)

    # Vehicle owner, embedded handle grid and the 6x8 address calculation.
    exact(0x55f6b5, '68 c0 01 00 00')
    call(0x55f6ba, 0x762820)
    call(0x55f6e7, 0x55f750)
    exact(0x55f6f1, 'a3 c0 df d5 00')
    exact(0x55f752, '6a 30 53')
    call(0x55f755, 0x50c420)
    exact(0x55f769, '8d 73 38 89 8b bc 01 00 00 89 83 b8 01 00 00')
    exact(0x55f785, '8d 7e 08 c7 06 ff ff ff ff c7 46 04 ff ff ff ff b9 5e 00 00 00 f3 a5')
    assert 0x38 + 6*8*8 == 0x1b8 and 0x1b8 + 8 == 0x1c0
    assert struct.unpack('<4I', read(0x8b5b88, 16)) == (0x55f8a0, 0x55f920, 0x55fab0, 0x55faf0)
    exact(0x55f812, '8d 77 38 c7 44 24 10 06 00 00 00 83 cd ff bb 08 00 00 00')
    exact(0x55f863, '83 c6 08 4b 75 bc ff 4c 24 10 75 b1')
    call(0x55f83e, 0x5551a0)
    call(0x55f879, 0x50c5e0)
    exact(0x55f92f, '83 f8 06 7d 3f 8b 5c 24 6c 85 db 7c 37 83 fb 08 7d 32 8d 04 c3 8b 4c c5 0c 57 8d 7c c5 08')
    exact(0x55fab8, '83 fa 06 7d 2d 8b 44 24 08 85 c0 7c 25 83 f8 08 7d 20 8d 14 d0 8b 44 d1 08 8b 4c d1 0c')
    exact(0x55fb25, '83 f9 06 0f 8d d4 00 00 00 85 c0 0f 8c cc 00 00 00 83 f8 08 0f 8d c3 00 00 00 8d 04 c8')
    exact(0x55fc10, '8b 89 bc 01 00 00 85 c9 74 15 8b 44 24 04 85 c0 7c 0d 83 f8 08 7d 08 6b c0 1c 03 c1')
    exact(0x55fc40, '8b 81 b8 01 00 00 c3')
    # Six identities feed vehicle transform lookup, eight-channel mask at caller.
    exact(0x4604b7, '33 f6')
    call(0x4604de, 0x554cd0)
    exact(0x460577, '8b c6 c1 e0 06 8d 4c 28 28')
    exact(0x460591, '46 83 fe 06 0f 82 25 ff ff ff')
    call(0x460940, 0x55f710)
    exact(0x460949, 'bb 01 00 00 00 d3 e3 0f b7 8e 24 02 00 00')
    exact(0x46095d, '8b 8e e8 01 00 00 6a 00 68 00 00 80 3f 57 51 56 8b c8 ff 12')
    # Both sorted index arrays and node pool. All share the 2048 sentinel.
    exact(0x5549b1, '68 08 10 00 00')
    call(0x5549b6, 0x753790)
    exact(0x5549c4, 'b9 00 04 00 00 b8 00 08 00 08 8b fa f3 ab')
    exact(0x5549d2, 'c7 82 00 10 00 00 00 00 00 00 c7 82 04 10 00 00 f6 0e 00 00')
    exact(0x554d8d, '66 81 f9 ff 07 7c dc')
    exact(0x554dbb, '66 c7 82 fc bf 00 00 ff 07')
    exact(0x554f63, '68 00 c0 00 00')
    call(0x554f68, 0x753790)
    call(0x554f79, 0x554d50)
    call(0x554f7e, 0x5549b0)
    exact(0x554f87, '68 04 10 00 00')
    call(0x554f8c, 0x753790)
    exact(0x554fa4, 'b8 00 08 00 08 b9 00 04 00 00 8b fa f3 ab')
    exact(0x554fb2, 'c7 82 00 10 00 00 00 00 00 00')
    # Registration rejects full count. Lookup/deletion/index query also reject
    # full count: static evidence, not a reproduced in-game saturation bug.
    exact(0x555091, '3d 00 08 00 00 89 44 24 18 0f 8d a3 00 00 00')
    exact(0x5551ca, '3d 00 08 00 00 7d 34')
    exact(0x55523e, '81 fb 00 08 00 00 7d 75')
    exact(0x5552ea, '3d 00 08 00 00 7c 07')
    # External inline reads use the same sentinel and trailing count offset.
    exact(0x4604c9, '8b 83 00 10 00 00 3d 00 08 00 00')
    exact(0x4f2de6, '8b 83 00 10 00 00 3d 00 08 00 00')
    exact(0x425496, '66 3d ff 07 0f 8f cf 01 00 00')
    # Raw little-endian VA occurrences in the pinned .text section match the
    # decoded direct operand counts. Not proof of complete indirect coverage.
    pe = struct.unpack_from('<I', image, 0x3c)[0]
    opt = pe + 24
    n = struct.unpack_from('<H', image, pe+6)[0]
    os = struct.unpack_from('<H', image, pe+20)[0]
    text = None
    for i in range(n):
        s = opt+os+i*40
        if image[s:s+8].rstrip(b'\0') == b'.text':
            size, offset = struct.unpack_from('<II', image, s+16)
            text = image[offset:offset+size]
    assert text is not None
    counts = {0xd5df74:25, 0xd5df78:10, 0xd5df7c:65, 0xd5df80:6, 0xd5df84:10}
    for va, count in counts.items():
        assert text.count(struct.pack('<I', va)) == count
    print('Vehicle 6x8 grid, two sorted registry indices, full-count gates and 116 direct operand receipts PASS')


if __name__ == '__main__':
    verify(sys.argv[1])
