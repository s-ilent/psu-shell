"""Pinned AOTI shadow resource lifetime and RTTI owner receipts."""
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

SPANS = '''shadow_create 005d01e0 428 ee4e0925d3b90d4d79c7045d5820c1a09b191a1f8dec0e2145fe3e4355c24212
shadow_release 005d0390 96 51eaac61bc7b4d06ac89496b7db2612c429b7c686cefd22fc1be4292bca136ea
shadow_constructor 005d0470 178 0a8256e2d6fb4e6eb3dcb95991bca1c7f7920006c6422e5b18ff48f9d781316f
shadow_begin 005d08b0 380 69eb249b877c0a7194bb6ff9de10752b975db6aa4dc919258b290e16c810e154
shadow_restore 005d0fb6 146 1120b1e35d3d73d01b470a19c1ecf361fc715f8f642c56ee73829e9e2c132f12
shadow_dispatch 004f3400 62 8d1348298c4cdc61cb946a167c730caa6c71f8aa70517b4dd5540a7d65dfc08c
object_gate 00512bd0 98 f24820a7556cd7c05c90417bec2dd138308470dcada4329eb662a482e60d83e5
player_gate 0051c3f0 90 73eb009e03dbf22a0815ee3411e3acffda0856b4bdfcafad19422fd58a6de897
party_member 00504c30 55 b606fbc0fbddb34642374c1558d1c55f53a9c5c83904eda7658c80d12b32330b
party_create 00502b90 100 0ee32b12fdabca28a91048ab64a8b61e8b362338af4897e703f8f11131950ce5
party_init 00502a23 29 7fe717c1cc044b7ae5a04b65e0cbee91732beb26a89abd4e5147fbc0e5aa86da
party_vtable 00502967 6 f27b5883d4e75f118dea12edad2b09ef6944dc9c73866ce4b211fee7bd28d89e
enemy_owner 00620a60 31 8320860d8011712cbe3e5235c4c992e59f9c232eda2ae909c0b06e1576301f97
enemy_gate 00623040 85 b7a7be2c99dcef622e80a07259fc2ce863e1f91ff2fa5a779287491a7fe0303d
aa_copy 005cb716 29 dd9ee229235f84e9696de586ff8c868b7118dac4da67ab6a71ae7b1a3dcc12b0
aa_clamp 00759641 109 8576df8ae8fb863bc4c06dda48c0df456e1807b7c8b45efc95672fce9bbb63f5'''
CALLS = [(0x477021,0x5d01e0),(0x47725e,0x5d0390),(0x4f340e,0x5d05d0),
         (0x4f342a,0x5d08b0),(0x4f3434,0x553cb0),(0x4f3439,0x5d0a30),
         (0x5d04e0,0x758530),(0x512bf2,0x5d05d0),(0x512c03,0x6cbe90),
         (0x51c3f0,0x5d05d0),(0x51c40d,0x504c30),(0x502bc0,0x502950),
         (0x502a32,0x502800),(0x620a6d,0x623040),(0x623048,0x5d05d0)]
OBJECT_TABLES = '''882f74 897de4 89890c 898af4 898cdc 898ebc 8999a4 899b84 899d64 899f4c
89a134 89a31c 89a504 89a73c 89a93c 89ab24 89ad04 89af1c 89b104 89b2ec
89b4d4 89b6bc 89b8a4 89ba8c 89bc7c 89be64 89c04c 89c23c 89c42c 89c614
89c804 89c9f4 89cbdc 89d354 89d644 89d884 89dac4 89de94 89e07c 89e264
8b2d34 8b32dc 8e9104 8e93b4 8e959c 8e980c 8ec54c 8ec734 8ec98c'''
OTHER_TABLES = [(0x8b365c,'TPlayer',4,0x51b3b0),(0x8b3bdc,'TPlayerPad',4,0x51b3b0),
                (0x8b3f94,'TPlayerSender',4,0x51b3b0),(0x8c65d4,'TApc',4,0x51b3b0),
                (0x8c8e3c,'TEnemyComponent',5,0x620a60),(0x8b4dd0,'TLandDisplayerTask',3,0x54e610),
                (0x8c2aec,'TShadowMap',0,0x5d0530),(0x8b2a58,'TPartyClient',0,0x502b40)]


def verify(archive):
    with ZipFile(archive) as z:
        image = z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(image).hexdigest() == OFF_SHA
    read = mapped(image)
    def u32(a):
        return struct.unpack('<I', read(a,4))[0]
    def name(v):
        col = u32(v-4)
        sig, off, cd, td, hierarchy = struct.unpack('<5I', read(col,20))
        assert sig == off == cd == 0 and u32(hierarchy) == 0
        raw = read(td+8,100).split(b'\0')[0].decode('ascii')
        assert raw.startswith('.?AV') and raw.endswith('@@')
        return raw[4:-2]
    for line in SPANS.splitlines():
        label, va, n, sha = line.split()
        assert hashlib.sha256(read(int(va,16),int(n))).hexdigest() == sha, label
    for site, target in CALLS:
        op, rel = struct.unpack('<Bi',read(site,5))
        assert op == 0xe8 and site+5+rel == target, hex(site)
    assert struct.unpack('<3I',read(0x8c2b18,12)) == (111,114,21)
    rows = []
    for v in map(lambda s: int(s,16), OBJECT_TABLES.split()):
        assert u32(v+16) == 0x512bd0
        rows.append((name(v),v,4,0x512bd0))
    assert len(rows) == len({r[0] for r in rows}) == 49
    for v, expected, slot, fn in OTHER_TABLES:
        assert name(v) == expected and u32(v+4*slot) == fn
        if fn == 0x51b3b0:
            assert u32(v+20) == 0x51b430
        rows.append((expected,v,slot,fn))
    print('class\tvtable\tslot\ttarget')
    for owner, v, slot, fn in rows:
        print(f'{owner}\t0x{v:08X}\t{slot}\t0x{fn:08X}')
    print('Shadow owners: 16 spans, 15 calls, 57 RTTI table receipts, 3 format entries PASS',file=sys.stderr)


if __name__ == '__main__':
    verify(sys.argv[1])
