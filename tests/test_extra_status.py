"""Pinned native receipts for the two additional status owners (online is research only)."""
from _repo import ROOT
import argparse
import hashlib
from pathlib import Path
import re
import sys

sys.path.insert(0, str(ROOT/'research/aoti-offline'))
from extract_rtti import PE, census

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--exe', type=Path, required=True)
parser.add_argument('--online', type=Path)
args = parser.parse_args()
profile = (ROOT/'profiles/aoti_offline.h').read_text()
block = profile.split('#define PSU_EXTRA_STATUS_GUARDS ', 1)[1].split('\n#define ', 1)[0]
guards = []
for va, n, data in re.findall(r'\{(0x[0-9a-f]+),(\d+),\{([^}]+)\}\}', block):
    expected = bytes(int(x, 0) for x in data.split(','))
    assert len(expected) == int(n)
    guards.append((int(va, 0), expected))
assert len(guards) == 56 and sum(len(b) for _, b in guards) == 1632


def verify(path, online):
    pe = PE(path)
    assert hashlib.sha256(pe.data).hexdigest() == (
        '7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd' if online else
        '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32')
    if not online:
        for va, expected in guards:
            assert pe.read(va, len(expected)) == expected, hex(va)
    ability, right, update, text, draw = ((0x8a62e4,0x8a6794,0x5b47c0,0x5af6e0,0x5af6f0) if online else
                                           (0x8bd52c,0x8bd9dc,0x5b3cc0,0x5aeb70,0x5aeb80))
    at, ad, rt, rd, ad_end = ((0x5b0780,0x5b0a30,0x5b33d0,0x5b34e0,0x5b0bb4) if online else
                               (0x5afc10,0x5afed0,0x5b28d0,0x5b29e0,0x5b0054))
    tables = census(pe, code_end=pe.sections[0][0]+len(pe.sections[0][1]))
    for vt, name, t, d in [(ability,'TStatusDispAbility',at,ad),(right,'TStatusDispMainMenuRight',rt,rd)]:
        assert any(x['vtable'] == vt and x['name'] == '.?AV'+name+'@@' and not x['subobject_offset'] for x in tables)
        assert any(x['vtable'] == vt-8 and x['name'] == '.?AV'+name+'@@' and x['subobject_offset'] == 0x88 for x in tables)
        assert [pe.u32(vt+i) for i in (4,8,16,0x154,0x158)] == [update,text,draw,t,d]
    table = 0x8a82e0 if online else 0x8bf528
    assert pe.unpack('<13h',table) == (*range(166,177),338,339)
    enqueue = 0x5c1630 if online else 0x5c0b60
    edges = ([(0x5b4877,0x493760),(0x5b0b4d,enqueue),(0x5b0ba7,enqueue),(0x5b3563,0x5b4190),
              (0x5b3596,0x5c19b0),(0x5b083a,0x567bc0),(0x5b345f,0x5b6500),(0x5b34d0,0x5b6500)] if online else
             [(0x5b3d77,0x493660),(0x5affed,enqueue),(0x5b0047,enqueue),(0x5b2a63,0x5b3690),
              (0x5b2a96,0x5c0ee0),(0x5afcca,0x5672a0),(0x5b295f,0x5b5a00),(0x5b29d0,0x5b5a00)])
    for site, dest in edges:
        op, rel = pe.unpack('<Bi',site)
        assert op == 0xe8 and site+5+rel == dest, hex(site)
    body = pe.read(ad,ad_end-ad)
    assert body.count(b'\x0f\xb6\x8b\x7e\x02\x00\x00\x81\xc1\x98\x00\x00\x00') == 1
    assert body.count(b'\xc7\x44\x24\x08\x34\x00\x00\x00') == 1
    assert body.count(b'\x0f\xbf\x04\x45'+table.to_bytes(4,'little')) == 1
    assert body[-1] == 0xc3
    print(f'{path.name}: two RTTI owners/secondary tables, ten slots, 13 icon IDs and eight edges PASS')


verify(args.exe,False)
if args.online:
    verify(args.online,True)
