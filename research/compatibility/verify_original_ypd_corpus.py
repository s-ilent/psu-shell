"""Read-only verification of the pinned Track I corpus, not a general NBL importer.

Requires mpmath via the existing tools/font_bake/extract_nbl.py helper.
No extracted payloads or original assets are written.
"""
import argparse
from collections import Counter
from functools import lru_cache
import hashlib
from pathlib import Path
import struct
import sys
import zipfile

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'tools/font_bake'))
from extract_nbl import NblCipher, prs

PIN = '7f61b34420f0725fd75ba46736edc63714d1dcd81bc40cff3fae7d07b1be1ca7'


def require(ok, message):
    if not ok:
        raise ValueError(message)


def words(data, offset, count, signed=False):
    require(0 <= offset <= len(data) and 0 <= count <= (len(data)-offset)//4, 'word range')
    return struct.unpack_from('<' + str(count) + ('i' if signed else 'I'), data, offset)


def align(n):
    return (n + 0x7ff) & ~0x7ff


@lru_cache(maxsize=64)
def cipher(key):
    return NblCipher(key)


def decode(data, key):
    return cipher(key).transform(data) if key else data


def nbl(data, *, with_base=False):
    result, pos, key = [], 0, 0
    while True:
        require(pos + 32 <= len(data), 'group header range')
        magic, version, _, header, count, size, packed, ptr_size, group_key = struct.unpack_from('<4sHH6I', data, pos)
        require(magic in (b'NMLL', b'TMLL') and version == 2, 'group signature/version')
        main = magic == b'NMLL'
        hs = 48 if main else 32
        require(pos + hs <= len(data) and hs + count*96 <= header, 'member header range')
        if main:
            key = group_key
        start = pos + align(header)
        length = packed or size
        ptr = start + align(length)
        require(start + length <= len(data) and ptr + ptr_size <= len(data), 'group extent')
        raw = decode(data[start:start+length], key if main else 0)
        payload = prs(raw, size) if packed else raw
        require(len(payload) == size, 'decoded length')
        for i in range(count):
            h = data[pos+hs+i*96:pos+hs+(i+1)*96]
            fields = decode(h[16:64], key)
            name = fields[:32].rstrip(b'\0').decode('shift_jis')
            base, n, p, pn = words(fields, 32, 4)
            require(base+n <= size and p+pn <= ptr_size and pn%4 == 0, 'member extent')
            rel = tuple(x-base for x in words(data, ptr+p, pn//4))
            require(all(0 <= x <= n-4 for x in rel), 'relocation range')
            member = (name, payload[base:base+n], h[64:], rel)
            result.append((*member, base) if with_base else member)
        if main and words(data, pos+44, 1)[0]:
            pos = ptr + align(ptr_size)
        else:
            return result


def afs(data):
    require(data[:4] == b'AFS\0', 'AFS signature')
    count = words(data, 4, 1)[0]
    table = words(data, 8, 2*count)
    meta, size = words(data, 8+8*count, 2)
    require(meta+size <= len(data) and size == count*48, 'AFS metadata extent')
    result, end = [], 8+8*count+8
    for off, length in zip(table[::2], table[1::2]):
        require(off%0x800 == 0 and end <= off and off+length <= meta, 'AFS member extent')
        result.append(data[off:off+length])
        end = off+length
    return result


def ypd(data):
    require(data[:4] == b'YPD0', 'YPD magic')
    version = words(data, 4, 1)[0]
    require(version in (23, 27, 30, 31, 32), 'YPD version')
    pos = 8+4*(version >= 27)
    require(words(data, pos, 1)[0] == 300, 'timing base')
    pos += 4
    tables, groups = [], []
    for _ in range(2):
        n = words(data, pos, 1)[0]
        offsets = words(data, pos+4, n+1)
        pos += 4*(n+2)
        require(offsets[0] == 0 and offsets[-1] <= len(data)-pos and list(offsets) == sorted(offsets), 'string offsets')
        tables.append([data[pos+a:pos+b].rstrip(b'\0').decode('ascii') for a,b in zip(offsets, offsets[1:])])
        pos += offsets[-1]
    for _ in range(2):
        n = words(data, pos, 1)[0]
        pos += 4
        group = []
        for _ in range(n):
            t, length = words(data, pos, 2, signed=True)
            pos += 8
            require(length >= 0 and length%4 == 0 and pos+length <= len(data), 'typed payload extent')
            group.append((t, data[pos:pos+length]))
            pos += length
        groups.append(group)
    count = words(data, pos, 1)[0]
    pos += 4
    require(pos+64*count == len(data), 'cue table extent')
    return tables, groups, [words(data, pos+64*i, 16, signed=True) for i in range(count)]


def check(path):
    with path.open('rb') as stream:
        require(hashlib.file_digest(stream, 'sha256').hexdigest() == PIN, 'unexpected Track I ZIP identity')
    with zipfile.ZipFile(path) as z:
        archives = [(name, nbl(z.read(name))) for name in z.namelist() if name.endswith('.nbl')]
        require(len(archives) == 10, 'direct NBL count')
        nested = afs(z.read('xf_ypdEvent.afs'))
        require(len(nested) == 49, 'event count')
        event_names = []
        for i, outer in enumerate(nested):
            inner = afs(outer)
            require(len(inner) == 1, 'nested AFS count')
            members = nbl(inner[0])
            names = [n.rsplit('.',1)[0] for n,d,_,_ in members if d[:4] == b'YPD0']
            require(len(names) == 1, 'event YPD count')
            event_names.extend(names)
            archives.append((f'event[{i}]', members))
    event = next(d for n,ms in archives if n == 'ga_ypdEvent.nbl' for f,d,_,_ in ms if f == 'ypdEvent.xnr')
    root = words(event, 8, 1)[0]
    count, table = words(event, root, 2)
    require(count == 49 and table + 8*count == root, 'event table extent')
    for i, name in enumerate(event_names):
        off, marker = words(event, table+8*i, 2)
        require(marker == 1 and off < table and event[off:table].split(b'\0',1)[0].decode('ascii') == name, 'event name/ordinal')
    totals, kinds, links = Counter(), Counter(), Counter()
    for _, members in archives:
        local = {n.lower() for n,_,_,_ in members}
        for name, data, _, _ in members:
            totals['members'] += 1
            if data[:4] != b'YPD0':
                continue
            totals['ypd'] += 1
            tables, groups, cues = ypd(data)
            first, second = groups
            totals['cues'] += len(cues)
            totals['records'] += len(second)
            incoming, used = Counter(), set()
            for i,cue in enumerate(cues):
                for j,v in enumerate(cue[:2]):
                    if v:
                        require(v%64 == 0 and i < v//64 < len(cues), 'non-forward cue edge')
                        incoming[v//64] += 1
                        links[j] += 1
                ref = cue[2]
                require(ref == -1 or 0 <= ref < len(second), 'cue selector')
                if ref >= 0:
                    used.add(ref)
                    totals['selectors'] += 1
                require(cue[3] == -1 or 0 <= cue[3] < len(tables[0]), 'external selector')
                require(0 <= cue[4] <= cue[5], 'cue time ordering')
            require(incoming == Counter(range(1, len(cues))), 'cue graph is not a single tree')
            require(used == set(range(len(second))), 'unreferenced typed record')
            for t,p in first:
                if t != 1:
                    continue
                ref, core, motion = words(p, 0, 3, signed=True)
                require(core >= 0 and motion >= 0 and len(p) == 12+4*(core+motion), 'model record size')
                for idx in (ref,) + words(p, 12, core+motion, signed=True):
                    require(0 <= idx < len(tables[1]) and tables[1][idx].lower() in local, 'model resource link')
                    totals['model_refs'] += 1
            for t,p in second:
                kinds[t] += 1
                if t == -2:
                    idx = words(p, 0, 1, signed=True)[0]
                    require(0 <= idx < len(tables[1]) and tables[1][idx].lower() in local, 'type -2 resource link')
                    totals['type_minus2_refs'] += 1
                if t == -6:
                    idx = words(p, 4, 1, signed=True)[0]
                    require(len(p) == 28 and 0 <= idx < len(tables[0]) and tables[0][idx].lower().endswith('.adx'), 'ADX filename link')
                    totals['adx_refs'] += 1
    expected = dict(members=1556, ypd=172, cues=1667, records=1260, selectors=1452, model_refs=579, type_minus2_refs=89, adx_refs=64)
    require(dict(totals) == expected and links == {0:556, 1:939}, 'corpus totals')
    require(kinds == {0:689, 1:199, -2:89, -3:37, -4:41, -6:64, -11:4, -12:15, -13:11, -14:75, -15:14, -19:3, -20:19}, 'typed record census')
    print('PASS: 59 NBLs; 49 event names; 172 rooted cue trees;', dict(totals), 'non-null links:', dict(links))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('track_i_zip', type=Path)
    check(parser.parse_args().track_i_zip)
