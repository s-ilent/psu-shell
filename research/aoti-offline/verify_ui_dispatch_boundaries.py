#!/usr/bin/env python3
"""Read-only A-R2 status/detail dispatch and existing UI scope inventory."""
import argparse
import csv
import hashlib
import struct
from pathlib import Path
from extract_rtti import PE, census

ROOT = Path(__file__).resolve().parents[2]
PROFILES = {
    'offline': ('97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32',
                (0x5aeb70, 0x5aeb80, 0x596940, 0x596980), 0x5b8d20, 0x7855f0, 0x784170, 0x9099a8),
    'online': ('7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd',
               (0x5af6e0, 0x5af6f0, 0x597380, 0x5973c0), 0x5b9820, 0x766e80, 0x765a00, 0x8f33c8),
}
# Full function bytes after normalizing only independently checked relocated operands.
TEXT = '8079210374088b01ffa054010000c3'
DRAW = '568bf1807e210374398b869000000085c074248b463450e8000000008b8e9000000083c404e80000000068000020c1e80000000083c4048b168bce5effa2580100005ec3'
DETAIL_TEXT = '80792103742ad941348b91d0000000d805000000008b0151d91c24528b91cc000000528b91c800000052ff9048010000c3'
DETAIL_DRAW = '568bf1807e2103745a8b869000000085c074248b463450e8000000008b8e9000000083c404e80000000068000020c1e80000000083c404d946348b86d0000000d805000000008b16518b8ecc000000d91c24508b86c800000051508bceff924c0100005ec3'
STATUS_TEXT = {'Ability', 'Equip', 'Item', 'MainMenuRight', 'Job', 'Pcard', 'ShopSearch', 'Terminal'}
STATUS_DRAW = STATUS_TEXT - {'Pcard', 'Terminal'}
STATUS_ALL = STATUS_TEXT | {'', 'ItemBase', 'Mission', 'Player', 'Probo'}
DETAIL_ALL = {'Base', 'Item', 'Player', 'Product'}


def verify(path, profile):
    digest, addresses, mission, depth, project, bias = PROFILES[profile]
    pe = PE(path)
    assert hashlib.sha256(pe.data).hexdigest() == digest
    assert pe.read(bias, 4) == struct.pack('<f', .01)
    for entry, template in zip(addresses, (TEXT, DRAW, DETAIL_TEXT, DETAIL_DRAW)):
        expected = bytes.fromhex(template)
        body = bytearray(pe.read(entry, len(expected)))
        if template in (DRAW, DETAIL_DRAW):
            for offset, target in ((23, depth), (37, project), (47, depth)):
                assert body[offset] == 0xe8
                assert entry + offset + 5 + struct.unpack_from('<i', body, offset + 1)[0] == target
                body[offset+1:offset+5] = bytes(4)
        if template in (DETAIL_TEXT, DETAIL_DRAW):
            offset = 17 if template == DETAIL_TEXT else 66
            assert struct.unpack_from('<I', body, offset)[0] == bias
            body[offset:offset+4] = bytes(4)
        assert body == expected, hex(entry)
    # Mission is not a member of the graphics-slot family, but calls its base method.
    prefix = pe.read(mission, 31)
    assert prefix[:6] == bytes.fromhex('83ec10568bf1') and prefix[6] == 0xe8
    assert mission + 11 + struct.unpack_from('<i', prefix, 7)[0] == addresses[1]
    assert prefix[11:] == bytes.fromhex('8a86e400000084c074728b86bc00000085c07568')
    base, code = pe.sections[0]
    rows = {}
    for t in census(pe, code_end=base+len(code)):
        if t['subobject_offset'] or not any(b['name']=='.?AVTWindowCore@@' for b in t['bases']):
            continue
        vt = t['vtable']
        text, draw = pe.u32(vt+8), pe.u32(vt+16)
        if text not in (addresses[0], addresses[2]):
            assert draw not in (addresses[1], addresses[3])
            continue
        name = t['name'][4:-2]
        leaf = 0x154 if text == addresses[0] else 0x148
        assert name not in rows
        rows[name] = (vt, text, draw, pe.u32(vt+leaf), pe.u32(vt+leaf+4))
    status = {'TStatusDisp'+n for n in STATUS_ALL} | {'TRateDispWindow', 'TJobChangeCompParam'}
    detail = {'TWindowStatus'+n for n in DETAIL_ALL}
    assert set(rows) == status | detail
    assert {n for n in status if rows[n][2] != addresses[1]} == {'TStatusDispMission'}
    assert rows['TStatusDispMission'][2] == mission
    assert all(rows[n][2] == addresses[3] for n in detail)
    assert len({rows[n][3] for n in status}) == 14  # two share the no-op text leaf
    assert len({rows[n][4] for n in status}) == 9  # Mission, Probo and shared no-op included
    assert len({rows[n][3] for n in detail}) == 4
    assert rows['TWindowStatusBase'][4] == rows['TWindowStatusPlayer'][4]
    targets = set()
    for n in STATUS_TEXT:
        targets.add(rows['TStatusDisp'+n][3])
    for n in STATUS_DRAW:
        targets.add(rows['TStatusDisp'+n][4])
    targets.update(addresses)
    # Raw rel32 candidates, deliberately not a proof of instruction boundaries or reachability.
    candidates = []
    for i, op in enumerate(code[:-4]):
        if op in (0xe8, 0xe9) and base+i+5+struct.unpack_from('<i', code, i+1)[0] in targets:
            candidates.append(base+i)
    assert candidates == [mission+6], candidates
    if profile == 'offline':
        claims = {int(r['va'], 16): r for r in csv.DictReader((ROOT/'evidence/patch-claims-aoti-offline.csv').open())}
        expected = {}
        for n in STATUS_TEXT:
            vt, _, _, tx, _ = rows['TStatusDisp'+n]
            expected[vt+0x154] = tx
        for n in STATUS_DRAW:
            vt, _, _, _, dr = rows['TStatusDisp'+n]
            expected[vt+0x158] = dr
        for n in ('Item', 'Player', 'Product'):
            vt, tx, dr, _, _ = rows['TWindowStatus'+n]
            expected[vt+8] = tx
            if n != 'Player':
                expected[vt+16] = dr
        assert len(expected) == 19
        actual = {va: r for va, r in claims.items() if r['hook'].startswith(('hook_aux_', 'hook_job_status_', 'hook_item_status_', 'hook_equip_status_', 'hook_ability_status_', 'hook_main_right_status_'))}
        assert set(actual) == set(expected)
        for va, target in expected.items():
            r = actual[va]
            assert (r['feature'], r['replacement_kind'], int(r['length'])) == ('ui', 'pointer', 4)
            assert bytes.fromhex(r['original_hex']) == struct.pack('<I', target) == pe.read(va, 4)
    print(f'{profile}: four dispatch bodies, 19 classes (15 status text / 14 graphics slots + Mission base call, 4 detail), one raw direct-transfer candidate PASS')
    return rows


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--exe', type=Path, required=True)
    p.add_argument('--online', type=Path, required=True)
    args = p.parse_args()
    offline = verify(args.exe, 'offline')
    online = verify(args.online, 'online')
    assert set(offline) == set(online)
    print('19 existing offline pointer claims and both native topology receipts PASS; no runtime execution')
