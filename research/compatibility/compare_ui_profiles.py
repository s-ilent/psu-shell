#!/usr/bin/env python3
"""Read-only cross-build RTTI and existing UI slot census; never installs patches."""
import argparse
import csv
import hashlib
import json
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT.parent/'aoti-offline'))
from extract_rtti import PE, census, EXPECTED_SHA

ONLINE_SHA = '7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd'
OFF_RANGE = (0x401000, 0x850000)
ON_RANGE = (0x401000, 0x83d000)


def identity(path, expected, image_size, code):
    pe = PE(path)
    sha = hashlib.sha256(pe.data).hexdigest()
    if sha != expected:
        raise ValueError(f'{path}: unexpected SHA-256 {sha}')
    opt = struct.unpack_from('<I', pe.data, 0x3c)[0]+24
    size = struct.unpack_from('<I', pe.data, opt+56)[0]
    if size != image_size:
        raise ValueError('unexpected image size')
    if pe.sections[0][0] != code[0] or len(pe.sections[0][1]) < code[1]-code[0]:
        raise ValueError('unexpected first section extent')
    return pe


def key(t):
    return (t['name'], t['subobject_offset'], t['constructor_displacement_offset'])


def layout(t):
    return (t['hierarchy_attributes'], tuple((b['name'], b['contained_bases'], b['mdisp'],
                                            b['pdisp'], b['vdisp'], b['attributes']) for b in t['bases']))


def index(tables):
    result = {}
    for table in tables:
        result.setdefault(key(table), []).append(table)
    return result


def mapped_slots(off, on, pairs, path):
    by_va = {a['vtable']: (a, b) for a, b in pairs}
    rows = []
    with path.open(newline='', encoding='utf-8') as f:
        source = list(csv.DictReader(f, delimiter='\t'))
    for row in source:
        v, offset, target = (int(row[k], 16) for k in ('vtable', 'offset', 'target'))
        a, b = by_va[v]
        if a['name'] != '.?AV'+row['class']+'@@' or off.u32(v+offset) != target:
            raise ValueError(f'offline slot receipt mismatch: {row}')
        if layout(a) != layout(b):
            raise ValueError(f'hierarchy differs: {row}')
        online_target = on.u32(b['vtable']+offset)
        if not ON_RANGE[0] <= online_target < ON_RANGE[1]:
            raise ValueError(f'online slot is not in code range: {row}')
        rows.append({'class': row['class'], 'subobject': a['subobject_offset'], 'slot': offset,
                     'offline_vtable': v, 'online_vtable': b['vtable'],
                     'offline_target': target, 'online_candidate': online_target,
                     'role': row['role'], 'status': 'slot_candidate'})
    return rows


def destructor(pe, table, expected, allocator):
    target = table['first_method']
    raw = pe.read(target, 34)
    # Scalar deleting destructor: save this, call complete destructor, test
    # stack flags, optionally free, return this and RET 4. Verify both rel32s.
    if (raw[:4] != b'\x56\x8b\xf1\xe8' or raw[8:15] != bytes.fromhex('f644240801740d')
            or raw[15] != 0xe8 or raw[20:34] != bytes.fromhex('8b10568bc8ff52108bc65ec20400')):
        raise ValueError('CProject deleting destructor shape differs')
    complete = target+8+struct.unpack_from('<i', raw, 4)[0]
    free_provider = target+20+struct.unpack_from('<i', raw, 16)[0]
    if complete != expected or free_provider != allocator:
        raise ValueError('CProject destructor call targets differ')
    return {'vtable': table['vtable'], 'deleting_destructor': target,
            'complete_call': target+3, 'complete_destructor': complete}


def compare(offline, online, slots):
    off = identity(offline, EXPECTED_SHA, 0xab0000, OFF_RANGE)
    on = identity(online, ONLINE_SHA, 0x8be000, ON_RANGE)
    a, b = census(off, *OFF_RANGE), census(on, *ON_RANGE)
    ai, bi = index(a), index(b)
    pairs = [(x[0], bi[k][0]) for k, x in ai.items() if len(x) == 1 and len(bi.get(k, [])) == 1]
    same = sum(layout(x) == layout(y) for x, y in pairs)
    if (len(a), len(b), len(pairs), same) != (1885, 1886, 1884, 1884):
        raise ValueError('unexpected pinned RTTI census')
    report = {'schema_version': 1, 'address_kind': 'preferred-image VA',
              'offline_sha256': EXPECTED_SHA, 'online_sha256': ONLINE_SHA,
              'offline_vtables': len(a), 'online_vtables': len(b), 'unique_pairs': len(pairs),
              'matching_hierarchies': same, 'offline_only': sorted(set(ai)-set(bi)),
              'online_only': sorted(set(bi)-set(ai)),
              'ambiguous': sorted(k for k in set(ai)|set(bi) if len(ai.get(k, [])) > 1 or len(bi.get(k, [])) > 1),
              'pairs': [{'name': x['name'], 'subobject_offset': x['subobject_offset'],
                         'constructor_displacement_offset': x['constructor_displacement_offset'],
                         'offline_vtable': x['vtable'], 'online_vtable': y['vtable'],
                         'offline_first_method': x['first_method'], 'online_first_method': y['first_method'],
                         'hierarchy_matches': layout(x) == layout(y)} for x, y in pairs],
              'slots': mapped_slots(off, on, pairs, slots)}
    project = ('.?AVCProject@CSD@Chao@@', 0, 0)
    report['project_destructor'] = {'offline': destructor(off, ai[project][0], 0x784d70, 0x782970),
                                    'online': destructor(on, bi[project][0], 0x766600, 0x7641c0)}
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--offline', type=Path, required=True)
    parser.add_argument('--online', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--slots', type=Path, default=ROOT.parent/'aoti-offline'/'slots.tsv')
    args = parser.parse_args()
    report = compare(args.offline, args.online, args.slots)
    args.output.write_text(json.dumps(report, indent=2, sort_keys=True)+'\n', encoding='utf-8')
    print(f"PASS: {report['unique_pairs']} unique RTTI pairs, {report['matching_hierarchies']} matching hierarchies, "
          f"{len(report['slots'])} slot candidates, two CProject destructor receipts")


if __name__ == '__main__':
    main()
