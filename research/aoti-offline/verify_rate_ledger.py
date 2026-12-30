"""Local-only native rate ledger coverage gate. Never runs or writes the game.
Use --refresh only after editing the canonical work ledger; derived views only.
"""
import argparse
import collections
import csv
import hashlib
import re
import struct
import subprocess
import tempfile
from pathlib import Path
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parent
SHA = '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
COUNTS = {'R:9a3824':52,'R:9a382c':593,'R:9a3830':203,'R:9a3834':193,
          'R:9a3838':51,'R:9a383c':30,'R:9a3840':3,'R:9a3844':83,
          'R:a6c610':4,'R:a6c618':3,'R:a6be80':5,'R:a6be84':5,
          'R:a6c9a0':5,'R:a6c9a4':5,'C:46e630':27,'C:75b480':7,'C:553df0':258}
STATES = ('prototype','candidate','traced','partial','unreviewed','gate','closed','excluded')


def load(path):
    with path.open(newline='',encoding='utf-8') as f:
        return list(csv.DictReader(f,delimiter='\t'))


def key(row):
    return row['kind']+':'+row['operand_or_target']+'@'+row['instruction_va']


def verify_index(archive,index):
    with ZipFile(archive) as z:
        data=z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(data).hexdigest()==SHA,'wrong executable'
    code=data[0x400:0x44fc00]
    with tempfile.TemporaryDirectory() as tmp:
        exe=Path(tmp)/'off.exe';exe.write_bytes(data)
        asm=subprocess.check_output(['objdump','-d','-Mintel','--no-show-raw-insn',str(exe)],text=True)
    found={k:[] for k in COUNTS}
    for line in asm.splitlines():
        m=re.match(r'^\s*([0-9a-f]+):\s+(.+)$',line)
        if not m:continue
        va=int(m[1],16);inst=m[2]
        for operand in set(re.findall(r'\b0x([0-9a-f]+)\b',inst)):
            k='R:'+operand
            if k in found:found[k].append(f'{va:06x}')
        call=re.fullmatch(r'call\s+0x([0-9a-f]+)',inst)
        if call and 'C:'+call[1] in found:found['C:'+call[1]].append(f'{va:06x}')
    expected=[]
    for k,count in COUNTS.items():
        assert len(found[k])==count,k
        if k.startswith('R:'):assert code.count(struct.pack('<I',int(k[2:],16)))==count,k
        expected.extend(k+'@'+va for va in found[k])
    assert [key(r) for r in index]==expected,'reference index drift or transcription error'
    assert len(set(expected))==len(expected),'duplicate reference'
    print(f'{len(expected)} exact native references/calls verified against pinned PE')


def assign(index,work):
    ids={r['id']:r for r in work}
    assert len(ids)==len(work),'duplicate work ID'
    keys=[key(r) for r in index];valid=set(keys);assigned={};rest=[]
    assert len(valid)==len(keys),'duplicate reference key'
    def claim(k,id):
        assert k in valid,('unknown reference',k,id)
        assert k not in assigned,('duplicate assignment',k,id,assigned.get(k))
        assigned[k]=id
    for r in work:
        id=r['id'];assert r['state'] in STATES,id
        assert r['priority'] in ('P0','P1','P2'),id
        assert r['closure'].strip() and r['owner'].strip(),id
        if r['state'] in ('closed','excluded'):
            assert r['closure_receipt'].strip() not in ('','-'),('missing closure receipt',id)
            assert r['evidence_level'] in ('proof','runtime','review'),('missing closure evidence level',id)
        for sel in r['selectors'].split(';'):
            if sel=='-':continue
            if sel.startswith('rest:'):
                k=sel[5:];assert k in COUNTS,k
                assert not any(p==k for _,p in rest),('duplicate remainder',k)
                rest.append((id,k));continue
            k,v=sel.split('@');assert k in COUNTS,k
            matches=[x for x in keys if x.startswith(k+'@')] if v=='*' else [k+'@'+a for a in v.split(',')]
            assert matches,('empty explicit selector',sel)
            for x in matches:claim(x,id)
    for id,k in rest:
        for x in keys:
            if x.startswith(k+'@') and x not in assigned:claim(x,id)
    assert set(assigned)==valid,('unassigned refs',sorted(valid-set(assigned)))
    counts=collections.Counter(assigned.values())
    for r in work:
        if r['id'].startswith('U') and r['state'] in ('closed','excluded'):
            assert counts[r['id']]==0,('discovery queue not empty',r['id'])
    return assigned,counts


def derived(index,work):
    assigned,counts=assign(index,work)
    joined='kind\toperand_or_target\tinstruction_va\twork_id\n'+''.join(
        '\t'.join((r['kind'],r['operand_or_target'],r['instruction_va'],assigned[key(r)]))+'\n' for r in index)
    states=collections.Counter(r['state'] for r in work)
    unreviewed=sum(counts[r['id']] for r in work if r['id'].startswith('U') and r['id']!='U06')
    report=['# Native-rate ledger — current status','',
            'Generated from `rate-work-ledger.tsv` and `rate-reference-index.tsv`; do not edit manually.', '',
            f'**{len(work)} work packages; {states["closed"]} closed; {states["excluded"]} excluded.**', '',
            f'Original direct timing references still in unclassified queues: **{unreviewed} / 1215**. Task constructor queue: **{counts["U06"]} / 258**.', '',
            'These counts are reference/call sites, not unique functions or proof of correctness. Assigned sites may still be partial, prototypes or candidates.', '',
            '| State | Work packages |','|---|---:|']
    report += [f'| {s} | {states[s]} |' for s in STATES]
    report += ['', '| ID | Priority | Domain | State | Evidence level | Indexed sites | Owner | Next closure criterion |',
               '|---|---|---|---|---|---:|---|---|']
    for r in work:
        report.append('| '+' | '.join((r['id'],r['priority'],r['domain'],r['state'],r['evidence_level'],str(counts[r['id']]),r['owner'],r['closure']))+' |')
    report += ['', 'Canonical ledger contains the exact anchors, selectors, evidence paths and closure receipts. See [scope and finish criteria](RATE-LEDGER.md).']
    return joined,'\n'.join(report)+'\n'


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('archive',type=Path)
    p.add_argument('--index-only',action='store_true')
    p.add_argument('--refresh',action='store_true')
    args=p.parse_args()
    index=load(ROOT/'rate-reference-index.tsv');verify_index(args.archive,index)
    if args.index_only:return
    work=load(ROOT/'rate-work-ledger.tsv');joined,report=derived(index,work)
    for name,expected in (('rate-reference-ledger.tsv',joined),('RATE-LEDGER-STATUS.md',report)):
        path=ROOT/name
        if args.refresh:path.write_text(expected,encoding='utf-8')
        else:assert path.read_text(encoding='utf-8')==expected,('derived view stale',name)
    print('Work IDs, disjoint coverage, closure receipts and derived views PASS')


if __name__=='__main__':main()
