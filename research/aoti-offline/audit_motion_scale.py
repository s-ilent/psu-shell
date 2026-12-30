"""B-R batch 02: pinned local motion-scale and count-derived time receipts."""
import hashlib,re,struct,subprocess,sys,tempfile
from pathlib import Path
from zipfile import ZipFile
SHA='97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
# Each motion-scale consumer: site, observed downstream instruction address.
# Local role evidence only, not proof of object ownership or callback cadence.
MOTION={
'conversion': '42616e:42618a 426cce:426cea 42e7eb:42e826 42ed6a:42ed8b 4e0d56:4e0d65 632380:63238b 63ad76:63ad87',
'prediction': '42dae2:42daeb 430e6c:430e82 5539b8:5539c7',
'motion_call': '4e8437:4e8443 4fa76f:4fa792',
'accumulation': '4486b3:4486b3 459422:459422 470845:470845 470fce:470fce 616850:616850 6420f2:6420f2 6422f2:6422f2 64619e:64619e 6473f6:6473f6 6510e8:6510e8 654d27:654d27 65a825:65a825 660fad:660fad 660ffd:660ffd 66104a:66104a 661091:661091 6610f1:6610f1 661141:661141 6688ff:6688ff 66d1e3:66d1e3 66d207:66d207 66d794:66d794 66d830:66d830 66d8ad:66d8ad 66e5d8:66e5d8 6715d3:6715d3 674567:674567 685658:685658 69096b:69096b',
'menu_phase': '65fcd8:65fcd8 65fd0c:65fd0c 65fd2e:65fd2e 65fd54:65fd54',
'event_window': '698c4c:698c4c 698cbd:698cc6',
}
BASE='563e27 563e61 563ea0 563ee2 563f22 563f46 56405e 5640ad 5640e3 564111 5641a0 5642b2 5642da'
DERIVED='56ef6b 57185a 571c7d 571d0e 588d60 5891b0 5899f0 58a24e 58e4b2 58ea99 58eb19 58ec48 58ec93 592b5e 592ba9 592cd6 592d97 595e1b 595e35 595e63 5a64aa 5a6941'
MENU='65fcec 65fd18 65fd66 65fe92 65fffa'
BLEND='651e1b 651e5f 651f29 651f44'
PERIOD='406427 40dcf2'
with ZipFile(sys.argv[1]) as z:data=z.read('PsuIlluminusOff.exe')
assert hashlib.sha256(data).hexdigest()==SHA
with tempfile.TemporaryDirectory() as d:
    p=Path(d)/'off.exe';p.write_bytes(data)
    asm=subprocess.check_output(['objdump','-d','-Mintel','--no-show-raw-insn',str(p)],text=True)
rows=[(int(m[1],16),m[2]) for l in asm.splitlines() if (m:=re.match(r'^\s*([0-9a-f]+):\s+(.+)$',l))]
ins=dict(rows);idx={a:i for i,(a,s) in enumerate(rows)}
def window(a,n=10):return rows[idx[a]:idx[a]+n]
def sites(s):return [int(x,16) for x in s.split()]
seen=set()
for role,pairs in MOTION.items():
    for pair in pairs.split():
        a,b=(int(x,16) for x in pair.split(':'));assert a not in seen;seen.add(a)
        assert '0x9a3838' in ins[a] and b in ins,(hex(a),hex(b))
        w=window(a,16);ops=[s for _,s in w]
        if role=='conversion':assert 'call   0x7eb44c' in ops and (ins[b].startswith(('mov ','add ')))
        elif role=='prediction':assert any(s.startswith('fmul ') for s in ops)
        elif role=='motion_call':assert ins[b].startswith('call ')
        elif role=='accumulation':
            # Direct float accumulator, same memory operand before and after.
            if ins[a].startswith('fsub '):
                src=next(s.split('PTR ')[1] for _,s in rows[idx[a]-4:idx[a]] if s.startswith('fld '))
            else:src=next(s.split('PTR ')[1] for s in ops if s.startswith('fadd '))
            assert any(s.startswith(('fst ','fstp ')) and s.endswith('PTR '+src) for s in ops),(hex(a),src)
        print(f'{role}\t{a:06x}\t'+ ' | '.join(s for _,s in w[:9]))
assert seen|{0x46e669,0x5ed78e,0x4f8940,0x4fee9b}=={a for a,s in rows if '0x9a3838' in s}
for a in sites(BASE+' '+DERIVED):
    ops=[s for _,s in window(a,10)];assert '0x9a3834' in ops[0] and 'fmul   DWORD PTR ds:0x909bac' in ops
    if a not in (0x563ee2,0x5642b2,0x5642da):assert any(re.fullmatch(r'fimul\s+DWORD PTR \[\w+\+0x60\]',s) for s in ops),hex(a)
    else:assert 'call   0x7eb44c' in ops
assert ins[0x563ff3]=='inc    eax' and ins[0x563ff4]=='cmp    eax,0x7fffff00' and ins[0x563ff9]=='mov    DWORD PTR [ecx+0x60],eax'
assert ins[0x564017]=='add    edx,eax' and ins[0x564019]=='mov    DWORD PTR [ecx+0x60],edx'
for a in sites(MENU+' '+PERIOD+' '+BLEND):assert '0x9a3834' in ins[a]
assert ins[0x651f34]=='cmp    eax,0x4' and ins[0x651f39]=='mov    eax,0x3' and ins[0x651f3e]=='fld    DWORD PTR [esp+eax*4+0x8]' and ins[0x651f44]=='fdiv   DWORD PTR ds:0x9a3834'
assert ins[0x66707a]=='mov    DWORD PTR [edi+0x1a0],ecx' and ins[0x666e96]=='fcomp  DWORD PTR [esi+0x19c]' and ins[0x666eb9]=='fstp   DWORD PTR [esi+0x19c]'
for a,v in ((0x909c40,32768.),(0x909be0,512.),(0x909d08,27.),(0x90a030,58.)):
    assert struct.unpack_from('<f',data,a-0x853000+0x451c00)[0]==v
print(f'{len(seen)} remaining motion-scale sites; {len(sites(BASE+" "+DERIVED))} count-derived time sites; blend and periodic receipts PASS')
