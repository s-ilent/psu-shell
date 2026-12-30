#!/usr/bin/env python3
"""Read-only receipt audit for the recovered B23 archive. No game execution.

To regenerate the compact matrix from any recovered B16/B20/B21/B22/B23 ZIP:
    python3 research/aoti-offline/audit_archived_field_captures.py /local/archive.zip --ui-groups
"""
import argparse
from collections import Counter
import csv
import hashlib
import io
import json
import math
from pathlib import Path
import struct
import zipfile

MATRIX_MEMBER = 'track-b/field-b17-view-matrices.bin'
MATRIX_HASH = '23b281ac78a8509ebdb1b9b9ef428544766f754ed64e6668db7b29e4afea05e6'
REPLAY_HASHES = {
    'field-b17-burst.json': '80dbe8bec8faf986da0d04279e15294041e0e0bbae2b4650f55d25a6aedb4833',
    'field-b18-camera.json': 'cda43936553dcdc4eb29135ca914aa02e263a04f7809bc1e29168ab3b77f2529',
    'field-b19-f9.json': 'cd1477319fd1e0840ae36b0118bb8505a86467eae12652b5f9ee57a328147b0b',
}
UI_HASHES = {
    1: '444ddbce78b7c57f30e261bd53144b8102ea870845d55be703d165af9a5f4224',
    2: '5c33d5c93be58078a2d2e8ec8a0e965fcf45aac6ee63b320620c6e9d1fa1b195',
    3: '1a84c998ce5dc20f6da8001813fffd8c83a8e9e3ebe0bc11d422497b6c7004d5',
    4: '9ee6856f42edd3f96ab6d556a1d4100a2151743c3c7235f94a6207f64bcaa3cd',
    5: '38b4fc34f7a782fac11262deffd28c6f827cbcda09d18a42ba8e1c61a8ed7010',
}


def checked(z, member, expected):
    b = z.read(member)
    if hashlib.sha256(b).hexdigest() != expected:
        raise ValueError(f'{member}: source fingerprint mismatch')
    return b


def dot(a, b):
    return sum(x*y for x, y in zip(a, b))


def distance(a, b):
    return math.sqrt(sum((x-y)**2 for x, y in zip(a, b)))


def distribution(xs):
    xs = sorted(xs)
    def quantile(q):
        i = q*(len(xs)-1)
        j = int(i)
        return xs[j] + (xs[min(j+1, len(xs)-1)]-xs[j])*(i-j)
    return dict(n=len(xs), min=xs[0], median=quantile(.5),
                p95=quantile(.95), p99=quantile(.99), max=xs[-1])


def camera(b):
    if len(b) != 894*64:
        raise ValueError('unexpected matrix count')
    matrices = list(struct.iter_unpack('<16f', b))
    rotations, positions = [], []
    orthogonal_error = determinant_error = 0.0
    for m in matrices:
        if not all(math.isfinite(x) for x in m) or tuple(m[i] for i in (3,7,11,15)) != (0,0,0,1):
            raise ValueError('invalid row-vector affine view')
        r = [m[i:i+3] for i in (0,4,8)]
        det = (r[0][0]*(r[1][1]*r[2][2]-r[1][2]*r[2][1])
               - r[0][1]*(r[1][0]*r[2][2]-r[1][2]*r[2][0])
               + r[0][2]*(r[1][0]*r[2][1]-r[1][1]*r[2][0]))
        orthogonal_error = max(orthogonal_error, max(abs(dot(r[i],r[j])-(i==j)) for i in range(3) for j in range(3)))
        determinant_error = max(determinant_error, abs(det-1))
        rotations.append(r)
        positions.append(tuple(-dot(m[12:15], row) for row in r))
    if max(orthogonal_error, determinant_error) > 1e-5:
        raise ValueError('nonrigid view matrix')
    movement = [distance(a,c) for a,c in zip(positions,positions[1:])]
    angles = []
    for a,c in zip(rotations,rotations[1:]):
        # Relative rotation, atan2 of skew magnitude and trace; avoids
        # acos near-identity roundoff being mistaken for rotation.
        r = [[dot(a[i],c[j]) for j in range(3)] for i in range(3)]
        sine = .5*math.sqrt((r[2][1]-r[1][2])**2+(r[0][2]-r[2][0])**2+(r[1][0]-r[0][1])**2)
        cosine = .5*(sum(r[i][i] for i in range(3))-1)
        angles.append(math.degrees(math.atan2(sine,cosine)))
    # Constant-velocity midpoint prediction versus arithmetic midpoint of
    # consecutive observed endpoints, not measured ground-truth midtick pose.
    residuals = [distance(tuple(1.5*x-.5*y for x,y in zip(cur,prev)),
                          tuple(.5*(x+y) for x,y in zip(cur,nxt)))
                 for prev,cur,nxt in zip(positions,positions[1:],positions[2:])]
    return dict(matrix_count=len(matrices), identical_adjacent=sum(a==c for a,c in zip(matrices,matrices[1:])),
                unique_matrices=len(set(matrices)), max_orthogonality_error=orthogonal_error,
                max_determinant_error=determinant_error, translation_per_sample=distribution(movement),
                rotation_degrees_per_sample=distribution(angles), total_sampled_path_length=sum(movement),
                translation_over_5=sum(x>5 for x in movement), rotation_over_5_degrees=sum(x>5 for x in angles),
                midpoint_translation_residual=distribution(residuals))


def histogram(values):
    return dict(sorted(Counter(values).items()))


def replay(d):
    rs=d['reports']
    if len(rs)!=120 or d['replay_count']!=120:
        raise ValueError('unexpected replay count')
    sampled=[x for x in rs if x['original']['events'].get('22',0)]
    mismatches=[x['frame'] for x in rs if x['original']['queue_before']!=x['replay']['queue_before']]
    return dict(frames=[rs[0]['frame'],rs[-1]['frame']], ticks=[rs[0]['tick'],rs[-1]['tick']],
                original_font_counts=histogram(str(x['original']['font_counts']) for x in rs),
                replay_font_counts=histogram(str(x['replay']['font_counts']) for x in rs),
                original_queue_tuples=histogram(str(x['original']['queue_before']) for x in rs),
                replay_queue_tuples=histogram(str(x['replay']['queue_before']) for x in rs),
                sampled_callback_frames=[x['frame'] for x in sampled],
                sampled_callback_matches=sum(x['checks']['same_callback_multiset'] for x in sampled),
                unsampled_callback_frames=len(rs)-len(sampled),
                queue_mismatch_frames=mismatches,
                same_group_sequences=sum(x['original']['groups']==x['replay']['groups'] for x in rs),
                cpu_ms=distribution([x['elapsed_ms'] for x in rs]))


def inspect(path):
    with zipfile.ZipFile(path) as z:
        result={'camera':camera(checked(z,MATRIX_MEMBER,MATRIX_HASH)), 'replays':{}, 'historical_ui':{}}
        for name,h in REPLAY_HASHES.items():
            result['replays'][name]=replay(json.loads(checked(z,'track-b/'+name,h)))
        for n,h in UI_HASHES.items():
            rows=list(csv.DictReader(io.StringIO(checked(z,f'evidence/coverage/run-{n:02}.csv',h).decode('utf-8'))))
            result['historical_ui'][n]=dict(groups=len(rows), samples=sum(int(x['samples']) for x in rows),
                                               kinds=histogram(x['kind'] for x in rows),
                                               statuses=histogram(x['status'] for x in rows),
                                               scaled=sum(int(x['scaled']) for x in rows),
                                               unscaled=sum(int(x['unscaled']) for x in rows),
                                               missing_scale_accounting=sum(int(x['samples'])-int(x['scaled'])-int(x['unscaled']) for x in rows))
        return result


def ui_groups(path):
    """Reconstruct the compact historical per-run geometry count matrix."""
    keys = ('kind', 'site', 'update', 'flags', 'origin', 'outer', 'primitive', 'format')
    fields = ('samples', 'scaled', 'unscaled', 'small_visible_unscaled',
              'transformed_offscreen', 'native_same_extent_candidates', 'native_scaled_extent_candidates')
    names = {'CSD vertices': 'C', 'font glyph': 'F', 'raw vertices': 'R'}
    groups = {}
    with zipfile.ZipFile(path) as z:
        for run, expected in sorted(UI_HASHES.items()):
            source = checked(z, f'evidence/coverage/run-{run:02}.csv', expected)
            for row in csv.DictReader(io.StringIO(source.decode('utf-8'))):
                key = tuple(row[k] for k in keys)
                cells = groups.setdefault(key, ['-'] * len(UI_HASHES))
                if cells[run-1] != '-':
                    raise ValueError('duplicate group in one run')
                counts = [int(row[k]) for k in fields]
                if min(counts) < 0 or counts[1] + counts[2] > counts[0]:
                    raise ValueError('inconsistent classification counts')
                cells[run-1] = ','.join(str(n) for n in counts)
    out = ['\t'.join((*keys, *(f'run{n}' for n in sorted(UI_HASHES))))]
    for key, cells in sorted(groups.items()):
        out.append('\t'.join((names[key[0]], *(v.removeprefix('0x') or '-' for v in key[1:]), *cells)))
    return '\n'.join(out) + '\n'


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive', type=Path)
    parser.add_argument('--ui-groups', action='store_true', help='emit historical UI count matrix as TSV')
    args = parser.parse_args()
    if args.ui_groups:
        print(ui_groups(args.archive), end='')
    else:
        print(json.dumps(inspect(args.archive), indent=2))
