"""Pinned reciprocal-rate consumers: local arithmetic and callback anchors."""
import hashlib,re,struct,subprocess,sys,tempfile
from pathlib import Path
from zipfile import ZipFile
SHA='97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
# callback entry, vtable +4 slot (0 for direct entry), site/store pairs
GROUPS=(
(0x455a20,0x8a1724,((0x455a60,0x455a66),)),
(0x456100,0x8a18f4,((0x4562f2,0x4562fb),)),
(0x456520,0x8a189c,((0x456581,0x456590),)),
(0x456c50,0x8a17f4,((0x456c7b,0x456c84),)),
(0x457e50,0x8a1858,((0x458412,0x45841b),)),
(0x4587a0,0x8a1808,((0x458bb4,0x458bbd),)),
(0x458e20,0x8a17cc,((0x45927e,0x459287),(0x4593ab,0x4593b4))),
(0x459810,0x8a170c,((0x45991f,0x459925),(0x459955,0x45995e))),
(0x459ca0,0x8a16a4,((0x45a1bf,0x45a1c8),)),
(0x45a7e0,0x8a181c,((0x45a84e,0x45a857),(0x45a89c,0x45a8a5))),
(0x45aa20,0x8a17e0,((0x45aa47,0x45aa50),)),
(0x45ade0,0x8a17a4,((0x45ade0,0x45ade9),)),
(0x45afb0,0x8a1790,((0x45afc8,0x45afd1),(0x45b1ba,0x45b1c3),(0x45b1e4,0x45b1ed))),
(0x45b3f0,0x8a16dc,((0x45b4c8,0x45b4d1),)),
(0x45ba70,0x8a1904,((0x45bbcc,0x45bbd5),(0x45bdb5,0x45bdbe))),
(0x45c220,0x8a1748,((0x45c466,0x45c46c),)),
(0x45c6c0,0x8a1868,((0x45c6c0,0x45c6d8),(0x45c6e8,0x45c6f1),(0x45c96e,0x45c977))),
(0x45cce0,0x8a18ac,((0x45ccfc,0x45cd02),(0x45ce84,0x45ce8d))),
(0x470470,0,((0x4706dd,0x4706e9),)),
)
with ZipFile(sys.argv[1]) as z:data=z.read('PsuIlluminusOff.exe')
assert hashlib.sha256(data).hexdigest()==SHA
with tempfile.TemporaryDirectory() as d:
    p=Path(d)/'off.exe';p.write_bytes(data)
    asm=subprocess.check_output(['objdump','-d','-Mintel','--no-show-raw-insn',str(p)],text=True)
rows=[(int(m[1],16),m[2]) for l in asm.splitlines() if (m:=re.match(r'^\s*([0-9a-f]+):\s+(.+)$',l))]
ins=dict(rows);sites=[]
for entry,slot,pairs in GROUPS:
    if slot:assert struct.unpack_from('<I',data,slot-0x853000+0x451c00)[0]==entry
    else:assert [a for a,s in rows if s=='call   0x470470']==[0x46defe]
    for a,b in pairs:
        sites.append(a);assert ins[a] in ('fld    DWORD PTR ds:0x9a383c','fsub   DWORD PTR ds:0x9a383c')
        dst=re.fullmatch(r'fstp?\s+DWORD PTR (\[\w+\+0x[0-9a-f]+\])',ins[b])[1]
        if ins[a].startswith('fld'):
            assert any(s==f'fadd   DWORD PTR {dst}' for x,s in rows if a<x<b)
        else:assert any(s==f'fld    DWORD PTR {dst}' for x,s in rows if a-8<=x<a)
        print(f'{entry:06x}\t{slot:06x}\t{a:06x}\t{b:06x}\t{dst}\t'+('subtract' if ins[a].startswith('fsub') else 'add'))
assert sorted(sites)==[a for a,s in rows if '0x9a383c' in s and not s.startswith('fstp')]
assert [a for a,s in rows if '0x9a383c' in s and s.startswith('fstp')]==[0x46e66f,0x5ed794]
assert len(sites)==28
print('28 local fractional accumulators; 18 callback slots and one direct entry verified. No lifetime or runtime closure.')
