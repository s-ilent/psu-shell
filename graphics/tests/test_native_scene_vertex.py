#!/usr/bin/env python3
"""Compare shared scene VS source with the archived VS1.1 instructions on CPU."""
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
SOURCE = ROOT / 'shaders/native/native_scene_vertex.hlsl'
ARCHIVE = Path(os.environ.get('PSU_NATIVE_SHADER_REFERENCE', str(ROOT / 'research/native-shaders/decompiled')))
ENTRIES = json.loads(SOURCE.with_suffix('.json').read_text())
SEM = {'position0':'POSITION0', 'color':'COLOR0', 'specular0':'COLOR1',
       'normal0':'NORMAL0', 'weight':'BLENDWEIGHT0', 'texcoord0':'TEXCOORD0', 'texcoord1':'TEXCOORD1'}
LANES = 'xyzw'


def f(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


def dot(a,b,n):
    s=f(a[0]*b[0])
    for i in range(1,n): s=f(s+f(a[i]*b[i]))
    return s


def interpret(lines, regs):
    regs={k:list(v) for k,v in regs.items()}
    def read(s):
        neg,k,sw=re.fullmatch(r'(-?)(\w+)(?:\.([xyzw]+))?',s).groups()
        sw=sw or LANES
        if len(sw)==1:sw*=4
        return [(-1 if neg else 1)*regs[k][LANES.index(c)] for c in sw]
    for line in lines:
        if not line or line.startswith('dcl'):continue
        if line.startswith('def '):
            k,val=line[4:].split(' = ');regs[k]=[f(float(x)) for x in val.split(', ')];continue
        op,args=line.split(' ',1);dest,*src=args.split(', ');k,_,mask=dest.partition('.')
        a=read(src[0]);b=read(src[1]) if len(src)>1 else None;c=read(src[2]) if len(src)>2 else None
        if op=='mov':q=a
        elif op=='add':q=[f(x+y) for x,y in zip(a,b)]
        elif op=='mul':q=[f(x*y) for x,y in zip(a,b)]
        elif op=='mad':q=[f(f(x*y)+z) for x,y,z in zip(a,b,c)]
        elif op=='dp3':q=[dot(a,b,3)]*4
        elif op=='dp4':q=[dot(a,b,4)]*4
        elif op=='rsq':q=[f(1/math.sqrt(abs(a[0])))]*4
        elif op=='max':q=list(map(max,a,b))
        elif op=='slt':q=[float(x<y) for x,y in zip(a,b)]
        elif op=='rcp':q=[f(1/a[0])]*4
        else:raise ValueError(op)
        if k not in regs:regs[k]=[0.]*4
        for j in mask or LANES:regs[k][LANES.index(j)]=q[LANES.index(j)]
    out={}
    for k,v in regs.items():
        if k=='oPos':out['POSITION0']=v
        elif k.startswith('oD'):out['COLOR'+k[2:]]=[min(1,max(0,x)) for x in v]
        elif k.startswith('oT'):out['TEXCOORD'+k[2:]]=v
    return out


def host_source(body, specs, constants):
    shim=r'''
#include <cstdio>
#include <cassert>
#include <cmath>
#include <algorithm>
using float2 = float __attribute__((ext_vector_type(2)));
using float3 = float __attribute__((ext_vector_type(3)));
using float4 = float __attribute__((ext_vector_type(4)));
static float4 make4(float a,float b,float c,float d){return {a,b,c,d};}
[[maybe_unused]] static float4 make4(float3 a,float b){return {a.x,a.y,a.z,b};}
static float4 make4(float2 a,float b,float c){return {a.x,a.y,b,c};}
static float3 make3(float a,float b,float c){return {a,b,c};}
static float3 make3(float2 a,float b){return {a.x,a.y,b};}
static float dot(float4 a,float4 b){return ((a.x*b.x+a.y*b.y)+a.z*b.z)+a.w*b.w;}
static float dot(float3 a,float3 b){return (a.x*b.x+a.y*b.y)+a.z*b.z;}
static float rsqrt(float a){return 1.f/std::sqrt(a);}
static float max(float a,float b){return std::max(a,b);}
static float4 saturate(float4 a){for(int i=0;i<4;++i)a[i]=std::min(1.f,std::max(0.f,a[i]));return a;}
#define float4(...) make4(__VA_ARGS__)
#define float3(...) make3(__VA_ARGS__)
'''
    body=re.sub(r'\s*:\s*(?:register\(c\d+\)|(?:POSITION|COLOR|TEXCOORD|NORMAL|BLENDWEIGHT)\d+)','',body)
    main=['#undef float4','#undef float3',
          'static void read4(float4& v){for(int i=0;i<4;++i){float f;assert(std::scanf("%f",&f)==1);v[i]=f;}}',
          'static void print4(float4 v){for(int i=0;i<4;++i)std::printf(" %.9g",v[i]);}',
          'int main(){int op;while(std::scanf("%d",&op)==1){float4 v[5];for(auto& x:v)read4(x);']
    for name,count,_ in constants:
        if count:main.append(f'for(auto& x:{name})read4(x);')
        else:main.append(f'read4({name});')
    main.append('switch(op){')
    for i,(entry,ins,outs) in enumerate(specs):
        main.append(f'case {i}:{{auto o={entry}('+','.join(f'v[{j}]' for j in range(len(ins)))+');')
        for _,field in sorted(outs.items()):main.append(f'print4(o.{field});')
        main.append('break;}')
    main.extend(['default:return 2;}', 'std::puts("");}}'])
    return shim+body+'\n'+'\n'.join(main)+'\n'


def main():
    body=SOURCE.read_text();rng=random.Random(0xc0603);specs=[];cases=[];expected=[]
    constants=[(name,int(count or 0),int(reg)) for name,count,reg in re.findall(r'float4 (\w+)(?:\[(\d+)\])?\s*:\s*register\(c(\d+)\);',body)]
    keys=[f'c{r+j}' for _,n,r in constants for j in range(n or 1)]
    assert len(keys)==len(set(keys)), 'overlapping register declarations'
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
        for j in range(512):
            v=[[f(rng.uniform(-2,2)) for _ in range(4)] for _ in range(5)]
            regs={k:[f(rng.uniform(-2,2)) for _ in range(4)] for k in keys}
            if j<8:
                v[1]=[-1.,.5,2.,.75];v[2]=[.2,.8,1.5,-.5];v[3]=[.1,.2,3.,4.]
                regs.update(c16=[1.,0.,0.,0.],c17=[0.,1.,0.,0.],c18=[0.,0.,1.,0.],
                            c28=[.5,1.5,.25,2.],c29=[-.5,.3,1.2,.6],c33=[.1,.2,.3,.4])
                regs['c48']=[.1,.2,.3,9.];regs['c41']=[.2,.3,.4,8.]
            result=interpret(lines,{**regs,**{f'v{n}':x for n,x in enumerate(v)}})
            assert set(result)==set(outs),(name,result.keys(),outs.keys())
            expected.append((name,[x for k in sorted(result) for x in result[k]]))
            cases.append(' '.join(map(str,[i,*[x for a in v for x in a],*[x for k in keys for x in regs[k]]])))
    with tempfile.TemporaryDirectory() as d:
        tmp=Path(d);src=tmp/'vertex.cpp';exe=tmp/'vertex';src.write_text(host_source(body,specs,constants))
        subprocess.run(['clang++','-std=c++17','-Wall','-Wextra','-Werror','-ffp-contract=off','-fsanitize=address,undefined',str(src),'-o',str(exe)],check=True)
        result=subprocess.run([str(exe)],input='\n'.join(cases)+'\n',text=True,capture_output=True,check=True).stdout.splitlines()
    assert len(result)==len(expected)
    components=0
    for i,(line,(name,values)) in enumerate(zip(result,expected)):
        actual=list(map(float,line.split()));components+=len(values)
        assert len(actual)==len(values) and all(math.isclose(a,b,rel_tol=4e-6,abs_tol=4e-6) for a,b in zip(actual,values)),(name,i,actual,values)
    print(f'PASS {len(ENTRIES)} stages, {len(set(ENTRIES.values()))} entry points, {len(expected)} output cases, {components} components; CPU only')


if __name__=='__main__':
    if not ARCHIVE.is_dir():
        raise SystemExit('Native shader reference unavailable. Set PSU_NATIVE_SHADER_REFERENCE to your local reference directory; see graphics/research/native-shaders/README.md.')
    main()
