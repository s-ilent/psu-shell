#!/usr/bin/env python3
"""CPU differential check of shared native scene HLSL vs archived PS assembly."""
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
SOURCE = ROOT / 'shaders/native/native_scene_material.hlsl'
ARCHIVE = Path(os.environ.get('PSU_NATIVE_SHADER_REFERENCE', str(ROOT / 'research/native-shaders/decompiled')))
ENTRIES = json.loads(SOURCE.with_suffix('.json').read_text())
OPS = ['SceneC1T0PS','SceneC2T0PS','SceneT1PS','SceneT1StrictPS','SceneInvertedPS',
       'SceneTerrainPS','SceneCallbackPS','SceneDesertCallbackPS','SceneNPS','SceneT1NPS']
LANES = 'xyzw'


def f(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


def texture(s, xy, mode):
    x,y=xy
    r=[f(f(f(f(x*(k+1))+f(y*(3-k)))+f(s*.375))-f(k*.25)) for k in range(4)]
    if mode and s>=2: r[0]=f(.9)
    return r


def interpret(lines, regs, mode):
    regs={k:list(v) for k,v in regs.items()}
    taps=[]
    def read(operand):
        neg,reg,sw=re.fullmatch(r'(-?)(\w+)(?:\.([xyzw]+))?',operand).groups()
        sw=sw or LANES
        if len(sw)==1: sw*=4
        return [(-1 if neg else 1)*regs[reg][LANES.index(c)] for c in sw]
    for line in lines:
        if not line or line.startswith('dcl'): continue
        if line.startswith('def '):
            k,value=line[4:].split(' = ');regs[k]=[f(float(x)) for x in value.split(', ')];continue
        op,args=line.split(' ',1);dest,*src=args.split(', ');k,_,mask=dest.partition('.')
        mask=mask or LANES
        if op in ('texld','texldp'):
            a=read(src[0]);s=int(src[1][1:]);proj=int(op=='texldp')
            xy=[f(a[j]/a[3]) for j in range(2)] if proj else a[:2]
            taps.append((s,proj,*xy));q=texture(s,xy,mode)
        else:
            a=read(src[0]);b=read(src[1]) if len(src)>1 else None
            c=read(src[2]) if len(src)>2 else None
            if op=='mov': q=a
            elif op=='add': q=[f(x+y) for x,y in zip(a,b)]
            elif op=='mul': q=[f(x*y) for x,y in zip(a,b)]
            elif op=='mad': q=[f(f(x*y)+z) for x,y,z in zip(a,b,c)]
            elif op=='cmp': q=[y if x>=0 else z for x,y,z in zip(a,b,c)]
            elif op=='lrp': q=[f(f(x*y)+f(f(1-x)*z)) for x,y,z in zip(a,b,c)]
            else: raise ValueError(op)
        if k not in regs:regs[k]=[0.]*4
        for j in mask:regs[k][LANES.index(j)]=q[LANES.index(j)]
    return regs['oC0'],taps


def main():
    rng=random.Random(0xc0602);cases=[];expected=[];tap_count=0
    for name,entry in ENTRIES.items():
        label=name[:-3];op=OPS.index(entry)
        lines=(ARCHIVE/f'{label}_pso pso.msasm').read_bytes().decode('cp1252').rstrip('\r\n\x01\xad').splitlines()[1:]
        receiver=0 if op in (0,1,8) else 1 if op in (2,3,9) else 2
        for i in range(512):
            a,b,*ts=[[f(rng.uniform(-2,2)) for _ in range(4)] for _ in range(6)]
            # Finite signed inputs; avoid singular projective denominator.
            if abs(ts[receiver+1][3])<.1:ts[receiver+1][3]=f(.1)
            mode=int(i<16)
            if mode:
                ts[receiver][3]=1.
                # Exact depth equality, fade threshold, lower clamp and adjacent cases.
                ts[receiver][2]=f([.9,.85,2.5,.900001,.899999,.849999,.850001,.5][i%8])
                ts[receiver+1]=[.25,.5,0.,1.]
                if i>=8:a=[.25,.5,.75,.8];b=[.8,.7,.6,.5]
            regs={'v0':a,'v1':b,**{f't{j}':v for j,v in enumerate(ts)}}
            result,taps=interpret(lines,regs,mode);tap_count+=len(taps)
            expected.append((name,result,taps));cases.append(' '.join(map(str,[op,mode,*a,*b,*[x for t in ts for x in t]])))
    with tempfile.TemporaryDirectory() as d:
        tmp=Path(d)
        body=re.sub(r'\s*:\s*(?:register\([sc]\d+\)|(?:COLOR|TEXCOORD)\d+)','',SOURCE.read_text())
        (tmp/'native_scene_host.inc').write_text(body)
        exe=tmp/'scene'
        subprocess.run(['clang++','-std=c++17','-Wall','-Wextra','-Werror','-ffp-contract=off','-fsanitize=address,undefined','-I',d,str(Path(__file__).with_name('native_scene_host.cpp')),'-o',str(exe)],check=True)
        result=subprocess.run([str(exe)],input='\n'.join(cases)+'\n',text=True,capture_output=True,check=True).stdout.splitlines()
    close=lambda a,b:math.isclose(a,b,rel_tol=3e-6,abs_tol=3e-6)
    assert len(result)==len(expected)
    for i,(line,(name,values,taps)) in enumerate(zip(result,expected)):
        left,right=line.split('|');actual=list(map(float,left.split()));meta=right.split()
        assert len(actual)==4 and all(close(a,b) for a,b in zip(actual,values)),(name,i,actual,values)
        assert int(meta[0])==len(taps) and len(meta)==1+4*len(taps),(name,i,meta,taps)
        for j,(s,p,x,y) in enumerate(taps):
            a,b,u,v=meta[1+4*j:5+4*j]
            assert int(a)==s and int(b)==p and close(float(u),x) and close(float(v),y),(name,i,j,meta,taps)
    print(f'PASS {len(ENTRIES)} stages, {len(OPS)} entry points, {len(expected)} output cases, {tap_count} ordered texture taps; CPU only')


if __name__=='__main__':
    if not ARCHIVE.is_dir():
        raise SystemExit('Native shader reference unavailable. Set PSU_NATIVE_SHADER_REFERENCE to your local reference directory; see graphics/research/native-shaders/README.md.')
    main()
