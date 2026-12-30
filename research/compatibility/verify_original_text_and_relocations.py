"""Check pinned original resource relocation and text index structure.

Only aggregate counts are emitted; no original text or asset data is exported.
Uses the existing original YPD corpus helper, including its mpmath dependency.
"""
import argparse
from collections import Counter
import hashlib
from pathlib import Path
import re
import struct
import zipfile

from verify_original_ypd_corpus import PIN, afs, nbl, require, words


def text_groups(data):
    require(words(data, 0, 2) == (len(data), 8), 'text length/outer header')
    first = words(data, 8, 1)[0]
    require(8 < first <= len(data) and (first - 8) % 4 == 0, 'second table extent')
    group_offsets = words(data, 8, (first - 8) // 4)
    string_start = words(data, group_offsets[0], 1)[0]
    require(group_offsets[0] == first and first < string_start <= len(data), 'group table start')
    groups = []
    for a, b in zip(group_offsets, (*group_offsets[1:], string_start)):
        require(first <= a <= b <= string_start and (b - a) % 4 == 0, 'group extent')
        groups.append(words(data, a, (b-a)//4))
    flat = tuple(p for group in groups for p in group)
    require(flat[0] == string_start, 'first text pointer')
    stats = Counter(groups=len(groups), entries=len(flat))
    lengths, payloads = [], []
    for a, b in zip(flat, (*flat[1:], len(data))):
        require(string_start <= a < b <= len(data) and a % 2 == b % 2 == 0, 'text extent')
        units = struct.unpack_from('<' + str((b-a)//2) + 'H', data, a)
        require(units[-1] == 0 and 0 not in units[:-1], 'noncanonical termination')
        content = units[:-1]
        require(all(x == 10 or (x >= 32 and not 0xD800 <= x <= 0xF8FF) for x in content), 'special token')
        require(not re.search(r'<(?:[0-9a-fA-F]{2})+>', data[a:b-2].decode('utf-16-le')), 'hex-like token')
        stats['empty'] += not content
        stats['units'] += len(content)
        stats['lf'] += content.count(10)
        lengths.append(len(content))
        payloads.append(data[a:b])
    # Rebuild all tables and string offsets, not just reuse the source header.
    group_start = 8 + 4*len(groups)
    data_start = group_start + 4*len(flat)
    rebuilt_groups, rebuilt_strings = [], []
    for group in groups:
        rebuilt_groups.append(group_start)
        group_start += 4*len(group)
    for payload in payloads:
        rebuilt_strings.append(data_start)
        data_start += len(payload)
    header = (data_start, 8, *rebuilt_groups, *rebuilt_strings)
    require(struct.pack('<' + str(len(header)) + 'I', *header) + b''.join(payloads) == data, 'text reconstruction mismatch')
    split, i = [], 0
    for group in groups:
        split.append(lengths[i:i+len(group)])
        i += len(group)
    return stats, split


def check(path):
    with path.open('rb') as f:
        require(hashlib.file_digest(f, 'sha256').hexdigest() == PIN, 'unexpected Track I ZIP identity')
    with zipfile.ZipFile(path) as z:
        archives = [(name, nbl(z.read(name), with_base=True)) for name in z.namelist() if name.endswith('.nbl')]
        for i, outer in enumerate(afs(z.read('xf_ypdEvent.afs'))):
            inner = afs(outer)
            require(len(inner) == 1, 'nested AFS count')
            archives.append((f'event[{i}]', nbl(inner[0], with_base=True)))
    require(len(archives) == 59, 'NBL count')
    reloc = Counter()
    languages = {'AE': {}, 'J': {}}
    totals = {'AE': Counter(), 'J': Counter()}
    for archive, members in archives:
        for name, data, subheader, locations, base in members:
            reloc['members'] += 1
            reloc['relocated_members'] += bool(locations)
            require(tuple(sorted(set(locations))) == locations, 'relocation order/duplicates')
            for offset in locations:
                require(offset % 4 == 0, 'unaligned relocation location')
                value = words(data, offset, 1)[0]
                target = value - base
                require(value != 0 and 0 < target < len(data) and target != offset, 'relocation target')
                reloc['relocations'] += 1
                reloc['unaligned_targets'] += target % 4 != 0
            for lang in languages:
                if archive == f'ga_Text_{lang}.nbl':
                    stats, groups = text_groups(data)
                    totals[lang].update(stats)
                    key = name.removesuffix(f'_{lang}.bin')
                    require(key not in languages[lang], 'duplicate text name')
                    languages[lang][key] = groups
    require(reloc == dict(members=1556, relocated_members=883, relocations=15049, unaligned_targets=2161), 'relocation counts')
    require(totals['AE'] == dict(groups=253, entries=5516, empty=1909, units=81626, lf=1109), 'AE text totals')
    require(totals['J'] == dict(groups=253, entries=5508, empty=1903, units=46012, lf=1020), 'J text totals')
    require(len(languages['AE']) == 16 and languages['AE'].keys() == languages['J'].keys(), 'language member identities')
    differences, cross = [], Counter()
    for key, groups in languages['AE'].items():
        other = languages['J'][key]
        require(len(groups) == len(other), 'language group count')
        for i, (a, b) in enumerate(zip(groups, other)):
            if len(a) != len(b):
                differences.append((key, i, len(a), len(b)))
                continue
            cross['aligned_entries'] += len(a)
            cross['both_empty'] += sum(x == y == 0 for x, y in zip(a, b))
            cross['only_ae_empty'] += sum(x == 0 and y != 0 for x, y in zip(a, b))
            cross['only_j_empty'] += sum(y == 0 and x != 0 for x, y in zip(a, b))
    require(sorted(differences) == [('DungeonLobbyText', 7, 71, 64), ('WindowText', 7, 33, 32)], 'localized group differences')
    require(cross == dict(aligned_entries=5412, both_empty=1900, only_ae_empty=4, only_j_empty=3), 'localized empty slots')
    print('PASS:', dict(reloc))
    print('32 exact text reconstructions:', {k: dict(v) for k,v in totals.items()})
    print('equal-cardinality groups:', dict(cross), 'different groups:', differences)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('track_i_zip', type=Path)
    check(parser.parse_args().track_i_zip)
