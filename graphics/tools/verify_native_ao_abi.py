#!/usr/bin/env python3
"""Verify augmented native scene SM3 interfaces and resource bindings."""
import argparse
import csv
import hashlib
import struct
from pathlib import Path


SEM = {0: 'P', 1: 'B', 3: 'N', 5: 'T', 10: 'C'}
BASE = set(range(8)) | set(range(12, 16)) | {190}
LIGHT = {16, 17, 18, 39, 41, 43, 46, 48, 50}
BAKED_OUT = 'C0:f C1:f P:f T0:f T1:f T2:f T3:f T4:7'


def expectations():
    rows = {}
    def vs(name, c, ins, outs):
        rows[name] = ('vs_3_0', BASE | set(c), set(), set(ins.split()), set(outs.split()))
    def ps(name, s, ins, ao=False):
        rows[name] = ('ps_3_0', {60,61} if ao else set(), set(s), set(ins.split()), {'oC0:f'})
    vs('NativeNVS', LIGHT, 'P:f N:f', 'P:f C0:f T0:f T1:f T4:7 T5:7')
    vs('NativeT1NVS', LIGHT | {33}, 'P:f N:f T0:f', 'P:f C0:f T0:f T1:f T2:f T4:7 T5:7')
    vs('BakedC1T0VS', (), 'P:f C0:f', BAKED_OUT)
    vs('BakedC2T0VS', (), 'P:f C0:f C1:f', BAKED_OUT)
    vs('BakedC1T1VS', {33}, 'P:f C0:f T0:f', BAKED_OUT)
    vs('BakedT1VS', {29,33}, 'P:f T0:f', BAKED_OUT)
    vs('BakedScaledT2VS', {28,29,33}, 'P:f C0:f T0:f T1:f', BAKED_OUT)
    vs('BakedC1T2VS', {29,33}, 'P:f C0:f T0:f T1:f', BAKED_OUT)
    vs('BakedC2T2VS', {33}, 'P:f C0:f C1:f T0:f T1:f', BAKED_OUT)
    ps('NativeOpaqueGeometryPS', (), 'T4:7')
    for name in ('NativeNGeometry','BakedC1T0Geometry'): ps(name, (), 'C0:f T4:7')
    ps('BakedC2T0Geometry', (), 'C0:f C1:f T4:7')
    for name in ('NativeT1NGeometry','BakedT1Geometry'): ps(name, {0}, 'C0:f T0:f T4:7')
    ps('BakedCallbackGeometry', {0}, 'C0:f T1:f T4:7')
    base = 'C0:f T4:7 VPOS:3'
    ps('NativeNAO', {2,3,4,5}, base+' T0:f T1:f T5:7', True)
    ps('NativeT1NAO', {0,3,4,5}, base+' T0:f T1:f T2:f T5:7', True)
    ps('BakedC1T0AO', {3,4,5}, base+' T0:f T1:f', True)
    ps('BakedC2T0AO', {3,4,5}, base+' C1:f T0:f T1:f', True)
    for name in ('BakedT1AO','BakedT1StrictAO'): ps(name, {0,3,4,5}, base+' T0:f T1:f T2:f', True)
    two = base+' T0:f T1:f T2:f T3:f'
    ps('BakedInvertedAO', {0,1,3,4,5}, two+' C1:f', True)
    for name in ('BakedTerrainAO','BakedCallbackDesertAO'): ps(name, {0,1,3,4,5}, two, True)
    ps('BakedCallbackAO', {0,3,4,5}, two, True)
    return rows


def reg(a):
    return ((a>>28)&7)|((a>>8)&24), a&2047


def semantic(a, mask):
    t=a&15; i=(a>>16)&15
    return SEM[t]+(str(i) if t in (5,10) or i else '')+f':{mask:x}'


def decode(blob, profile):
    assert len(blob)%4==0
    w=struct.unpack('<%dI'%(len(blob)//4),blob)
    assert w[0]==(0xfffe0300 if profile=='vs_3_0' else 0xffff0300)
    i=1;c=set();s=set();ins=set();outs={};writes={};decl_s=set();ctab=0;n=0;real=0
    while i<len(w):
        h=w[i];op=h&65535
        if op==65535:
            assert h==65535 and i==len(w)-1
            break
        if op==65534:
            k=h>>16&32767;assert k and i+k<len(w)
            if w[i+1]==0x42415443:
                ctab+=1;tb=blob[(i+2)*4:(i+k+1)*4];size,_,version,count,off,_,_=struct.unpack_from('<7I',tb)
                assert size==28 and version==w[0] and off+count*20<=len(tb)
                for j in range(count):
                    _,kind,index,num,_,_,_=struct.unpack_from('<IHHHHII',tb,off+j*20)
                    assert kind in (2,3);(c if kind==2 else s).update(range(index,index+num))
            i+=1+k;continue
        k=h>>24&15;assert i+k<len(w);n+=1;real+=op not in (31,81,48,47)
        if op==31:
            assert k==2;a,b=w[i+1:i+3];t,num=reg(b);mask=b>>16&15
            if t==1:ins.add(semantic(a,mask))
            elif t==6:outs[num]=semantic(a,mask)
            elif t==10:decl_s.add(num)
            elif t==17 and num==0:ins.add(f'VPOS:{mask:x}')
            else:raise ValueError((t,num))
        elif k and op not in (81,48,47):
            # Only destination-bearing instructions with an output register
            # can contribute a write. Flow operands cannot name outputs here.
            a=w[i+1];t,num=reg(a);mask=a>>16&15
            if t in (6,8) and a&0x80000000:
                name=outs[num].split(':')[0] if t==6 else 'oC'+str(num)
                writes[name]=writes.get(name,0)|mask
        i+=1+k
    else:raise ValueError('missing END')
    assert ctab==1 and s==decl_s
    out={f'{name}:{mask:x}' for name,mask in writes.items()}
    if profile=='vs_3_0':assert out==set(outs.values())
    return c,s,ins,out,n,real


def main():
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);p.add_argument('receipt',type=Path);a=p.parse_args()
    rows=[]
    for name,(profile,ec,es,ei,eo) in sorted(expectations().items()):
        b=(a.directory/(name+'.bin')).read_bytes();c,s,i,o,n,real=decode(b,profile)
        assert (c,s,i,o)==(ec,es,ei,eo),(name,c,s,i,o,ec,es,ei,eo)
        rows.append([name,profile,len(b),n,real,','.join(map(str,sorted(c))),','.join(map(str,sorted(s))),','.join(sorted(i)),','.join(sorted(o)),hashlib.sha256(b).hexdigest()])
    with a.receipt.open('w',newline='') as f:
        w=csv.writer(f,lineterminator='\n');w.writerow(['entry','profile','bytes','instruction_tokens','non_declaration_tokens','ctab_float_registers','ctab_and_decl_samplers','input_masks','output_masks','bytecode_sha256']);w.writerows(rows)
    print(f'PASS {len(rows)} augmented entries: CTAB, sampler declarations, input/output masks; token counts not D3D instruction slots')


if __name__=='__main__':main()
