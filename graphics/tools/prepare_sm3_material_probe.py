#!/usr/bin/env python3
"""Prepare self-contained local HLSL for the scene material D3D9 probe."""
import argparse
from pathlib import Path
from shader_source import flatten_shader


def prepare(graphics, output):
    root = graphics / 'shaders'
    native = root / 'native'
    src = output / 'src'
    src.mkdir(parents=True, exist_ok=True)
    for name, path in {
        'native_scene_vertex.hlsl': native / 'native_scene_vertex.hlsl',
        'native_scene_material.hlsl': native / 'native_scene_material.hlsl',
        'vs_flat.hlsl': native / 'native_normal_ao_vs.hlsl',
        'ao_flat.hlsl': native / 'native_scene_ao_ps.hlsl',
    }.items():
        (src / name).write_text(flatten_shader(path, root), encoding='ascii', newline='\n')
    lookup = (root / 'materials/ao_lookup.hlsl').read_text(encoding='ascii')
    old = (graphics / 'tests/world_visibility_legacy.hlsl').read_text(encoding='ascii')
    legacy = (root / 'materials/legacy_lit_ps.hlsl').read_text(encoding='ascii')
    changed = legacy[legacy.index('float3 WorldFaceNormal'):legacy.index('float4 WorldAOApply')]
    wrapper = 'float4 Probe(float4 c:COLOR0,float3 eye:TEXCOORD4,float2 p:VPOS):COLOR0{return float4(c.rgb*WorldVisibility(eye,c.a,p),c.a);}\n'
    for name, body in [('world_old.hlsl', old), ('world_vector.hlsl', changed)]:
        (src / name).write_text(lookup + body + wrapper, encoding='ascii', newline='\n')


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('output', type=Path)
    p.add_argument('--graphics', type=Path, default=Path(__file__).resolve().parents[1])
    a = p.parse_args()
    prepare(a.graphics, a.output)
