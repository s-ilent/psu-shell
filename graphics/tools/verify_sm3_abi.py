import argparse
import hashlib
import json
from pathlib import Path
import struct
import csv

SEM = {0:'P',1:'B',3:'N',5:'T',10:'C'}


def reg(a):
    return ((a>>28)&7)|((a>>8)&24), a&2047


def semantic(a):
    t=a&15; i=(a>>16)&15
    return SEM[t]+(str(i) if t in (5,10) or i else '')


def decode(blob, pixel):
    assert len(blob)%4 == 0
    words=struct.unpack('<%dI'%(len(blob)//4),blob)
    assert words[0] == (0xffff0300 if pixel else 0xfffe0300)
    i=1; constants=set(); samplers=set(); inputs={}; outputs={}; defs=set(); reads=set(); sampled=set(); sampler_decl=set(); written={}; decl_out={}; n=0; ctab=0
    while i<len(words):
        h=words[i]; op=h&65535
        if op==65535:
            assert h==65535 and i==len(words)-1
            break
        if op==65534:
            k=(h>>16)&32767
            assert k and i+k<len(words)
            if words[i+1]==0x42415443:
                ctab+=1
                tb=blob[(i+2)*4:(i+k+1)*4]
                size,creator,version,count,offset,flags,target=struct.unpack_from('<7I',tb)
                assert size==28 and version==words[0] and offset+count*20<=len(tb)
                for j in range(count):
                    _,kind,idx,cnt,_,_,_=struct.unpack_from('<IHHHHII',tb,offset+j*20)
                    if kind==2:constants.update(range(idx,idx+cnt))
                    elif kind==3:samplers.update(range(idx,idx+cnt))
                    else:raise ValueError(f'unexpected CTAB register set {kind}')
            i+=k+1
            continue
        k=h>>24&15; assert i+k<len(words)
        ops=words[i+1:i+1+k]; n+=1
        if op==31:
            assert k==2
            t,num=reg(ops[1]);mask=ops[1]>>16&15
            if t==1:inputs[semantic(ops[0])]=mask
            elif t==6:
                outputs[semantic(ops[0])]=mask;decl_out[num]=semantic(ops[0])
            elif t==10:sampler_decl.add(num)
            else:raise ValueError(f'unexpected declaration {t}')
        elif op==81:
            assert k==5;defs.add(reg(ops[0])[1])
        else:
            # This corpus has straight-line ALU, texture and comparison instructions.
            # Reject unfamiliar opcodes rather than assuming operand layout.
            assert op in (1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,18,19,32,35,36,37,46,66,88,90), op
            assert k>=2
            t,num=reg(ops[0]);mask=ops[0]>>16&15
            if t==6:written[decl_out[num]]=written.get(decl_out[num],0)|mask
            elif t==8:written['oC'+str(num)]=written.get('oC'+str(num),0)|mask
            for w in ops[1:]:
                assert w&0x80000000 and not w&0x2000, hex(w)
                t,num=reg(w)
                if t==2:reads.add(num)
                if t==10:sampled.add(num)
        i+=k+1
    else:raise ValueError('missing END')
    assert ctab==1 and not (constants&defs)
    assert reads-defs==constants and sampled==sampler_decl==samplers
    if not pixel:assert written==outputs,(written,outputs)
    return constants,samplers,inputs,written,n


def nums(s):return {int(x) for x in s.split(',') if x}


def output_sem(s):
    return s.replace('oPos','P').replace('oD','C').replace('oT','T')


def main():
    p=argparse.ArgumentParser();p.add_argument('directory',type=Path);p.add_argument('expectations',type=Path);p.add_argument('receipt',type=Path);a=p.parse_args()
    rows=[]
    for line in a.expectations.read_text().splitlines():
        entry,c,s,ins,outs=line.split('|');pixel=entry.endswith('PS')
        expected={output_sem(k):sum(1<<'xyzw'.index(x) for x in v) for k,v in (x.split(':') for x in outs.split(','))}
        blob=(a.directory/(entry+'.bin')).read_bytes()
        constants,samplers,inputs,outputs,n=decode(blob,pixel)
        assert constants==nums(c) and samplers==nums(s),(entry,constants,samplers,c,s)
        assert set(inputs)==set(filter(None,ins.split(','))),(entry,inputs,ins)
        assert outputs==expected,(entry,outputs,expected)
        rows.append([entry,'ps_3_0' if pixel else 'vs_3_0',len(blob),n,','.join(map(str,sorted(constants))),','.join(map(str,sorted(samplers))),','.join(f'{k}:{v:x}' for k,v in sorted(inputs.items())),','.join(f'{k}:{v:x}' for k,v in sorted(outputs.items())),hashlib.sha256(blob).hexdigest()])
    assert len(rows)==35 and len({r[0] for r in rows})==35
    with a.receipt.open('w',newline='') as f:
        w=csv.writer(f,lineterminator='\n');w.writerow(['entry','profile','bytes','instruction_count_including_dcl_def','external_float_registers','samplers','input_masks_hex','output_masks_hex','bytecode_sha256']);w.writerows(sorted(rows))
    print(f'PASS {len(rows)} SM3 entry points: CTAB, actual external register reads, sampler declarations/operands, input semantics, output masks; {sum(r[2] for r in rows)} bytes')


if __name__=='__main__':main()
