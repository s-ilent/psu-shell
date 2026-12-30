#!/usr/bin/env python3
"""Compile/create every neutral, augmented and table-fog SM3 entry with the existing D3D9 probes."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import re
import subprocess

from shader_source import flatten_shader
from verify_native_ao_abi import decode, expectations
from verify_sm3_abi import decode as decode_neutral, nums, output_sem

ROOT = Path(__file__).resolve().parents[1]
SHADERS = ROOT / 'shaders'
NATIVE = SHADERS / 'native'


def plan():
    jobs = {}
    for manifest in sorted(NATIVE.glob('*.json')):
        source = manifest.with_suffix('.hlsl')
        if manifest.stem not in ('native_caster_vertex', 'native_passes', 'native_scene_material', 'native_scene_vertex'):
            continue
        for archive, entry in json.loads(manifest.read_text()).items():
            profile = 'ps_3_0' if archive.endswith('_ps') else 'vs_3_0'
            job = (source, profile, False)
            if entry in jobs and jobs[entry] != job:
                raise ValueError(f'ambiguous shared entry {entry}')
            jobs[entry] = job
    if len(jobs) != 35:
        raise ValueError('incomplete neutral shader inventory')
    for entry, (profile, *_) in expectations().items():
        source = NATIVE / ('native_normal_ao_vs.hlsl' if profile == 'vs_3_0' else 'native_scene_ao_ps.hlsl')
        jobs[entry] = (source, profile, False)
    if len(jobs) != 61:
        raise ValueError('incomplete augmented shader inventory')
    for source, profile, fog in tuple(jobs.values()):
        if fog or source.name not in ('native_scene_vertex.hlsl', 'native_scene_material.hlsl', 'native_scene_ao_ps.hlsl'):
            continue
        for entry in re.findall(r'\b(\w+Fog)\s*\(', source.read_text()):
            if entry[:-3] in jobs and jobs[entry[:-3]][0] == source:
                jobs[entry] = (source, profile, True)
    if len(jobs) != 91:
        raise ValueError(f'expected 61 neutral/augmented and 30 fog entries, found {len(jobs)}')
    # Pixel-light variants deliberately share entry names across fog modes.
    # Keep distinct receipt/output names, and compile the actual entry name.
    for stem, source, profile, fog_modes in (
        ('SceneNVS', 'native_scene_vertex', 'vs_3_0', (False, True)),
        ('SceneT1NVS', 'native_scene_vertex', 'vs_3_0', (False, True)),
        ('SceneNPS', 'native_scene_material', 'ps_3_0', (False, True)),
        ('SceneT1NPS', 'native_scene_material', 'ps_3_0', (False, True)),
        ('NativeNVS', 'native_normal_ao_vs', 'vs_3_0', (False,)),
        ('NativeT1NVS', 'native_normal_ao_vs', 'vs_3_0', (False,)),
        ('NativeNGeometry', 'native_scene_ao_ps', 'ps_3_0', (False,)),
        ('NativeT1NGeometry', 'native_scene_ao_ps', 'ps_3_0', (False,)),
        ('NativeNAO', 'native_scene_ao_ps', 'ps_3_0', (False, True)),
        ('NativeT1NAO', 'native_scene_ao_ps', 'ps_3_0', (False, True)),
    ):
        entry = stem + 'Pixel'
        for fog in fog_modes:
            jobs[entry + ('.fog' if fog else '')] = (NATIVE / (source + '.hlsl'), profile, fog)
    if len(jobs) != 107:
        raise ValueError(f'incomplete pixel-light inventory: {len(jobs)}')
    return jobs


def validate_pixel(name, profile, blob, fog):
    c, s, ins, outs, n, _ = decode(blob, profile)
    semantics = {x.split(':')[0]: int(x.split(':')[1], 16) for x in ins}
    outputs = {x.split(':')[0]: int(x.split(':')[1], 16) for x in outs}
    native = name.startswith('Native')
    textured = 'T1N' in name
    if profile == 'vs_3_0':
        # RGB lighting has moved to PS; only alpha and directions are needed.
        allowed = set(range(8)) | set(range(12, 19)) | {39, 43, 46, 50}
        if textured:
            allowed.add(33)
        if native:
            allowed.add(190)
        valid = (not s and c <= allowed and {39,43,46,50} <= c
                 and outputs.get('T5', 0) & 7 == 7
                 and (not native or outputs.get('T7', 0) & 7 == 7)
                 and (not fog or outputs.get('T6', 0) & 3 == 3))
    else:
        geometry = 'Geometry' in name
        expected_s = ({0} if textured else set()) if geometry else ({0,3} if textured else {2,3})
        expected_c = set() if geometry else set(range(80,86))
        if native and not geometry:
            expected_s |= {4,5}
            expected_c |= {60,61}
        if fog:
            expected_c |= {75,76,77}
        valid = (s == expected_s and c == expected_c and outputs.get('oC0') == 15
                 and (geometry or semantics.get('T5',0) & 7 == 7)
                 and (not native or semantics.get('T7',0) & 7 == 7))
    if not valid:
        raise ValueError(f'{name}: pixel-light shader ABI mismatch: {c}, {s}, {ins}, {outs}')
    return n


def validate(name, profile, blob, neutral, ao):
    if name in neutral:
        c, s, i, o, n = decode_neutral(blob, profile == 'ps_3_0')
        ec, es, ei, eo = neutral[name]
        if (c, s, set(i), o) != (ec, es, ei, eo):
            raise ValueError(f'{name}: neutral shader ABI mismatch')
        return n
    c, s, i, o, n, _ = decode(blob, profile)
    if name in ao:
        ep, ec, es, ei, eo = ao[name]
        if (profile, c, s, i, o) != (ep, ec, es, ei, eo):
            raise ValueError(f'{name}: augmented shader ABI mismatch')
    else:
        base = name[:-3]
        if not name.endswith('Fog'):
            raise ValueError(f'{name}: unexpected shader')
        if base in ao:
            ep, ec, es, ei, eo = ao[base]
            if profile != ep or (c, s, i, o) != (ec | {75, 76, 77}, es, ei, eo):
                raise ValueError(f'{name}: fogged AO shader ABI mismatch')
        else:
            ec, es, ei, eo = neutral[base]
            output_masks = {f'{k}:{v:x}' for k, v in eo.items()}
            if profile == 'vs_3_0':
                valid = c == ec and s == es and {x.split(':')[0] for x in i} == ei and o == output_masks | {'T6:3'}
            else:
                fog_inputs = {x for x in i if x.split(':')[0] == 'T6'}
                valid = c == ec | {75, 76, 77} and s == es and {x.split(':')[0] for x in i} == ei | {'T6'} and o == output_masks and any(int(x.split(':')[1], 16) & 3 == 3 for x in fog_inputs)
            if not valid:
                raise ValueError(f'{name}: fogged scene shader ABI mismatch')
    return n


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('compile_probe', type=Path)
    p.add_argument('create_probe', type=Path)
    p.add_argument('output', type=Path, help='new output directory; never reuse prior binaries')
    p.add_argument('--runner', nargs='+', default=[], help='optional executable prefix, e.g. wine')
    a = p.parse_args()
    compiler, creator = a.compile_probe.resolve(), a.create_probe.resolve()
    if not compiler.is_file() or not creator.is_file():
        p.error('build the existing compile_sm3_probe and create_sm3_probe executables first')
    jobs = plan()
    neutral = {}
    for row in (ROOT / 'research/native-shared-abi.txt').read_text().splitlines():
        name, c, s, ins, outs = row.split('|')
        masks = {output_sem(k): sum(1 << 'xyzw'.index(x) for x in v) for k, v in (x.split(':') for x in outs.split(','))}
        neutral[name] = (nums(c), nums(s), set(filter(None, ins.split(','))), masks)
    ao = expectations()
    out = a.output.resolve()
    out.mkdir(parents=True, exist_ok=False)
    rows = []
    for entry, (source, profile, fog) in sorted(jobs.items()):
        flattened = flatten_shader(source, SHADERS)
        hlsl = out / source.name
        hlsl.write_text(flattened, encoding='ascii', newline='\n')
        binary = entry + '.bin'
        actual = entry.split('.')[0]
        pixel = actual.endswith('Pixel')
        args = [*a.runner, str(compiler), hlsl.name, actual, profile, binary] + (['--fog'] if fog else []) + (['--pixel-light'] if pixel else [])
        subprocess.run(args, cwd=out, check=True)
        blob = (out / binary).read_bytes()
        tokens = validate_pixel(actual, profile, blob, fog) if pixel else validate(entry, profile, blob, neutral, ao)
        rows.append([entry, profile, int(fog), len(blob), tokens, hashlib.sha256(blob).hexdigest()])
    with (out / 'create.log').open('w') as log:
        subprocess.run([*a.runner, str(creator), *(entry + '.bin' for entry in sorted(jobs))],
                       cwd=out, stdout=log, stderr=subprocess.STDOUT, check=True)
    with (out / 'receipt.csv').open('w', newline='') as f:
        writer = csv.writer(f)
        writer.writerow(['entry', 'profile', 'fog', 'bytes', 'instruction_tokens', 'sha256'])
        writer.writerows(rows)
    print(f'PASS {len(rows)} SM3 compile, ABI and device-create checks; see {out}')


if __name__ == '__main__':
    main()
