#!/usr/bin/env python3
"""Read-only producer candidates; context matches are NOT patch receipts."""
import argparse
from collections import Counter, defaultdict, deque
import json
from pathlib import Path
import re
import struct
import subprocess

from compare_ui_profiles import compare as compare_rtti, identity, EXPECTED_SHA, ONLINE_SHA, OFF_RANGE, ON_RANGE
from verify_ui_sinks import compare as compare_sinks

ROOT = Path(__file__).resolve().parent
WINDOW = 64

# Vtable +10, method start, body length and three call offsets. Each method
# is independently anchored by a matched RTTI table and all bytes are checked
# except the three rel32 operands, whose exact destinations are checked.
ROOT_METHODS = '''
8ad3d4 896114 495640 4955c0 2d e 19 23
8bbb1c 8a48d4 59f360 59fe50 34 12 20 2a
8bcf48 8a5d00 5acac0 5ad630 2e f 1a 24
8bd224 8a5fdc 5ae850 5af3c0 44 17 25 2f
8bdcfc 8a6ab4 5aeb80 5af6f0 44 17 25 2f
8bf5a4 8a835c 5c2050 5c2b50 2e f 1a 24
8bf89c 8a8654 5c7320 5c7de0 39 17 25 2f
8c8b64 8b1a24 61aec0 61bd00 34 12 20 2a
8e8330 8d11f0 64a640 64b620 2e f 1a 24
8bc838 8a55f0 64dd00 5aa370 34 15 20 2a
8b6ea4 89fbfc 5727b0 573050 57 34 42 4c
8b695c 89f6b4 573780 574010 44 22 30 3a
8b733c 8a0094 574f50 5757f0 3d 1b 29 33
8bba14 8a47cc 59ebf0 59f6a0 52 30 3e 48
8bd11c 8a5ed4 5ae330 5aeea0 3f 1c 2a 34
8e84a4 8d1324 64a430 64b410 3c 1d 28 32
8e8890 8d1750 64da20 64ea00 4a 23 2e 38
8ebb68 8d4a30 6a1b10 6a2190 2e f 1a 24
8bff0c 8a8cc4 5ca4c0 5caf80 6d 1a 25 2f 4d 58 62
'''


def inventory():
    lines = (ROOT/'producer_inventory.txt').read_text().splitlines()
    result = []
    for head, body in zip(lines[::2], lines[1::2]):
        name, a, b = head.split()
        result.append((name, int(a,16), int(b,16), [int(x,16) for x in body.split()]))
    if [len(r[3]) for r in result] != [18,110,42,43,100]:
        raise ValueError('unexpected inventory')
    return result


def contexts(path, bounds, targets):
    """Linear disassembly of pinned code range, not a control-flow census."""
    before, pending, out = deque(maxlen=WINDOW), [], defaultdict(dict)
    cmd = ['objdump','-D','-Mintel','--insn-width=16',f'--start-address={bounds[0]}',f'--stop-address={bounds[1]}',str(path)]
    with subprocess.Popen(cmd, stdout=subprocess.PIPE, text=True) as proc:
        for line in proc.stdout:
            parts = line.split('\t')
            if len(parts) != 3 or not parts[0].strip().endswith(':'):
                continue
            try:
                a = int(parts[0].strip()[:-1],16)
                b = bytes.fromhex(parts[1])
            except ValueError:
                continue
            if not b:
                continue
            if b == b'\xcc' or (before and before[-1][0]+len(before[-1][1]) != a):
                before.clear()
                pending.clear()
                if b == b'\xcc':
                    continue
            item = (a,b,parts[2].strip())
            for c in pending:
                c[1].append(item)
            pending = [c for c in pending if len(c[1]) < WINDOW]
            if b[0] == 0xe8 and len(b) == 5:
                dest = a+5+struct.unpack_from('<i',b,1)[0]
                if dest in targets:
                    c = (list(reversed(before)),[])
                    out[dest][a] = c
                    pending.append(c)
            before.append(item)
        if proc.wait():
            raise ValueError('objdump failed')
    return out


def norm(item, code_end, image_end, known):
    a,b,text = item
    if len(b)==5 and b[0] in (0xe8,0xe9) and text.startswith(('call','jmp')):
        target = a+5+struct.unpack_from('<i',b,1)[0]
        return bytes([b[0]])+b'R'+str(known.get(target,'?')).encode()
    # Candidate search only: normalize uniquely encoded absolute-address-like
    # operands in the pinned data range. These may be semantically different.
    masked = bytearray(b)
    for x in re.findall(r'0x([0-9a-f]+)',text):
        v = int(x,16)
        if code_end <= v < image_end:
            raw = struct.pack('<I',v)
            pos = b.find(raw)
            if pos >= 1 and b.find(raw,pos+1) < 0:
                masked[pos:pos+4] = bytes(4)
    return bytes(masked)


def normalize(c, end, image_end, known):
    return tuple(tuple(norm(i,end,image_end,known) for i in side) for side in c)


def prefix(a,b):
    n = 0
    for x,y in zip(a,b):
        if x != y:
            break
        n += 1
    return n


def score(a,b):
    l,r = (prefix(x,y) for x,y in zip(a,b))
    return l+r,min(l,r),l,r


def verify_edge(pe, site, target):
    op,rel = pe.unpack('<Bi',site)
    if op != 0xe8 or site+5+rel != target:
        raise ValueError(f'call mismatch at {site:x}')


def verify_root_method(off,on,paired,row):
    ov,nv,a,b,n,*calls = row
    if paired.get(ov) != nv or off.u32(ov+0x10) != a or on.u32(nv+0x10) != b:
        raise ValueError('root method owner slot mismatch')
    left,right = bytearray(off.read(a,n)),bytearray(on.read(b,n))
    for i,c in enumerate(calls):
        ot,nt = (0x784170,0x765a00) if i%3==1 else (0x7855f0,0x766e80)
        verify_edge(off,a+c,ot)
        verify_edge(on,b+c,nt)
        left[c+1:c+5] = right[c+1:c+5] = bytes(4)
    if left != right or left[-1] != 0xc3 or off.read(a+n,1) != b'\xcc' or on.read(b+n,1) != b'\xcc':
        raise ValueError('root method body mismatch')
    return [(a+c,b+c) for c in calls[1::3]]


def compare(offline,online):
    off = identity(offline,EXPECTED_SHA,0xab0000,OFF_RANGE)
    on = identity(online,ONLINE_SHA,0x8be000,ON_RANGE)
    compare_sinks(offline,online)
    for pe,va,raw in ((off,0x7855f0,'8b442404a308139400c3'),(on,0x766e80,'8b442404a350c29200c3')):
        if pe.read(va,10) != bytes.fromhex(raw):
            raise ValueError('depth setter receipt mismatch')
    rtti = compare_rtti(offline,online,ROOT.parent/'aoti-offline'/'slots.tsv')
    paired = {p['offline_vtable']:p['online_vtable'] for p in rtti['pairs'] if p['hierarchy_matches']}
    exact = {0x493707:0x493807,0x753bec:0x7407ce}
    methods = []
    for line in ROOT_METHODS.strip().splitlines():
        row = [int(v,16) for v in line.split()]
        sites = verify_root_method(off,on,paired,row)
        exact.update(sites)
        methods.append(dict(offline_vtable=row[0],online_vtable=row[1],offline_method=row[2],online_method=row[3],length=row[4],sites=sites))
    groups = inventory()
    ok = {g[1]:g[0] for g in groups}
    nk = {g[2]:g[0] for g in groups}
    oc = contexts(offline,OFF_RANGE,ok)
    nc = contexts(online,ON_RANGE,nk)
    rows, counts = [], []
    for name,ot,nt,sites in groups:
        old = {s:normalize(c,OFF_RANGE[1],0xeb0000,ok) for s,c in oc[ot].items()}
        new = {s:normalize(c,ON_RANGE[1],0xcbe000,nk) for s,c in nc[nt].items()}
        counts.append(dict(group=name,offline=len(old),online=len(new)))
        if any(s not in old for s in sites):
            raise ValueError(f'missing offline decoded site in {name}')
        old_order,new_order = sorted(old),sorted(new)
        for s in sites:
            verify_edge(off,s,ot)
            ranked = sorted(((score(old[s],v),k) for k,v in new.items()),reverse=True)
            best,t = ranked[0]
            margin = best[0]-ranked[1][0][0] if len(ranked)>1 else best[0]
            back = sorted(((score(v,new[t]),k) for k,v in old.items()),reverse=True)
            bm = back[0][0][0]-back[1][0][0] if len(back)>1 else back[0][0][0]
            strong = best[0]>=16 and best[1]>=4 and margin>=4 and back[0][1]==s and bm>=4
            status = 'strong_context' if strong else 'unresolved'
            # Explicit receipts override context ranking, including short wrappers.
            mapped = exact.get(s,t if strong else None)
            if s in exact:
                status = 'verified_owner_body' if name=='root_sites' and s!=0x493707 else 'verified_shared_body'
            if mapped is not None:
                verify_edge(on,mapped,nt)
            rank = new_order[old_order.index(s)] if len(old)==len(new) else None
            rows.append(dict(group=name,offline_site=s,online_site=mapped,status=status,
                             context_best=t,context_left=best[2],context_right=best[3],context_margin=min(margin,bm),order_candidate=rank))
    for name,_,_,_ in groups:
        mapped = [r['online_site'] for r in rows if r['group']==name and r['online_site'] is not None]
        if len(mapped)!=len(set(mapped)):
            raise ValueError(f'nonunique candidate: {name}')
    return dict(schema_version=1,offline_sha256=EXPECTED_SHA,online_sha256=ONLINE_SHA,
                statuses=dict(Counter(r['status'] for r in rows)),counts=counts,root_methods=methods,sites=rows)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--offline',type=Path,required=True)
    parser.add_argument('--online',type=Path,required=True)
    parser.add_argument('--output',type=Path,required=True)
    args = parser.parse_args()
    report = compare(args.offline,args.online)
    args.output.write_text(json.dumps(report,indent=2,sort_keys=True)+'\n',encoding='utf-8')
    print(report['statuses'])
    for group in report['counts']:
        print(group,Counter(r['status'] for r in report['sites'] if r['group']==group['group']))


if __name__=='__main__':
    main()
