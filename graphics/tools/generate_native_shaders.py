#!/usr/bin/env python3
"""Lower the maintainer's immutable assembly to SM3 reference entry points.
No guesses at material equations: every archived instruction is accounted for.
The shared library is generated from the archived suite, not a new decompilation.
"""
from shader_source import flatten_shader
import argparse, json, re, struct, zipfile
from pathlib import Path

OPS = dict(mov=(1,1), add=(2,2), mad=(4,3), mul=(5,2), rcp=(6,1), rsq=(7,1), dp3=(8,2), dp4=(9,2), max=(11,2), slt=(12,2), lrp=(18,3), cmp=(88,3), texld=(66,2), texldp=(66,2))
LANES = 'xyzw'
SEM = {'position0':('POSITION0',0,0),'normal0':('NORMAL0',3,0),'color':('COLOR0',10,0),'specular0':('COLOR1',10,1),'weight':('BLENDWEIGHT0',1,0),'texcoord0':('TEXCOORD0',5,0),'texcoord1':('TEXCOORD1',5,1)}
REG = re.compile(r'(-?)(r\d+|v\d+|c\d+|t\d+|s\d+|oPos|oD\d+|oT\d+|oC\d+)(?:\.([xyzw]{1,4}))?$')

def reg(s):
    m=REG.fullmatch(s); assert m,s
    neg,name,sw=m.groups(); return bool(neg),name,sw or LANES

def reg_type(name,pixel):
    if name=='oPos': return 4,0
    for pre,k in [('oD',5),('oT',6),('oC',8),('r',0),('v',1),('c',2),('t',3),('s',10)]:
        if name.startswith(pre): return k,int(name[len(pre):])
    raise ValueError(name)

def token(s,pixel,dest=False):
    neg,n,sw=reg(s); k,i=reg_type(n,pixel); assert i<2048
    base=0x80000000|((k&7)<<28)|((k&0x18)<<8)|i
    if dest:
        assert not neg and ''.join(c for c in LANES if c in sw)==sw
        return base|sum(1<<(16+LANES.index(c)) for c in sw)
    assert len(sw) in (1,4),s
    if len(sw)==1: sw*=4
    return base|sum(LANES.index(c)<<(16+2*j) for j,c in enumerate(sw))|(0x01000000 if neg else 0)

def src(s):
    neg,n,sw=reg(s); assert len(sw) in (1,4),s
    if len(sw)==1: sw*=4
    return ('-' if neg else '')+n+'.'+sw

def parse(text):
    # Only the known disassembler trailer bytes (SOH, soft hyphen) are ignored.
    text=text.rstrip('\r\n\x01\xad'); lines=[l.strip() for l in text.splitlines() if l.strip()]
    profile=lines.pop(0); assert profile in ('vs_1_1','ps_2_0'); pixel=profile=='ps_2_0'
    defs={}; inputs={}; samplers=set(); inst=[]; outputs={}; temps=set(); consts=set(); words=[0xffff0200 if pixel else 0xfffe0101]
    def emit(op,args,control=0): words.extend([op|control|(len(args)<<24 if pixel else 0),*args])
    for line in lines:
        if line.startswith('def '):
            name,val=line[4:].split(' = '); vals=val.split(', '); assert len(vals)==4 and name not in defs; defs[name]=vals
            emit(81,[token(name,pixel,True),*[struct.unpack('<I',struct.pack('<f',float(v)))[0] for v in vals]])
        elif line.startswith('dcl'):
            kind,name=line.split(); assert name not in inputs and name not in samplers
            if kind=='dcl_2d':
                assert pixel and name.startswith('s'); samplers.add(name); emit(31,[0x90000000,token(name,pixel,True)])
            elif pixel:
                assert kind=='dcl' and name[0] in 'vt'; inputs[name]=('COLOR' if name[0]=='v' else 'TEXCOORD')+name[1:]; emit(31,[0x80000000,token(name,pixel,True)])
            else:
                semantic,usage,index=SEM[kind[4:]]; inputs[name]=semantic; emit(31,[0x80000000|usage|(index<<16),token(name,pixel,True)])
        else:
            op,arg=line.split(' ',1); args=arg.split(', '); code,n=OPS[op]; assert len(args)==n+1,line
            emit(code,[token(args[0],pixel,True),*[token(a,pixel) for a in args[1:]]],0x10000 if op=='texldp' else 0)
            _,dest,mask=reg(args[0]); assert dest.startswith(('r','o'))
            if dest.startswith('o'): outputs[dest]=outputs.get(dest,set())|set(mask)
            else: temps.add(dest)
            for a in args[1:]:
                _,v,_=reg(a)
                if v.startswith('c'): consts.add(v)
                if v.startswith('r'): temps.add(v)
            inst.append((op,args))
    words.append(0xffff)
    return pixel,defs,inputs,samplers,inst,outputs,temps,consts,words

def generate(text):
    pixel,defs,inputs,samplers,inst,outputs,temps,consts,words=parse(text)
    def semantic(n):
        if n=='oPos': return 'POSITION0'
        if n.startswith('oT'): return 'TEXCOORD'+n[2:]
        return 'COLOR'+n[2:]
    order=lambda n:(n[0],int(re.search(r'\d+',n).group()) if re.search(r'\d+',n) else 0)
    lines=['// Generated from maintainer assembly. Do not edit generated files.']
    for c in sorted(consts-set(defs),key=order): lines.append(f'float4 {c}:register({c});')
    for c,vals in defs.items(): lines.append(f'static const float4 {c}=float4({",".join(vals)});')
    for s in sorted(samplers): lines.append(f'sampler2D {s}:register({s});')
    if not pixel:
        lines.append('struct NativeOutput {')
        for n in outputs: lines.append(f'  float4 {n}:{semantic(n)};')
        lines.append('};')
    params=', '.join(f'float4 {n}:{s}' for n,s in inputs.items())
    lines.append(('float4' if pixel else 'NativeOutput')+' main('+params+')'+(':COLOR0' if pixel else '')+' {')
    for n in sorted(temps,key=order)+list(outputs): lines.append(f'  float4 {n}=0;')
    for i,(op,args) in enumerate(inst):
        neg,d,mask=reg(args[0]); a=[src(v) for v in args[1:]]
        if op=='mov': expr=a[0]
        elif op in ('add','mul'): expr=f'{a[0]}'+('+' if op=='add' else '*')+a[1]
        elif op=='mad': expr=f'{a[0]}*{a[1]}+{a[2]}'
        elif op in ('dp3','dp4'): expr=f'dot(({a[0]}).{"xyz" if op=="dp3" else LANES},({a[1]}).{"xyz" if op=="dp3" else LANES})'
        elif op=='max': expr=f'max({a[0]},{a[1]})'
        elif op=='lrp': expr=f'lerp({a[2]},{a[1]},{a[0]})'
        elif op=='cmp': expr=f'float4('+','.join(f'(({a[0]}).{c}>=0?({a[1]}).{c}:({a[2]}).{c})' for c in LANES)+')'
        elif op=='slt': expr=f'float4('+','.join(f'(({a[0]}).{c}<({a[1]}).{c}?1:0)' for c in LANES)+')'
        elif op=='rcp': expr=f'1.0/({a[0]}).x'
        elif op=='rsq': expr=f'rsqrt(abs(({a[0]}).x))'
        elif op in ('texld','texldp'):
            s=args[2]; assert s in samplers; expr=f'tex2D({s},({a[0]}).xy)' if op=='texld' else f'tex2Dproj({s},{a[0]})'
        else: raise ValueError(op)
        lines.append(f'  float4 q{i}={expr}; {d}.{mask}=q{i}.{mask};')
    if pixel: assert list(outputs)==['oC0']; lines.append('  return oC0;')
    else:
        assert 'oPos' in outputs
        lines.append('  NativeOutput o;')
        for n in outputs: lines.append(f'  o.{n}='+ (f'saturate({n})' if n.startswith('oD') else n)+';')
        lines.append('  return o;')
    lines.append('}')
    return '\n'.join(lines)+'\n',words,len(inst)

def main():
    ap=argparse.ArgumentParser(); ap.add_argument('--archive',type=Path,required=True); ap.add_argument('--graphics',type=Path,default=Path(__file__).resolve().parents[1]); a=ap.parse_args()
    out=a.graphics/'shaders/native';out.mkdir(parents=True,exist_ok=True)
    records=[]; inc=['/* Generated by graphics/tools/generate_native_shaders.py. */']; total=0
    with zipfile.ZipFile(a.archive) as z:
        for name in sorted(z.namelist()):
            m=re.fullmatch(r'(\w+)_(pso|vso) \2\.msasm',name)
            if not m: continue
            label,stage=m.groups(); source,words,n=generate(z.read(name).decode('cp1252'));total+=n
            stem=label+('_ps' if stage=='pso' else '_vs'); (out/(stem+'.hlsl')).write_text(source,encoding='ascii',newline='\n')
            ident='ns_'+stem;inc.append(f'static const char {ident}_source[]='+'\n'.join(json.dumps(l) for l in source.splitlines(keepends=True))+';')
            inc.append(f'static const u32 {ident}_words[]={{'+','.join(f'0x{v:08x}u' for v in words)+'};')
            records.append((label,stage,ident,n))
    inc.append('static const NSProgram ns_programs[]={')
    for label,stage,ident,n in records: inc.append(f'  {{"{label}",{int(stage=="pso")},{ident}_source,sizeof({ident}_source)-1,{ident}_words,COUNT({ident}_words)}},')
    inc.append('};'); (a.graphics/'modules/native_shader_source.inc').write_text('\n'.join(inc)+'\n',encoding='ascii',newline='\n')
    normal=out/'native_normal_ao_vs.hlsl'
    if normal.exists():
        (a.graphics/'modules/native_normal_ao_vs_source.inc').write_text('/* Generated from native_normal_ao_vs.hlsl. */\nstatic const char ns_ao_vs_source[]=\n'+'\n'.join(json.dumps(l) for l in flatten_shader(normal, a.graphics/'shaders').splitlines(keepends=True))+';\n',encoding='ascii',newline='\n')
    print(f'{len(records)} entries, {total} instructions; all archived assembly opcodes handled')
if __name__=='__main__': main()
