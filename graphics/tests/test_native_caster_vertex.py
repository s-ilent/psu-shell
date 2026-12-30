#!/usr/bin/env python3
"""CPU differential parity of the four shared native caster/velocity VS stages."""
import json
import math
from pathlib import Path
import random
import re
import struct
import subprocess
import tempfile
from test_native_scene_vertex import ARCHIVE, ROOT, SEM, f, host_source, interpret

SOURCE = ROOT / 'shaders/native/native_caster_vertex.hlsl'
ENTRIES = json.loads(SOURCE.with_suffix('.json').read_text())


def threshold_neighbour(delta):
    bits = struct.unpack('<I', struct.pack('<f', 9.99899983e-01))[0]
    return struct.unpack('<f', struct.pack('<I', bits+delta))[0]


def matrix(regs, start, shift=(0.,0.,0.)):
    for j in range(4):
        regs[f'c{start+j}'] = [float(i==j) for i in range(4)]
        if j<3: regs[f'c{start+j}'][3]=shift[j]


def directed(v, regs, i, label):
    v[0]=[.25,-.5,.75,1.]
    v[1]=[[1.,0.,0.,0.],[-1.,0.,0.,0.],[0.,1.,0.,0.]][i%3]
    weights=[[0.,0.,0.,0.],[1.,0.,0.,0.],[0.,1.,0.,0.],[0.,0.,1.,0.],
             [.25,.25,.25,0.],[-.5,.25,.75,0.],[.5,.5,.5,0.],
             [threshold_neighbour(-1),0.,0.,0.],[threshold_neighbour(0),0.,0.,0.],
             [threshold_neighbour(1),0.,0.,0.],[.25,-.25,0.,0.],[.1,.2,.3,0.]]
    if label=='ShadowPlayerBone':v[1]=weights[(i//3)%len(weights)]
    if label=='VelocityPlayerBone':v[2]=weights[(i//3)%len(weights)]
    for start in (4,8,12,16,20):matrix(regs,start)
    current=(1.,.25,.5) if i<36 else (0.,0.,0.)
    previous=(-1.,-.25,-.5) if i<36 else current
    matrix(regs,8,current);matrix(regs,16,previous)
    for n in range(4):
        matrix(regs,67+4*n,(current[0]+n*.25,current[1],current[2]+n*.125))
        matrix(regs,39+4*n,(previous[0]+n*.25,previous[1],previous[2]+n*.125))
        # The fourth palette row is not a generic weighted homogeneous row.
        regs[f'c{70+4*n}']=[.125*n,-.25*n,.0625*n,8.+n]
        regs[f'c{42+4*n}']=[.125*n,-.25*n,.0625*n,-8.-n]
    regs['c23']=[0.,0.,.125,1.]


def main():
    body=SOURCE.read_text();rng=random.Random(0xc0604);specs=[];cases=[];expected=[]
    constants=[(name,int(count or 0),int(reg)) for name,count,reg in re.findall(r'float4 (\w+)(?:\[(\d+)\])?\s*:\s*register\(c(\d+)\);',body)]
    keys=[f'c{r+j}' for _,n,r in constants for j in range(n or 1)]
    assert len(keys)==len(set(keys))
    for i,(name,entry) in enumerate(ENTRIES.items()):
        label=name[:-3]
        lines=(ARCHIVE/f'{label}_vso vso.msasm').read_bytes().decode('cp1252').rstrip('\r\n\x01\xad').splitlines()[1:]
        typ,params=re.search(r'(\w+)\s+'+entry+r'\(([^)]*)\)',body).groups()
        ins=re.findall(r'float4\s+\w+\s*:\s*(\w+)',params)
        native_ins=[SEM[k] for k in re.findall(r'^dcl_(\w+) v\d+$','\n'.join(lines),re.M)]
        assert ins==native_ins,(name,ins,native_ins)
        struct_body=re.search(r'struct '+typ+r'\s*\{([^}]+)\}',body).group(1)
        outs={sem:field for field,sem in re.findall(r'float4\s+(\w+)\s*:\s*(\w+);',struct_body)}
        specs.append((entry,ins,outs))
        for j in range(1024):
            v=[[f(rng.uniform(-2,2)) for _ in range(4)] for _ in range(5)]
            regs={k:[f(rng.uniform(-1,1)) for _ in range(4)] for k in keys}
            if j<72:directed(v,regs,j,label)
            else:
                # Affine-like W avoids singular perspective division while preserving
                # independently varying fourth-row XYZ and projection Z.
                v[0][3]=1.
                regs['c11']=regs['c19']=[0.,0.,0.,1.]
                regs['c23']=[0.,0.,0.,1.]
                for n in range(4):
                    regs[f'c{70+4*n}']=[.01,.02,.03,9.]
                    regs[f'c{42+4*n}']=[-.01,.02,-.03,-9.]
            out=interpret(lines,{**regs,**{f'v{n}':x for n,x in enumerate(v)}})
            assert set(out)==set(outs),(name,out.keys(),outs.keys())
            if label.startswith('Velocity') and 36<=j<72:
                assert out['TEXCOORD1']==[.5,.5,0.,1.],(name,j,out)
            expected.append((name,[x for k in sorted(out) for x in out[k]]))
            cases.append(' '.join(map(str,[i,*[x for a in v for x in a],*[x for k in keys for x in regs[k]]])))
    with tempfile.TemporaryDirectory() as d:
        tmp=Path(d);src=tmp/'caster.cpp';exe=tmp/'caster';src.write_text(host_source(body,specs,constants))
        subprocess.run(['clang++','-std=c++17','-Wall','-Wextra','-Werror','-Wno-unused-function','-ffp-contract=off','-fsanitize=address,undefined',str(src),'-o',str(exe)],check=True)
        result=subprocess.run([str(exe)],input='\n'.join(cases)+'\n',text=True,capture_output=True,check=True).stdout.splitlines()
    assert len(result)==len(expected)
    components=0
    for i,(line,(name,values)) in enumerate(zip(result,expected)):
        actual=list(map(float,line.split()));components+=len(values)
        assert len(actual)==len(values) and all(math.isclose(a,b,rel_tol=5e-6,abs_tol=5e-6) for a,b in zip(actual,values)),(name,i,actual,values)
    print(f'PASS {len(ENTRIES)} stages, {len(expected)} cases, {components} components; 72 directed cases per stage; CPU only')


if __name__=='__main__':main()
