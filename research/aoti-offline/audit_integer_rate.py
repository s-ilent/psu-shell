"""Batch 04: local integer-rate consumer receipts; no execution or edits of PE."""
import hashlib,re,struct,subprocess,sys,tempfile
from pathlib import Path
from zipfile import ZipFile
SHA='97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
GROUPS='''I01 40208f 403eab 40421a 404dd8 40585a 40ac08
I02 40bf96 4ffdf1 4ffedf 4fff79 4ffffe
I03 41b760 41c26d 41e825
I04 421d65 42d8f1 427fe1 42a323 432a40 4247a9 430c35
I05 4397ad 4397bc 4397c9 4399a8 439a51 43a297 43a2a6 43a2b0 43aff3
I06 44bce1 44eb91 4501dd 452039 4523a5 453363 45f552 45fa92 45fc81
L06 472204 4723a3
F03 47762d
I07 484fb3 4b4500 4d57a6
L10 4da423
L11 4de0e0 4de210 4de309 4de33b
M04 4e0cab 4e0d04
I08 4e13a3 4e1999 4e23e9 4e3faa 4e401f 4e44b2 4e4535 4e4585 4e47c4 4e4ace 4e4e7b 4e5398 4e6067 4e69f5 4e6a12
I09 516be3 518035 51c7d7 51d6d8 52f8bc 531ff0 532842
T09 5273a0
I10 55fd7a 55fde1 5c8aef
I11 5e5dd0
S13 5fed9c 5fedb1
I12 6002ab 600d63 6011e4 601223 602518 602725 60283f 60293b 602d51 603824 603886 603d71 603da0 605d50 605dba 607e15 607f96 6083a2 60843d 6084ac 608533 6085f7
I13 60c1e9 60c2c1 60c2e9 60c5c9 60c606 60c6a2 60c921 60c93d 60ef90 60efb2 60efd1
I14 61da25 61dacc 61db76
I15 621ff0 622069 6268c5 627d49 627f71 628c78 628d0e 628d5d 629122 62929c 62a51b 62a9a3 62cd49 62ce6d
I16 6394b4
I17 642f85 64307c 6431c3 6437a3 6463c3 6ac9fe 6acaac
I18 6b0739 6b4b1e 6b54ea 6b9978 6bbf65 6c168e
I19 84f810 84f830 84fc30 84fc40 84fe80 84fe90 84fea0 84feb0 84fec0'''
with ZipFile(sys.argv[1]) as z:data=z.read('PsuIlluminusOff.exe')
assert hashlib.sha256(data).hexdigest()==SHA
with tempfile.TemporaryDirectory() as d:
    p=Path(d)/'off.exe';p.write_bytes(data)
    asm=subprocess.check_output(['objdump','-d','-Mintel','--no-show-raw-insn',str(p)],text=True)
rows=[(int(m[1],16),m[2]) for l in asm.splitlines() if (m:=re.match(r'^\s*([0-9a-f]+):\s+(.+)$',l))]
ins=dict(rows);idx={a:i for i,(a,s) in enumerate(rows)}
seen=set()
print('work_id\tsite\tlocal_receipt')
for line in GROUPS.splitlines():
    group,*sites=line.split()
    for s in sites:
        a=int(s,16);assert a not in seen and '0x9a3830' in ins[a];seen.add(a)
        print(f'{group}\t{s}\t'+' | '.join(f'{v:06x} {t}' for v,t in rows[idx[a]:idx[a]+16]))
assert len(seen)==154 and sum('0x9a3830' in s for _,s in rows)==203
if len(sys.argv)>2:assert seen=={int(x,16) for x in Path(sys.argv[2]).read_text().split()}
for a,b,c,target in ((0x404226,0x40422a,0x404242,0x404248),(0x404de4,0x404de8,0x404e03,0x404e09),(0x405866,0x40586a,0x405888,0x4058f6)):
    assert ins[a]=='idiv   ecx' and ins[b]==f'jle    0x{target:x}'
    assert '0x1f0]' in ins[c] and b<c<target
assert ins[0x603d7c]=='movsx  edx,ax' and ins[0x603d81]=='je     0x603d92' and ins[0x603d83]=='inc    WORD PTR [edi+0x8fa]'
assert ins[0x51d6e2]=='cmp    WORD PTR [edi+0x222],ax'
assert ins[0x51c7d0]=='cmp    eax,0x7fff' and ins[0x51c7e1]=='idiv   ecx'
assert ins[0x4da440]=='idiv   ecx' and ins[0x4da438]=='jg     0x4da452'
assert ins[0x4d57b6]=='idiv   ecx' and ins[0x4d57cb]=='mov    WORD PTR [ebx+0xba],ax'
assert ins[0x4e44d0]=='fidiv  DWORD PTR [esp+0x10]'
for pos,a,g,n in ((0x52db70,0x84f810,0xd61d1c,2),(0x52dbe8,0x84fc30,0xd66d4c,2),(0x52dc30,0x84fe80,0xd6b12c,5)):
    entries=struct.unpack_from('<'+'I'*n,data,pos)
    assert entries[0]==a
    for i,entry in enumerate(entries):
        assert entry in seen and any(f'0x{g+4*i:x},eax' in s for _,s in rows[idx[entry]:idx[entry]+8])
        refs=[v for v,s in rows if f'0x{g+4*i:x}' in s]
        print(f'cache\t{g+4*i:06x}\t'+','.join(f'{v:06x}' for v in refs))
assert struct.unpack_from('<f',data,0x90997c-0x853000+0x451c00)[0]==2.5
# At a fixed rate the three quotient gates deliberately execute only for <=60.
for hz in range(1,10001):assert (60//hz>0)==(hz<=60)
# Equality-only signed age cannot reach a reduced threshold until wrap/reset.
assert not any(i==60 for i in range(90,32768))
assert 30*1093>32767 and (10*6554)&0xffff==4
print('154 local receipts; 203 exact integer-rate reference count; 3 quotient gates; equality/WORD limits; 9 initializer pointers and consumers PASS',file=sys.stderr)
