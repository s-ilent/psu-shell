"""Verify the pinned native graphics configuration consumer receipts.

Read-only; run from any directory with the original supplied executable ZIP.
Instruction signatures establish topology and constants, not runtime coverage.
"""
# Shared repository tools; keep local helper precedence.
import sys as _tools_sys
from pathlib import Path as _ToolsPath
_tools_sys.path.append(str(_ToolsPath(__file__).resolve().parents[2] / 'tools'))
import csv
import hashlib
import math
from pathlib import Path
import struct
import sys
from zipfile import ZipFile

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent.parent))
from verify_settings_native import mapped, OFF_SHA


def verify(archive):
    with ZipFile(archive) as z:
        off = z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(off).hexdigest() == OFF_SHA
    read = mapped(off)

    def exact(va, hex_bytes):
        expected = bytes.fromhex(hex_bytes)
        assert read(va, len(expected)) == expected, f'Instruction receipt {va:08X}'

    def floats(va, value):
        assert math.isclose(struct.unpack('<f', read(va, 4))[0], value, rel_tol=1e-6), hex(va)

    with (HERE / 'settings-calls.tsv').open(newline='') as f:
        calls = list(csv.DictReader(f, delimiter='\t'))
    assert len(calls) == 28
    for row in calls:
        site, target = int(row['site'], 16), int(row['target'], 16)
        op, disp = struct.unpack('<Bi', read(site, 5))
        assert op == 0xe8 and site + 5 + disp == target, row

    exact(0x758530, '55 8b ec b8 b8 aa a6 00 5d c3')
    exact(0x758513, '68 0c 09 00 00 6a 00 68 b8 aa a6 00')
    exact(0x476E0C, 'be ec 3a 9a 00')
    with (HERE / 'settings-consumers.tsv').open(newline='') as f:
        rows = list(csv.DictReader(f, delimiter='\t'))
    assert len(rows) == 18 and len({r['key'] for r in rows}) == 18
    for row in rows:
        site, offset = int(row['read_site'], 16), int(row['config_offset'], 16)
        op, modrm, disp = struct.unpack('<BBI', read(site, 6))
        assert op in (0x8b, 0x39) and modrm & 0xc7 == 0x80 and disp == offset, row
        assert 0x6a0 <= offset <= 0x6e8 and offset % 4 == 0
    # Tie downstream absolute reads to their named runtime fields.
    by_key = {row['key']: row for row in rows}
    for key, va, prefix in [('LOW_TEX', 0x4A5FEC, '8b 15 '),
                            ('CLIPPING_SCENE', 0x534E7C, 'a1 '),
                            ('CLIPPING_OBJECT', 0x514512, 'a1 '),
                            ('CLIPPING_ENEMY', 0x61FFF0, '8b 15 ')]:
        row = by_key[key]
        address = int(row['runtime_owner'], 16) + int(row['runtime_offset'], 16)
        exact(va, prefix + struct.pack('<I', address).hex())
    # Shared translation: reversed RATE, identity of ordinary 0..2 tiers.
    exact(0x5CB572, 'bf 02 00 00 00 bd 01 00 00 00')
    exact(0x5CB56C, '33 db')
    exact(0x5CB636, '2b c3 74 10 48 74 08 48 75 0a 89 5e 0c eb 08 89 6e 0c eb 03 89 7e 0c')
    for site, dest in [(0x5CB658, 0x14), (0x5CB67A, 0x18), (0x5CB69C, 0x1c),
                       (0x5CB6BE, 0x20), (0x5CB6E0, 0x24), (0x5CB71C, 0x2c)]:
        exact(site, f'2b c3 74 10 48 74 08 48 75 0a 89 7e {dest:02x} eb 08 89 6e {dest:02x} eb 03 89 5e {dest:02x}')
    exact(0x5CB621, '3b c3 89 46 10 75 03 89 7e 10')
    exact(0x5CB702, '2b c3 74 08 48 75 05 89 6e 28 eb 03 89 5e 28')
    exact(0x5CB73E, '0f 95 c2 88 56 03')
    exact(0x5CB76B, '0f 95 c2 88 56 08')
    exact(0x5CB77C, '0f 95 c0 88 46 09')
    # RATE scalar and draw-distance constants and case selection.
    exact(0x49AF50, '8b 40 0c 83 e8 00 74 11 48 74 07')
    exact(0x49AF5B, 'd9 05 94 99 90 00 c3 d9 05 78 9c 90 00 c3 d9 05 74 9c 90 00 c3')
    for va, value in [(0x909994, 1.), (0x909C78, .66), (0x909C74, .33),
                      (0x909AA4, .85), (0x9099B0, .7), (0x909A8C, 1500.),
                      (0x96EE5C, 400.), (0x96EE60, .875), (0x96EE64, .125)]:
        floats(va, value)
    exact(0x534E7C, 'a1 04 3b 9a 00 83 c4 10 83 e8 00 74 2d 48 74 15')
    for va, constant in [(0x534E8C, 0x909994), (0x534EA1, 0x909AA4), (0x534EB6, 0x9099B0)]:
        exact(va, 'd9 05 ' + struct.pack('<I', constant).hex() + ' b0 01 d8 0d 8c 9a 90 00 d9 1d 18 d0 96 00 c3')
    exact(0x514512, 'a1 08 3b 9a 00')
    for va, value in [(0x514526, 1.), (0x51452F, .85), (0x514538, .7)]:
        exact(va, 'c7 04 24 ' + struct.pack('<f', value).hex())
    exact(0x514543, 'ff 92 58 01 00 00 d8 0c 24')
    exact(0x61FFF0, '8b 15 0c 3b 9a 00 2b d3 74 13 4a 74 08')
    exact(0x61FFFD, 'd9 05 94 99 90 00 eb 0e d9 05 a4 9a 90 00 eb 06 d9 05 b0 99 90 00 d8 0d 5c ee 96 00')
    exact(0x620024, 'd8 48 fc d9 59 fc 7c c4')
    # Native frame divisor and four-way cadence table.
    exact(0x76EE70, '8b c8 b8 3c 00 00 00 99 f7 b9 a4 06 00 00')
    exact(0x5ED726, 'ff 24 85 b8 d7 5e 00')
    assert struct.unpack('<4I', read(0x5ED7B8, 16)) == (0x5ED72D, 0x5ED734, 0x5ED745, 0x5ED74C)
    for va, value in [(0x5ED72D, 60), (0x5ED745, 20), (0x5ED74C, 15)]:
        exact(va, 'b8 ' + struct.pack('<I', value).hex())
    exact(0x5ED739, 'f6 d8 1b c0 83 e0 fb 83 c0 1e')
    # Count propagation, clamps, allocation stride, list budget and reserve.
    exact(0x4770C3, '03 d6 8b c2')
    exact(0x4770CC, '8b c2')
    exact(0x4770D3, '8b c7 8b ce')
    exact(0x5424DA, '83 f8 06 7d 0b b8 06 00 00 00 a3 2c d0 96 00 c3 83 f8 60 7e 05 b8 60 00 00 00 a3 2c d0 96 00 c3')
    exact(0x54250A, '83 f8 06 7d 05 b8 06 00 00 00 a3 30 d0 96 00 c3')
    exact(0x542879, 'a1 2c d0 96 00 8d 0c 40 c1 e1 02 6a 20 51 89 1f 89 47 04')
    exact(0x4F32C0, '83 f9 06 7d 07 b9 06 00 00 00 eb 0a 83 f9 40 7e 05 b9 40 00 00 00 85 c0 7d 04 33 c0 eb 0f 8d 14 01 83 fa 64 76 07 b8 64 00 00 00 2b c1 89 0d 5c bd 96 00 a3 60 bd 96 00')
    exact(0x4F31E4, '3b d7 8b 00 7d 0d 8b 68 10 83 c0 10 42 85 ed 75 ef')
    exact(0x46C174, 'a1 2c d0 96 00 2b 05 30 d0 96 00 50')
    # Native texture mode selects flags, not a proven conversion algorithm.
    exact(0x4A5FEC, '8b 15 00 3b 9a 00')
    exact(0x77411C, 'c7 45 d8 00 00 00 00 83 7d 10 00 75 02 eb 1c 83 7d 10 01 75 09 c7 45 d8 00 80 00 00 eb 0d 83 7d 10 02 75 07 c7 45 d8 00 80 00 00')
    exact(0x77414B, '8b 55 d8 83 ca 01 52')
    # Shadow setup bypass and three copied object fields.
    exact(0x5D020A, '8b 88 e0 06 00 00 85 c9 74 70')
    exact(0x5D04E9, '8b 88 e0 06 00 00 89 8e 88 00 00 00 8b 90 e4 06 00 00 89 96 8c 00 00 00 8b 80 e8 06 00 00 89 86 90 00 00 00')
    print(f'Native settings: {len(rows)} field consumers, {len(calls)} call edges, tier constants, cadence table, LOD limits, texture flags and shadow gate PASS')


if __name__ == '__main__':
    verify(sys.argv[1])
