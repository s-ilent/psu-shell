"""Pinned native shadow lifecycle and exact border-geometry receipts.

Read only. Validates source instruction spans and reconstructs every stack
vertex field from the original x86 store encodings, without executing the game.
"""
# Shared repository tools; keep local helper precedence.
import sys as _tools_sys
from pathlib import Path as _ToolsPath
_tools_sys.path.append(str(_ToolsPath(__file__).resolve().parents[2] / 'tools'))
import hashlib
from pathlib import Path
import re
import struct
import sys
from zipfile import ZipFile

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1]))
from verify_settings_native import mapped, OFF_SHA

# Each row gives five instruction offsets relative to 0x5D0AE2, in
# DrawPrimitiveUP vertex order: x, y, z, rhw, diffuse. Stores may be reordered.
STORES = (
    (38, 46, 54, 62, 70), (74, 82, 90, 98, 106),
    (110, 118, 122, 130, 138), (142, 150, 158, 166, 174),
    (178, 186, 193, 204, 215), (222, 233, 240, 251, 262),
    (269, 280, 291, 302, 313), (320, 327, 338, 349, 360),
    (367, 378, 389, 400, 411), (418, 425, 436, 447, 458),
    (465, 476, 487, 498, 509), (516, 523, 534, 545, 556),
    (563, 21, 574, 585, 596), (603, 31, 614, 625, 680),
    (687, 698, 709, 720, 731), (738, 641, 749, 760, 771),
    (778, 789, 800, 811, 822), (829, 840, 851, 862, 873),
    (650, 880, 891, 902, 913), (920, 931, 942, 953, 964),
    (661, 971, 982, 993, 1004), (1011, 1022, 1033, 1044, 1055),
    (669, 1062, 1073, 1084, 1095), (1102, 1113, 1124, 1135, 1146),
)
SPANS = (
    (0x5D01E0, 0x1AC, 'ee4e0925d3b90d4d79c7045d5820c1a09b191a1f8dec0e2145fe3e4355c24212'),
    (0x5D0390, 0x60, '51eaac61bc7b4d06ac89496b7db2612c429b7c686cefd22fc1be4292bca136ea'),
    (0x5D08B0, 0x17C, '69eb249b877c0a7194bb6ff9de10752b975db6aa4dc919258b290e16c810e154'),
    (0x5D0AE2, 0x48A, 'cec448ebdfb5899dcf378b7e11994c3cbb87f406c20a15d041969bbea2871b8e'),
    (0x5D0F6C, 0xDB, 'c0553ecea987e5c52f9fc2a2a47fabf96e33e149401dd10a2ab65652c605493a'),
    (0x734A20, 0xAC, '3e0105288a69b0952153c55cabb8252649c74a057879b920e5c672708c4c4ce2'),
    (0x734ED0, 0x47, '42a7f5ffda4eaa75ba4fe7dfae4cbb2f535974206e7efe281119ec7ddaf028a4'),
)


def verify(archive):
    with ZipFile(archive) as z:
        image = z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(image).hexdigest() == OFF_SHA
    read = mapped(image)
    for va, size, digest in SPANS:
        assert hashlib.sha256(read(va, size)).hexdigest() == digest, hex(va)

    def exact(va, code):
        b = bytes.fromhex(code)
        assert read(va, len(b)) == b, hex(va)

    def call(va, target):
        op, rel = struct.unpack('<Bi', read(va, 5))
        assert op == 0xe8 and va + 5 + rel == target, hex(va)

    def word(va):
        return struct.unpack('<I', read(va, 4))[0]

    call(0x477021, 0x5D01E0)
    call(0x47725E, 0x5D0390)
    call(0x4F342A, 0x5D08B0)
    call(0x4F3439, 0x5D0A30)
    # The original path checks texture non-null, then publishes before checking
    # depth/surface HRESULTs. The prototype only accepts a complete stock triple.
    exact(0x5D032C, 'ff 50 5c')
    exact(0x5D0339, 'a1 00 e9 d5 00 85 c0 5e 5b 0f 84 3c ff ff ff')
    exact(0x5D0367, 'ff 52 74 a1 00 e9 d5 00 85 c0 74 12')
    exact(0x5D0375, '68 fc e8 d5 00 6a 00 50 a3 40 da d5 00 ff 51 48 b0 01')
    exact(0x5D09B4, 'b8 00 04 00 00 89 44 24 18 89 44 24 1c')
    exact(0x5D0AE2, 'd9 05 30 9e 90 00 a1 ac c3 9a 00 d8 25 ac c3 9a 00 8b c8 8b d0')
    assert word(0x909E30) == 0x44800000 and word(0x9AC3AC) == 0x3f800000
    exact(0x5D0AFE, '83 c4 0c')
    exact(0x5D0D5E, 'a1 e0 d9 d6 00')
    exact(0x5D0D6A, '6a 14')
    exact(0x5D0D73, '8d 54 24 30')
    exact(0x5D0D7E, '52')
    exact(0x5D0D86, '6a 08 6a 04')
    exact(0x5D0F63, '8b 08 50 ff 91 4c 01 00 00')

    # Decode stores to ESP-relative locations. Track the known stack changes
    # in the span, and symbolically evaluate just the source registers/FPU.
    def decode(offset):
        va = 0x5D0AE2 + offset
        b = read(va, 11)
        shift = -12 if va < 0x5D0AFE else -4 if 0x5D0D6A < va < 0x5D0D7E else -8 if 0x5D0D7E < va < 0x5D0D86 else -16 if va > 0x5D0D88 else 0
        assert b[2] == 0x24
        mode = b[1] >> 6
        assert mode in (1, 2) and b[1] & 7 == 4
        end = 4 if mode == 1 else 7
        disp = struct.unpack('<b' if mode == 1 else '<i', b[3:end])[0]
        if b[0] == 0xc7:
            assert b[1] & 0x38 == 0
            value = struct.unpack_from('<I', b, end)[0]
        elif b[0] == 0x89:
            # EAX/ECX/EDX all initially contain the 1.0 border; EAX later
            # becomes the device, but no later vertex store uses EAX.
            reg = (b[1] >> 3) & 7
            assert reg in (0, 1, 2, 6)
            assert reg != 0 or va < 0x5D0D5E
            value = 0xffffffff if reg == 6 else 0x3f800000
        elif b[0] == 0xd9:
            assert b[1] & 0x38 in (0x10, 0x18)
            value = 0x447fc000  # 1024 - 1 = 1023
        else:
            raise AssertionError(hex(va))
        return disp + shift, value

    codes = {0: 0, 0x3f800000: 1, 0x447fc000: 2, 0x44800000: 3}
    xy = []
    for i, stores in enumerate(STORES):
        values = []
        for field, offset in enumerate(stores):
            dest, value = decode(offset)
            assert dest == 0x2c + i*20 + field*4, (i, field, dest)
            values.append(value)
        assert values[2:] == [0xbf800000, 0x3f800000, 0xffffffff]
        xy.append(tuple(codes[v] for v in values[:2]))
    header = (HERE/'shadow_capacity.h').read_text()
    table = header.split('sc_border_xy[24][2]={', 1)[1].split('};', 1)[0]
    assert xy == [tuple(map(int, m)) for m in re.findall(r'\{(\d),(\d)\}', table)]
    # Initial material callback is a no-op. The 1/1024 value alone is NOT
    # proof of a shadow sampling register or of any shader's use of the value.
    exact(0x734EEE, 'c7 05 90 eb a5 00 10 93 5e 00')
    exact(0x5E9310, 'c3')
    exact(0x734AA9, 'c7 05 8c cd d6 00 00 00 80 3a')
    print('Native shadow: 7 instruction spans, 4 call edges, 120 vertex fields, one-texel border and initial material callback PASS')


if __name__ == '__main__':
    verify(sys.argv[1])
