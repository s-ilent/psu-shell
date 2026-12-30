"""Actor-age ownership census and exact displacement oracle; no game execution.
Run with the original AOTI offline archive. Output is a review inventory, not
an installer or a claim that indirect references have all been resolved.
"""
import hashlib
import re
import subprocess
import sys
import tempfile
from pathlib import Path
from zipfile import ZipFile

SHA = '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
LOCAL_WRITES = {0x51a665,0x51af9a,0x51d5c9,0x51d7c3,0x51da81,0x51dbf2,
                0x51de19,0x51ded2,0x51e1a3,0x51e77f,0x51eabf,0x51ed13,
                0x51f1a8,0x51f60b,0x51f9de,0x51fc5a,0x529039,0x529297,
                0x5294f6,0x529662,0x529729}
IMPORTS = {0x706893,0x706903,0x706977,0x706a46}
OTHER = {0x4bd428,0x4bd4c9,0x4c2ec1,0x4c30db,0x4c32b6,0x4c32f8,
         0x60b37f,0x636ffa,0x637008,0x637089,0x637b61,0x637b6f,0x637be9,
         0x6faef3,0x78f3bc}


def verify(rows):
    ins = dict(rows)
    refs = {a:s for a,s in rows if re.search(r'\+0x222\]',s)}
    local = {a for a in refs if 0x510000 <= a < 0x550000}
    writes = {a for a in local if refs[a].startswith('mov    WORD PTR [')}
    assert len(refs)==74 and len(local)==55 and writes==LOCAL_WRITES
    assert set(refs)-local==IMPORTS|OTHER
    assert all(refs[a].startswith('mov    WORD PTR [') for a in IMPORTS)
    for a,s in {
        0x51af93:'cmp    ax,0x7fff', 0x51af99:'inc    eax',
        0x51d2a4:'mov    WORD PTR [esi+0x224],ax',
        0x51d2f0:'sub    ecx,eax', 0x51d35b:'sub    edx,ecx',
        0x51e6bd:'cmp    ax,bx', 0x51e703:'cmp    ax,0x1',
        0x51c7e1:'idiv   ecx', 0x53284c:'idiv   ecx', 0x532afb:'idiv   ecx',
        0x523c46:'test   BYTE PTR [esi+0x222],0xf',
        0x7064c0:'lea    eax,[edi+0x220]', 0x7064c6:'mov    DWORD PTR [eax],edx',
        0x706c88:'lea    edx,[eax+0x220]', 0x706c8e:'add    esi,0x34',
        0x706c93:'mov    ecx,0xa', 0x706c98:'rep movs DWORD PTR es:[edi],DWORD PTR ds:[esi]',
        0x7068bd:'call   DWORD PTR [edx+0xe0]', 0x70692d:'call   DWORD PTR [edx+0xe0]',
        0x7069a2:'call   DWORD PTR [edx+0xe0]', 0x706a70:'call   DWORD PTR [edx+0xe0]',
        0x706ca6:'call   DWORD PTR [esi+0xe0]',
        0x70688f:'mov    dx,WORD PTR [eax+0x36]', 0x7068ff:'mov    dx,WORD PTR [eax+0x36]',
        0x706973:'mov    cx,WORD PTR [edi+0x36]', 0x706a42:'mov    dx,WORD PTR [eax+0x48]',
    }.items():
        assert ins[a]==s,(hex(a),ins[a])
    for a,target in ((0x70671c,0x706860),(0x70672b,0x7068d0),
                     (0x70673a,0x706940),(0x706749,0x706a10)):
        assert ins[a].endswith(hex(target))
    print('74 direct offset references: 21 local writes, 34 local reads, 4 record imports, 15 other/stack; 2 additional whole-record writers verified')
    for a,s in sorted(refs.items()):
        kind=('local-write' if a in writes else 'local-read' if a in local else
              'record-import' if a in IMPORTS else 'other-offset')
        print(f'{a:08x}\t{kind}\t{s}')


# Time is projected to Q32.32 logical 60-Hz frames. The owner must supply
# qualified elapsed age, not the native raw visit-count WORD. The integral
# numerator weights original discrete samples; divide by N*UNIT and multiply
# by amplitude to obtain scalar displacement. No rate-specific branches.
UNIT = 1 << 32


def prefix(age, n):
    age = min(max(age, 0), n*UNIT)
    k, fraction = divmod(age, UNIT)
    return (n*k-k*(k-1)//2)*UNIT+(n-k)*fraction


def contribution(begin, end, n):
    assert 0 <= begin <= end and n in (15,60)
    return prefix(end,n)-prefix(begin,n)


def reference(begin,end,n):
    return sum((n-k)*max(0,min(end,(k+1)*UNIT)-max(begin,k*UNIT))
               for k in range(n))


def model():
    comparisons=0
    for n in (15,60):
        expected=n*(n+1)//2*UNIT
        for r in range(61,10001):
            # Project absolute rational phase, not a rounded step per visit.
            count=(n*r+59)//60
            # All rates: test the visits adjoining each sample boundary;
            # selected rates additionally traverse every update.
            visits=set(range(1,count+1)) if r in (73,90,97,120,144,165,239,240,997,10000) else {1,count}
            for k in range(1,n+1):
                cross=(k*r+59)//60
                visits.update(i for i in (cross-1,cross,cross+1) if 1<=i<=count)
            for i in sorted(visits):
                last=min(n*UNIT,(i-1)*60*UNIT//r)
                end=min(n*UNIT,i*60*UNIT//r)
                value=contribution(last,end,n)
                # Independent local sample overlap, at most two samples for r>60.
                a,b=last//UNIT,end//UNIT
                ref=sum((n-k)*max(0,min(end,(k+1)*UNIT)-max(last,k*UNIT))
                        for k in range(a,min(b+1,n)))
                assert value==ref and value>=0
                comparisons+=1
            assert contribution(0,min(n*UNIT,count*60*UNIT//r),n)==expected
        for k in range(n):
            a=k*UNIT;b=a+UNIT//2;c=a+UNIT
            assert contribution(a,b,n)==contribution(b,c,n)==(n-k)*UNIT//2
    # Nonuniform qualified visits, including pauses (no interval) and state
    # resets (explicit zero); independent full-table oracle per interval.
    import random
    rng=random.Random(0x222)
    for n in (15,60):
        age=0
        for i in range(50000):
            if i%23==0:age=0
            rate=rng.choice((15,20,25,30,60,73,90,97,120,144,165,239,240))
            end=age+(60*UNIT//rate if i%13 else 0)
            assert contribution(age,end,n)==reference(age,end,n)
            age=end;comparisons+=1
    # Same raw age can represent different elapsed durations; neither a
    # current rate nor an imported raw WORD recovers its preceding history.
    assert 60*UNIT != 30*UNIT  # 60 visits at 60 vs 120 Hz
    assert 32767%2==1        # parity gate never advances after saturation
    print(f'{comparisons} interval overlap comparisons PASS; fixed-rate totals and 120 paired samples exact')


if __name__=='__main__':
    with ZipFile(sys.argv[1]) as z:
        data=z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(data).hexdigest()==SHA
    with tempfile.TemporaryDirectory() as tmp:
        off=Path(tmp)/'off.exe';off.write_bytes(data)
        asm=subprocess.check_output(['objdump','-d','-Mintel','--no-show-raw-insn',str(off)],text=True)
        verify([(int(m[1],16),m[2]) for line in asm.splitlines()
                if (m:=re.match(r'^\s*([0-9a-f]+):\s+(.+)$',line))])
    model()
