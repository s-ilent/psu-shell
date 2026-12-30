"""Native comparison-panel relationship and exact offline dependency receipts."""
from _repo import ROOT
import argparse
import hashlib
from pathlib import Path
import re
import struct
import sys
sys.path.insert(0, str(ROOT/'research/aoti-offline'))
from extract_rtti import PE, census

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--exe', type=Path, required=True)
parser.add_argument('--online', type=Path)
args = parser.parse_args()
profile = (ROOT/'profiles/aoti_offline.h').read_text()
block = profile.split('#define PSU_COMPARE_GUARDS ', 1)[1].split('\n#define ', 1)[0]
guards = [(int(a, 0), bytes(int(x, 0) for x in b.split(',')))
          for a, n, b in re.findall(r'\{(0x[0-9a-f]+),(\d+),\{([^}]+)\}\}', block)]
assert len(guards) == 36 and sum(len(b) for _, b in guards) == 698


def verify(path, online):
    pe = PE(path)
    assert hashlib.sha256(pe.data).hexdigest() == ('7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd' if online else
                                               '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32')
    if not online:
        for va, expected in guards:
            assert pe.read(va, len(expected)) == expected, hex(va)
    child, item, equip, update, text, draw, setter, edge, factory = (
        (0x8a6db4,0x8a6ab4,0x8a690c,0x5b69f0,0x5b6c00,0x574010,0x5733b0,0x564480,0x5b67a0) if online else
        (0x8bdffc,0x8bdcfc,0x8bdb54,0x5b5ef0,0x5b6100,0x573780,0x572b20,0x563b60,0x5b5ca0))
    tables = census(pe, code_end=pe.sections[0][0]+len(pe.sections[0][1]))
    for vt,name in [(child,'TWindowCompareItem'),(item,'TStatusDispItem'),(equip,'TStatusDispEquip')]:
        for a,off in [(vt,0),(vt-8,0x88)]:
            assert any(x['vtable']==a and x['name']=='.?AV'+name+'@@' and x['subobject_offset']==off for x in tables)
    assert [pe.u32(child+i) for i in (4,8,16,0x54)] == [update,text,draw,setter]
    for vt in (item,equip):
        assert pe.u32(vt+0x60)==edge
        assert [pe.u32(vt+i) for i in (4,8,16)] == ([0x5b47c0,0x5af6e0,0x5af6f0] if online else [0x5b3cc0,0x5aeb70,0x5aeb80])
    edges = [(update+0x48,update+0x70),(update+0x5e,0x493760 if online else 0x493660),
             (text+0xd9,0x766f20 if online else 0x785690),(text+0x1c4,0x567bc0 if online else 0x5672a0)]
    for site,target in edges:
        op,rel=pe.unpack('<Bi',site);assert op==0xe8 and site+5+rel==target,hex(site)
    assert pe.read(update+0xda,3)==bytes.fromhex('ff5260')
    assert pe.read(update+0xe6,3)==bytes.fromhex('ff5254')
    assert pe.read(text+0x228,1)==b'\xc3'
    assert pe.read(edge,29)==bytes.fromhex('83ec108b41388b513c890424d90424d84140578d7c240c89542408d805')
    start,code=pe.sections[0]
    calls=[start+m.start() for m in re.finditer(b'\xe8',code) if m.start()+5<=len(code) and
           start+m.start()+5+struct.unpack_from('<i',code,m.start()+1)[0]==factory]
    assert calls==([0x57accb,0x57ba2e,0x57bca3,0x66c59a,0x67126b,0x671a1f,0x6c47f4] if online else
                   [0x57a3cb,0x57b126,0x57b39b,0x66b7ca,0x67051b,0x670cc7,0x6c37a4])
    print(f'{path.name}: 3 RTTI classes and secondary tables, 12 slots, 4 direct and 2 virtual edges, 7 factory direct callers PASS')


verify(args.exe,False)
if args.online:
    verify(args.online,True)
