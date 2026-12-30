"""Native Job status ownership and two pinned executable profiles."""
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
block = profile.split('#define PSU_JOB_STATUS_GUARDS ', 1)[1].split('\n#define ', 1)[0]
guards = [(int(a, 0), bytes(int(x, 0) for x in b.split(',')))
          for a, n, b in re.findall(r'\{(0x[0-9a-f]+),(\d+),\{([^}]+)\}\}', block)]
assert len(guards) == 51 and sum(len(b) for _, b in guards) == 1088


def verify(path, online):
    pe = PE(path)
    assert hashlib.sha256(pe.data).hexdigest() == ('7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd' if online else
                                               '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32')
    if not online:
        for va, expected in guards:
            assert pe.read(va, len(expected)) == expected, hex(va)
    shift = 0xb00 if online else 0
    bar_shift = 0x8b0 if online else 0
    vt = 0x8a6fc4 if online else 0x8be20c
    tables = census(pe, code_end=pe.sections[0][0]+len(pe.sections[0][1]))
    for va, off in [(vt, 0), (vt-8, 0x88)]:
        assert any(x['vtable']==va and x['name']=='.?AVTStatusDispJob@@' and x['subobject_offset']==off for x in tables)
    assert [pe.u32(vt+i) for i in (4,8,16,0x154,0x158)] == [0x5b6a90+shift,0x5af6e0 if online else 0x5aeb70,0x5af6f0 if online else 0x5aeb80,0x5b6dd0+shift,0x5b78b0+shift]
    cast = 0x766f20 if online else 0x785690
    edges = [(0x5b6b1a+shift,0x493760 if online else 0x493660), (0x5b6b5e+shift,cast),
             (0x5b6ddf+shift,0x5b71d0+shift),(0x5b6de8+shift,0x5b6df0+shift),
             (0x5b78c1+shift,0x5b7cd0+shift),(0x5b78c8+shift,0x5b78d0+shift),
             (0x5b78ef+shift,cast),(0x5b7cf8+shift,cast),(0x5b7ac7+shift,0x575960+bar_shift)]
    edges += [(a+bar_shift,0x719450 if online else 0x71d160) for a in (0x5759e3,0x575a86,0x575b26)]
    for site,dest in edges:
        op,rel = pe.unpack('<Bi', site)
        assert op==0xe8 and site+5+rel==dest,hex(site)
    for site in (0x5b7b94,0x5b7ca3):
        assert pe.read(site+shift,2)==b'\xf3\xa5'
    for site in (0x5b7e90,0x5b7f1e,0x5b7fb3,0x5b8048,0x5b812b):
        assert pe.read(site+shift,5)==b'\xf3\xa5\xff\x40\x24'
    table = 0x8741f8 if online else 0x88b6b8
    expected = b''.join(b for a,b in guards if 0x88b6b8<=a<0x88b878)
    assert len(expected)==448 and pe.read(table,448)==expected
    assert {pe.unpack('<i',table+16*i+8)[0] for i in range(28)}==set(range(25))|{371,372,-1}
    print(f'{path.name}: Job RTTI pair, 5 slots, 12 direct edges, 7 inline copies and 448-byte icon table PASS')


verify(args.exe,False)
if args.online:
    verify(args.online,True)
