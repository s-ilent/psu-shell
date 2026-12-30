"""Verify original keyboard configuration and general setting boundaries."""
# Shared repository tools; keep local helper precedence.
import sys as _tools_sys
from pathlib import Path as _ToolsPath
_tools_sys.path.append(str(_ToolsPath(__file__).resolve().parents[2] / 'tools'))
import csv
import hashlib
from pathlib import Path
import struct
import sys
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
from verify_settings_native import mapped, OFF_SHA

OPTION_SHA = '092c0c9d85681ac740534b83f1b67ebdcfa0230aed32a796c53603e1ec62de9f'
ONLINE_SHA = '571f3ca2780d10561cb787b4a74dc610114e5167b310c2fc9474044acd32e8dc'


def verify(archive, schema_path):
    with ZipFile(archive) as z:
        images = [z.read(n) for n in ('PsuIlluminusOff.exe', 'option.exe', 'online.exe')]
    assert [hashlib.sha256(b).hexdigest() for b in images] == [OFF_SHA, OPTION_SHA, ONLINE_SHA]
    game, opt, online = map(mapped, images)

    def u32(read, a):
        return struct.unpack('<I', read(a, 4))[0]

    def text(read, a):
        return read(a, 64).split(b'\0', 1)[0].decode('ascii')

    def exact(read, a, hexcode):
        expected = bytes.fromhex(hexcode)
        assert read(a, len(expected)) == expected, hex(a)

    def call(read, a, target):
        op, rel = struct.unpack('<Bi', read(a, 5))
        assert op == 0xe8 and a + 5 + rel == target, hex(a)

    assert u32(opt, 0x49edd4) == 120 and u32(opt, 0x49f300) == 30
    tokens = []
    for i in range(120):
        assert u32(opt, 0x49ea14 + i*8) == u32(game, 0x8870f8 + i*8) == i
        t = text(opt, u32(opt, 0x49ea18 + i*8))
        assert t == text(game, u32(game, 0x8870fc + i*8))
        tokens.append(t)
    assert len(set(tokens)) == 120 and tokens[0] == ''
    with open(schema_path, encoding='utf-8') as f:
        schema = {r[2]: r for r in csv.reader(f, delimiter='\t') if r[1] == 'keyboard'}
    assert len(schema) == 30
    native = {}
    for i in range(31):
        row = struct.unpack('<10I', game(0x96add8 + i*40, 40))
        native[text(game, row[3])] = row
    assert len(native) == 31
    assert set(native) - set(schema) == {'PL_VEHICLE_ATK'}
    assert native['PL_VEHICLE_ATK'][2] == 0 and native['PL_VEHICLE_ATK'][4:] == (0xffffffff,)*6
    rows = []
    for i in range(30):
        addr = 0x49edd8 + i*44
        row = struct.unpack('<11I', opt(addr, 44))
        key = text(opt, row[4])
        n = native[key]
        assert row[3] == n[2] and tokens[row[3]] == schema[key][5]
        assert {s.split('=', 1)[0] for s in schema[key][4].split(';')} == set(tokens)
        slots = lambda v: ','.join(str(x) for x in v if x != 0xffffffff)
        rows.append((key, tokens[row[3]], f'0x{addr:08X}', slots(row[5:]), slots(n[4:])))
    assert len({row[0] for row in rows}) == 30
    assert sum(row[3] != row[4] for row in rows) == 20
    for a, b in [(0x40ab1d, 'bb d8 ed 49 00'), (0x40ab78, 'ff 57 04'),
                 (0x40abac, '83 c3 2c'), (0x40abe1, 'bb e4 ed 49 00'),
                 (0x40ac48, 'ff 17'), (0x40ac8a, '89 43 f4'),
                 (0x40acfc, '33 d2 b8 e4 ed 49 00'), (0x40ad05, '8b 08 89 48 f8'),
                 (0x40accd, '8b 08 89 48 04'), (0x40ace9, '8b 08 89 48 fc')]:
        exact(opt, a, b)
    for a, t in [(0x4062ca, 0x40abcc), (0x40736d, 0x40ab08),
                 (0x40a1ab, 0x40acfc), (0x40ac84, 0x40aa48)]:
        call(opt, a, t)
    # Native mouse and log lifecycle, with API/storage boundaries.
    for a, b in [(0x5cb787, '39 58 14 0f 95 c1 88 4e 0a'),
                 (0x52de22, 'a0 f6 3a 9a 00 84 c0'),
                 (0x52de31, '0f 84 10 04 00 00'),
                 (0x52df18, 'a8 01'), (0x53ca85, 'a0 f6 3a 9a 00 84 c0'),
                 (0x53ca97, 'a8 02'), (0x7631b3, 'a1 74 c8 a6 00'),
                 (0x7631c3, 'a1 8c c8 a6 00'), (0x469ccc, '8b 48 0c 85 c9'),
                 (0x469cd1, '0f 84 df 00 00 00'), (0x469d0e, 'a3 64 33 d5 00'),
                 (0x469d45, 'a3 60 33 d5 00'), (0x469d7c, 'a3 5c 33 d5 00'),
                 (0x469db1, 'a3 58 33 d5 00'), (0x759d46, '05 20 02 00 00'),
                 (0x759d79, '0f b6 42 68'), (0x759cc1, '3b 51 60'),
                 (0x501245, '66 3d 0a 00 74 06')]:
        exact(game, a, b)
    for a, t in [(0x52c9af, 0x52de10), (0x52df13, 0x7631c0),
                 (0x52df33, 0x5485b0), (0x52df44, 0x5485f0),
                 (0x53ca92, 0x7631b0), (0x53cac9, 0x4bb7c0),
                 (0x469865, 0x469cb0), (0x469bb2, 0x469e60),
                 (0x469cfc, 0x759b00), (0x469d36, 0x759b00),
                 (0x469d6d, 0x759b00), (0x469da4, 0x759b00),
                 (0x469ee7, 0x759b60), (0x469f07, 0x759b60),
                 (0x469f27, 0x759b60), (0x469f47, 0x759b60),
                 (0x759dc6, 0x7e8f2f), (0x759d12, 0x7ec9d6),
                 (0x75a0e2, 0x759c90)]:
        call(game, a, t)
    for a, t in [(0x8a3110, 'ActionLog'), (0x8a3108, 'ChatLog'),
                 (0x8a3100, 'MailLog'), (0x8a30f4, 'CasinoLog'),
                 (0x859060, '%s%s_%04d%02d%02d.txt'), (0x85905c, 'at'),
                 (0x8bfd78, '%02d:%02d:%02d')]:
        assert text(game, a) == t
    # Launcher language read and generic INI methods, not proof of app writes.
    assert text(online, 0x47f323) == 'LANGUAGE' and text(online, 0x47f31c) == 'system'
    for a, b in [(0x401abd, 'ff 16'), (0x47df14, 'ff 25 18 c3 48 00'),
                 (0x47e094, 'ff 25 18 c4 48 00')]:
        exact(online, a, b)
    for a, t in [(0x402719, 0x401a0c), (0x449728, 0x47df14),
                 (0x449779, 0x47e094), (0x449b26, 0x47e094),
                 (0x449b80, 0x47e094), (0x449b9e, 0x47e094)]:
        call(online, a, t)
    print('key\tdefault\toption_record\toption_context_slots\tgame_context_slots')
    for row in rows:
        print(*row, sep='\t')
    print('General settings: 30 keyboard defaults, 120 shared tokens, 20 contextual differences, mouse/log/launcher receipts PASS', file=sys.stderr)


if __name__ == '__main__':
    verify(sys.argv[1], ROOT / 'settings/settings.tsv')
