#!/usr/bin/env python3
"""Verify input and subtitle topology on the original fingerprinted executable."""
import argparse
import csv
import hashlib
from pathlib import Path
from extract_rtti import PE, census, EXPECTED_SHA

ROOT = Path(__file__).resolve().parent


def rows(name):
    with (ROOT / name).open(encoding='utf-8', newline='') as f:
        return list(csv.DictReader(f, delimiter='\t'))


def verify(exe):
    pe = PE(exe)
    if hashlib.sha256(pe.data).hexdigest() != EXPECTED_SHA:
        raise ValueError('wrong executable fingerprint')
    tables = {t['vtable']: t for t in census(pe)}
    edges = rows('input-subtitle-calls.tsv')
    for r in edges:
        a, b = int(r['site'], 16), int(r['target'], 16)
        op, rel = pe.unpack('<Bi', a)
        assert op == 0xe8 and a + 5 + rel == b, r
    slots = rows('input-subtitle-slots.tsv')
    for r in slots:
        v, off, target = (int(r[k], 16) for k in ('vtable', 'offset', 'target'))
        assert tables[v]['name'] == '.?AV' + r['class'] + '@@', r
        assert pe.u32(v + off) == target, r
    assert tables[0x8B5360]['subobject_offset'] == 0x88
    assert pe.u32(0x859E9C + 8) == 0x762190
    assert pe.u32(0x8B4A68) == 0x3f800000  # not another virtual slot
    assert pe.read(0x8B5440, 5) == b'font\0'
    assert pe.read(0x8B5448, 10) == b'sub_title\0'
    assert pe.unpack('<f', 0x9099A0)[0] == .5
    assert pe.read(0x548AD4, 14) == bytes.fromhex('8b56083bd08d4e080f8fd9000000')
    assert pe.read(0x548AE2, 9) == bytes.fromhex('3b46100f8dd0000000')
    assert pe.read(0x548AEF, 9) == bytes.fromhex('39460c0f8fc3000000')
    assert pe.read(0x548AF8, 9) == bytes.fromhex('3b46140f8dba000000')
    assert pe.read(0x7621E1, 3) == bytes.fromhex('f77e14')
    assert pe.read(0x7621F2, 3) == bytes.fromhex('f77918')
    print(f'{len(edges)} direct call edges; {len(slots)} RTTI slots; 12 native data/instruction checks PASS')


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('exe', type=Path)
    verify(p.parse_args().exe)
