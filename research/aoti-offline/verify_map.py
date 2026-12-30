#!/usr/bin/env python3
"""Verify the native map's mechanically checkable claims on the original PE."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
from extract_rtti import PE, census, EXPECTED_SHA, CODE_START, CODE_END

ROOT = Path(__file__).resolve().parent


def rows(name):
    with (ROOT/name).open(encoding='utf-8', newline='') as f:
        return list(csv.DictReader(f, delimiter='\t'))


def verify(path, previous=None):
    pe = PE(path)
    if hashlib.sha256(pe.data).hexdigest() != EXPECTED_SHA:
        raise ValueError('wrong executable fingerprint')
    tables = census(pe)
    by_va = {r['vtable']: r for r in tables}
    assert len(tables) == len(by_va) == 1885
    assert len({r['type_descriptor'] for r in tables}) == 1168
    symbols = rows('symbols.tsv')
    assert len({r['label'] for r in symbols}) == len(symbols)
    for r in symbols:
        a = int(r['va'], 16)
        if r['kind'] in ('function', 'site'):
            assert CODE_START <= a < CODE_END, r
            pe.read(a, 1)
    edges = rows('calls.tsv')
    virtual_slots = {0x78acb5: 0x14, 0x78ace9: 0x20, 0x78ad88: 0x14, 0x78ae35: 0x20}
    direct_count = virtual_count = 0
    for r in edges:
        a, b = int(r['site'], 16), int(r['target'], 16)
        if r['kind'] == 'vcall':
            # Target is the recorded candidate, not a static direct-call edge.
            assert a in virtual_slots and pe.read(a,3) == bytes((0xff,0x52,virtual_slots[a])), r
            virtual_count += 1
            continue
        direct_count += 1
        op, rel = pe.unpack('<Bi', a)
        assert op == {'call': 0xe8, 'jump': 0xe9}[r['kind']] and a+5+rel == b, r
    slots = rows('slots.tsv')
    for r in slots:
        v, off, target = (int(r[key], 16) for key in ('vtable', 'offset', 'target'))
        assert by_va[v]['name'] == '.?AV'+r['class']+'@@', r
        assert pe.u32(v+off) == target, r
    com_slots = rows('input-com-slots.tsv')
    for r in com_slots:
        a, slot = int(r['site'],16), int(r['slot'])
        raw = bytes.fromhex(r['original_hex'])
        assert len(raw)==3 and raw[0]==0xff and raw[1]&0xf8==0x50 and raw[2]==4*slot, r
        assert pe.read(a,len(raw))==raw, r
    print(f'{len(com_slots)} external COM dispatch sites match')
    if previous:
        old = json.loads(Path(previous).read_text(encoding='utf-8'))
        n = 0
        for name, entries in old.items():
            for e in entries:
                v = by_va[int(e['vtable'], 16)]
                assert (v['locator'], v['first_method'], v['subobject_offset']) == (
                    int(e['complete_object_locator'], 16), int(e['first_method'], 16), e['subobject_offset']), (name, e)
                n += 1
        print(f'{n} existing coverage RTTI entries match')
    # Radar camera identity, cache publication and native aspect constant.
    assert pe.u32(0x909B10) == 0x3faaaaaa
    assert pe.read(0x5D49C1,5) == bytes.fromhex('be07000000')
    assert pe.read(0x48855E,7) == bytes.fromhex('891cb5300fd500')
    assert pe.read(0x5D4A17,6) == bytes.fromhex('d99ef0000000')
    assert pe.read(0x489B40,10) == bytes.fromhex('c7833001000000000000')
    assert pe.read(0x5D55BC,5) == bytes.fromhex('a14c0fd500')
    assert pe.read(0x5D55DB,5) == bytes.fromhex('0590000000')
    assert pe.read(0x73F118,6) == bytes.fromhex('ff256c348500')
    assert pe.read(pe.base+pe.u32(0x85346C)+2, len(b'D3DXMatrixPerspectiveFovRH')) == b'D3DXMatrixPerspectiveFovRH'
    # Native mode classifier, safe-area switch/factor and physical projection.
    assert pe.read(0x477744, 92) == bytes.fromhex('3d80020000744f3d200300007507b818000000eb463d000400007507b819000000eb383d00050000752c8b4424043dc00300007507b81a000000eb1f3d000400007507b81b000000eb113dd0020000b81c0000007405b81700000050')
    assert pe.read(0x564558, 5) == bytes.fromhex('689899193e')
    assert pe.read(0x5645d7, 9) == bytes.fromhex('8b884406000085c974')
    assert pe.read(0x75b4b6, 6) == bytes.fromhex('a390fe9300b0')
    assert pe.read(0x4893b8, 62) == bytes.fromhex('d9442424d84c24188b4c24348b542438d80594999000d944241cd80da0999000dec9d919d9442428d84c2418d82d94999000d9442420d80da0999000dec9')
    # Mission-title logical position derivation and native baseline constants.
    assert pe.read(0x648482, 54) == bytes.fromhex('d80dbc9a9000db442434d80db89a9000d90594458b00d8c9d95c241cd9c9d80dc0648800d9542414d95c2424d80dcc9f9000d95c2428')
    for va, bits in [(0x909abc,0x3acccccd),(0x909ab8,0x3b088889),(0x8864c0,0x43a00000),(0x8b4594,0x430c0000),(0x909fcc,0x42f20000),(0x9099a4,0x40000000),(0x909bd8,0x42100000),(0x8e83b4,0x43780000),(0x909a5c,0x41a00000)]:
        assert pe.u32(va) == bits
    # Selector creation replaces the active script conversation state.
    assert pe.read(0x5eb8c3,5) == bytes.fromhex('e858040000')
    assert pe.read(0x5eb908,13) == bytes.fromhex('e8b3e9000083c42085c0894648')
    assert pe.read(0x5eb91d,13) == bytes.fromhex('c7463c02000000b0015ec21800')
    assert pe.unpack('<5I',0x5ebdd0) == (0x5ebd39,0x5ebd55,0x5ebd70,0x5ebd88,0x5ebda0)
    # Position operand multiplication and selector dispatch, not a claim of
    # an observed parent-message link or in-game geometry correction.
    for va in (0x5e4aa8, 0x5e52b8):
        assert pe.read(va, 27) == bytes.fromhex('db44241883c408d84c2414d95c2414db44241cd84c2420d95c2418')
    assert pe.read(0x5fa7c3, 11) == bytes.fromhex('8b108d4e44518bc8ff5254')
    assert pe.u32(0x572c5c) == 0x572b77
    assert pe.read(0x572b77, 8) == bytes.fromhex('c744241000000000')
    assert pe.unpack('<2f', 0x88f8c4)[0] == .75
    print(f'{len(symbols)} named anchors; {direct_count} direct edges; {virtual_count} indirect dispatch receipts; {len(slots)} RTTI slots; {len(rows("fields.tsv"))} field notes')
    print(f'{len(tables)} RTTI candidates, 1168 types; binary checks PASS')


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('exe', type=Path)
    p.add_argument('--previous-rtti', type=Path)
    a = p.parse_args()
    verify(a.exe, a.previous_rtti)
