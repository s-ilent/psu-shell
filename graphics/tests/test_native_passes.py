#!/usr/bin/env python3
"""Differential CPU check: archived instructions vs actual shared HLSL body.
Requires clang++; no GPU/SM3 compiler or sampler/driver emulation implied.
"""
import json
import math
import os
from pathlib import Path
import random
import re
import struct
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'shaders/native/native_passes.hlsl'
ARCHIVE = Path(os.environ.get('PSU_NATIVE_SHADER_REFERENCE', str(ROOT / 'research/native-shaders/decompiled')))
ENTRIES = json.loads(SOURCE.with_suffix('.json').read_text())
OPS = ['NativeWhitePS', 'NativeDepthPS', 'NativeVelocityPS', 'NativeGlareFirstPS',
       'NativeGlareSecondPS', 'NativeVelocityMapPS', 'NativeScreenXYVS', 'NativeScreenXYZWVS']
LANES = 'xyzw'


def f(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


def texture(s, xy):
    x, y = xy[:2]
    return [f(f(f(f(x*(k+1))+f(y*(3-k)))+f(s*.375))-f(k*.25)) for k in range(4)]


def asm(name):
    label, stage = name.rsplit('_', 1)
    kind = stage+'o'
    path = ARCHIVE / f'{label}_{kind} {kind}.msasm'
    return path.read_bytes().decode('cp1252').rstrip('\r\n\x01\xad').splitlines()[1:]


def interpret(lines, regs):
    regs = {k:list(v) for k,v in regs.items()}
    taps = []
    written = {}
    def read(operand):
        m = re.fullmatch(r'(-?)(\w+)(?:\.([xyzw]+))?', operand)
        neg, reg, sw = m.groups()
        v = regs[reg]
        sw = sw or LANES
        if len(sw)==1: sw *= 4
        return [(-1 if neg else 1)*v[LANES.index(c)] for c in sw]
    for line in lines:
        line=line.strip()
        if not line or line.startswith('dcl'): continue
        if line.startswith('def '):
            k, value=line[4:].split(' = ')
            regs[k]=[f(float(x)) for x in value.split(', ')]
            continue
        op, args=line.split(' ',1)
        dest,*src=args.split(', ')
        k, _, mask=dest.partition('.')
        mask=mask or LANES
        if op=='texld':
            xy=read(src[0])[:2]; slot=int(src[1][1:]); taps.append((slot,*xy)); q=texture(slot,xy)
        else:
            a=read(src[0]); b=read(src[1]) if len(src)>1 else None
            if op=='mov': q=a
            elif op=='add': q=[f(x+y) for x,y in zip(a,b)]
            elif op=='mul': q=[f(x*y) for x,y in zip(a,b)]
            elif op=='mad': q=[f(f(x*y)+z) for x,y,z in zip(a,b,read(src[2]))]
            elif op=='max': q=list(map(max,a,b))
            elif op=='rcp': q=[f(1/a[0])]*4
            else: raise ValueError(op)
        if k not in regs: regs[k]=[0.0]*4
        for c in mask: regs[k][LANES.index(c)]=q[LANES.index(c)]
        written[k]=written.get(k,set())|set(mask)
    if 'oC0' in regs: return regs['oC0'],taps
    # VS1.1 colours clamp before interpolation; compare only defined UV lanes.
    return regs['oPos']+[min(1,max(0,x)) for x in regs['oD0']]+[regs['oT0'][i] for i,c in enumerate(LANES) if c in written['oT0']],taps


def close(a,b):
    # Text round trip and float32 operation ordering. Not an HDR/NaN/denormal GPU test.
    return math.isclose(a,b,rel_tol=2e-6,abs_tol=2e-6)


def main():
    rng=random.Random(0xc0601)
    cases=[]; expected=[]; expected_taps=0
    for name,entry in ENTRIES.items():
        lines=asm(name); op=OPS.index(entry)
        for i in range(512):
            a,b,c, *offsets=[[f(rng.uniform(-2,2)) for _ in range(4)] for _ in range(11)]
            # Include zero, negative and >1 colours; avoid undefined reciprocal zero.
            if i==0: a=[0.,0.,0.,1.]; b=[-1.,0.,1.,2.]; c=[1.,2.,3.,4.]
            if abs(a[3])<.01: a[3]=f(.01)
            regs={'t0':a,'t1':a,'v0':a,'v1':b,'v2':c,**{f'c{j}':v for j,v in enumerate(offsets)}}
            result,taps=interpret(lines,regs)
            expected_taps+=len(taps)
            expected.append((name,result,taps))
            cases.append(' '.join(map(str,[op,*a,*b,*c,*[x for v in offsets for x in v]])))
    with tempfile.TemporaryDirectory() as d:
        tmp=Path(d)
        # Only the annotation syntax is adapted; shader equations are unchanged.
        body=re.sub(r'\s*:\s*(?:register\([sc]\d+\)|(?:POSITION|COLOR|TEXCOORD)\d+)', '',SOURCE.read_text())
        (tmp/'native_passes_host.inc').write_text(body.replace('[unroll] ',''))
        exe=tmp/'passes'
        subprocess.run(['clang++','-std=c++17','-Wall','-Wextra','-Werror','-ffp-contract=off','-fsanitize=address,undefined','-I',d,str(Path(__file__).with_name('native_passes_host.cpp')),'-o',str(exe)],check=True)
        result=subprocess.run([str(exe)],input='\n'.join(cases)+'\n',text=True,capture_output=True,check=True).stdout.splitlines()
    assert len(result)==len(expected)
    for i,(line,(name,values,taps)) in enumerate(zip(result,expected)):
        left,right=line.split('|'); actual=list(map(float,left.split())); meta=right.split()
        assert len(actual)==len(values) and all(close(a,b) for a,b in zip(actual,values)),(name,i,actual,values)
        assert int(meta[0])==len(taps) and len(meta)==1+3*len(taps),(name,i,meta,taps)
        for j,(slot,x,y) in enumerate(taps):
            s,u,v=meta[1+3*j:4+3*j]
            assert int(s)==slot and close(float(u),x) and close(float(v),y),(name,i,j,meta,taps)
    print(f'PASS {len(ENTRIES)} archived stages, {len(OPS)} shared entry points, {len(expected)} output cases, {expected_taps} ordered texture taps; host arithmetic only')


if __name__=='__main__':
    if not ARCHIVE.is_dir():
        raise SystemExit('Native shader reference unavailable. Set PSU_NATIVE_SHADER_REFERENCE to your local reference directory; see graphics/research/native-shaders/README.md.')
    main()
