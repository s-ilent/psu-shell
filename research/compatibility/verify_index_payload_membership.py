#!/usr/bin/env python3
"""Compare named index paths to actual Track I archive members, without extracting assets."""
import argparse
from collections import Counter, defaultdict
import csv
import gzip
import hashlib
import json
from pathlib import Path
import zipfile

from verify_original_ypd_corpus import PIN, afs, nbl, require, words

EXPLORER_SHA = '9edbb0c99614b920f7a37c9d79021233b953a9ee8ba9ca4e67dbee012fe0ff77'
INDEX_SHA = '49f4dc9d76e05eb4c879a8eaf8792ff4b4edf79ff701db9ab16783f99f027254'
INDEX_PATH = 'PSU-Archive-Explorer-main/PSU Archive Explorer/Forms/FileIndex/psu_file_index.gz'
STARTUP_ACQUISITION = {
    'xa_SoundAdx.afs', 'xa_SoundData.afs', 'CDPSU0.AFS', 'CDPSU1.AFS',
    'xf_PlyDrawResParts.afs', 'xf_ItemWeaponAll.afs', 'xf_ItemTechAll.afs',
    'xf_ItemShopData.afs', 'xf_PlyMotActDat.afs', 'xf_obj_npc.afs',
    'xf_ItemExplaneTex_AE.afs', 'xf_ItemExplaneTex_F.afs', 'xf_ItemExplaneTex_G.afs',
}


def verify_identity(path, expected):
    with path.open('rb') as f:
        require(hashlib.file_digest(f, 'sha256').hexdigest() == expected, 'wrong input identity: ' + path.name)


def named_afs(data):
    payloads = afs(data)
    meta, size = words(data, 8 + 8*len(payloads), 2)
    require(size == 48*len(payloads), 'AFS metadata count')
    for i, payload in enumerate(payloads):
        raw = data[meta+48*i:meta+48*i+32]
        name = raw.split(b'\0', 1)[0].decode('shift_jis')
        yield name, payload


def check(explorer, original, manifest, conflicts=False):
    verify_identity(explorer, EXPLORER_SHA)
    verify_identity(original, PIN)
    with zipfile.ZipFile(explorer) as z:
        raw = z.read(INDEX_PATH)
        require(hashlib.sha256(raw).hexdigest() == INDEX_SHA, 'index identity')
        index = json.loads(gzip.decompress(raw))['archives']
    require(len(index) == 2472 and sum(map(len, index.values())) == 650082, 'index totals')
    with manifest.open(encoding='utf-8', newline='') as f:
        rows = list(csv.DictReader(f, delimiter='\t'))
    ids = {r['filename']: r['archived_aoti_id'] for r in rows}
    require(len(ids) == len(rows) == len(set(ids.values())), 'duplicate manifest identity')
    boot = {r['filename'] for r in rows if r['archived_initial_boot_candidate'] == '1'}
    require(len(boot) == 37, 'historical candidate count')
    require(all(ids[n] in index for n in boot | STARTUP_ACQUISITION), 'named acquisition missing from index')
    require(index[ids['de_crc.nbl']] == index[ids['de_crc.nbl'] + '+'] == ['crc.bin'], 'historical index key variant')
    direct_counts = {}
    paths = defaultdict(list)
    directories = defaultdict(Counter)
    with zipfile.ZipFile(original) as z:
        require(len(boot | STARTUP_ACQUISITION | set(z.namelist())) == 53, 'union count')
        require(all(ids[n] in index for n in z.namelist()), 'original archive absent from index')
        for name in z.namelist():
            if name.endswith('.nbl'):
                actual = Counter(m[0] for m in nbl(z.read(name)))
                require(actual == Counter(index[ids[name]]), name + ': index/member mismatch')
                direct_counts[name] = sum(actual.values())
        event = z.read('xf_ypdEvent.afs')
        for outer_id, (outer_name, outer) in enumerate(named_afs(event)):
            nested = list(named_afs(outer))
            require(len(nested) == 1, 'nested AFS count')
            for inner_id, (inner_name, inner) in enumerate(nested):
                directory = outer_name + '_ext/' + inner_name + '_ext'
                directories[directory]['archives'] += 1
                for member_id, (name, payload, _, _) in enumerate(nbl(inner)):
                    directories[directory]['members'] += 1
                    directories[directory]['ypd'] += payload[:4] == b'YPD0'
                    paths[directory + '/' + name].append((outer_id, inner_id, member_id, hashlib.sha256(payload).hexdigest()))
    require(len(direct_counts) == 10 and sum(direct_counts.values()) == 481, 'direct totals')
    indexed = index[ids['xf_ypdEvent.afs']]
    require(len(indexed) == len(set(indexed)) == len(paths) == 599 and set(indexed) == paths.keys(), 'nested distinct-path equality')
    require(sum(map(len, paths.values())) == 1075, 'nested occurrence count')
    repeated = {p: v for p, v in paths.items() if len(v) > 1}
    divergent = {p: v for p, v in repeated.items() if len({x[3] for x in v}) > 1}
    require(len(repeated) == 208 and len(divergent) == 92, 'repeated path classification')
    require(sum(len({x[3] for x in v}) for v in paths.values()) == 765, 'path/payload identity count')
    expected = {'P_ext/P_ext': (6, 201, 75, 6), 'LastBo_ext/LastBo_ext': (5, 150, 104, 5),
                'OnBoss_ext/OnBoss_ext': (22, 442, 258, 22), 'PC_ext/PC_ext': (6, 162, 123, 6),
                'o_ext/o_ext': (10, 120, 39, 10)}
    counts = {d: (v['archives'], v['members'], sum(p.rsplit('/', 1)[0] == d for p in paths), v['ypd'])
              for d, v in directories.items()}
    require(counts == expected, 'nested directory totals')
    print('PASS: 53 named archive IDs present; 10 direct NBLs / 481 member names exact.')
    print('Nested AFS: 49 ordinal archives, 1075 occurrences, 599 distinct indexed paths,')
    print('208 repeated paths, 92 with different payload hashes, 765 path/payload identities.')
    if conflicts:
        print('indexed_path\touter_ordinal\tinner_ordinal\tmember_ordinal\tpayload_sha256')
        for path, occurrences in sorted(divergent.items()):
            for ordinal in occurrences:
                print(path, *ordinal, sep='\t')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive_explorer_zip', type=Path)
    parser.add_argument('track_i_zip', type=Path)
    parser.add_argument('--manifest', type=Path, default=Path(__file__).resolve().parents[2] / 'docs/research/archive-aoti-resource-identities.tsv')
    parser.add_argument('--conflicts', action='store_true', help='print only divergent path occurrence fingerprints')
    args = parser.parse_args()
    check(args.archive_explorer_zip, args.track_i_zip, args.manifest, args.conflicts)
