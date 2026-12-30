#!/usr/bin/env python3
"""Read-only caller ownership candidates for an existing audit. Heuristic, not symbols.
Usage: python tools/audit_ownership.py game.exe off.dis evidence/coverage
"""
import argparse,bisect,collections,csv,json,re,struct
from pathlib import Path
from inspect_build import PE
from audit_ui import write_csv

def analyze(pe, disassembly, folder):
    tables=json.loads((folder/'rtti-vtables.json').read_text())
    vt={int(t['vtable'],16) for ts in tables.values() for t in ts}
    methods=collections.defaultdict(set)
    for name,ts in tables.items():
        for t in ts:
            start=int(t['vtable'],16)
            for i in range(128):
                a=start+i*4
                if i and a+4 in vt:break # next table's COL pointer
                try:fn=struct.unpack('<I',pe.read(a,4))[0]
                except ValueError:break
                if not pe.executable_address(fn):break
                methods[fn].add(name)
    boundaries=set(methods); calls=[]; padding=0
    insn=re.compile(r'^\s*([0-9a-f]+):\s+([0-9a-f]{2})(?:\s|$)',re.I)
    call=re.compile(r'^\s*([0-9a-f]+):\s+e8\s+(?:[0-9a-f]{2}\s+){4}\s*call\s+0x([0-9a-f]+)\b',re.I)
    with disassembly.open(errors='replace') as f:
        for line in f:
            m=insn.match(line)
            if not m:continue
            a=int(m[1],16)
            if m[2]=='cc' and 'int3' in line:padding+=1;continue
            if padding>=2 and a%16==0 and pe.executable_address(a):boundaries.add(a)
            padding=0
            if 'call' not in line:continue
            m=call.match(line)
            if m:
                a,t=map(lambda x:int(x,16),m.groups())
                if pe.executable_address(a) and pe.executable_address(t):calls.append((a,t))
    # Direct call targets are potential function starts; not jump targets.
    boundaries.update(t for a,t in calls)
    starts=sorted(boundaries)
    def enclosing(a):
        i=bisect.bisect_right(starts,a)-1
        return starts[i] if i>=0 and a-starts[i]<=0x4000 else None
    parents=collections.defaultdict(set)
    for a,t in calls:
        fn=enclosing(a)
        if fn is not None and fn!=t:parents[t].add(fn)
    def owners(a):
        fn=enclosing(a)
        if fn is None:return ('','unresolved',0,'')
        frontier={fn};visited=set()
        for depth in range(3):
            names=set().union(*(methods.get(x,set()) for x in frontier))
            if names:return (hex(fn),f'candidate: {depth} caller edges',len(names),'; '.join(sorted(names)))
            visited|=frontier
            frontier=set().union(*(parents.get(x,set()) for x in frontier))-visited
            if not frontier:break
        return (hex(fn),'unresolved',0,'')
    def annotate(row,a):
        fn,confidence,n,names=owners(a)
        return dict(row,owner_probe=hex(a),candidate_function=fn,ownership=confidence,candidate_class_count=n,candidate_classes=names)
    with (folder/'static-callers.csv').open() as f:
        rows=[annotate(r,int(r['call'],16)) for r in csv.DictReader(f)]
    write_csv(folder/'owner-candidates.csv',rows)
    notes=[]
    for path in sorted(folder.glob('run-*.csv')):
        with path.open() as f:
            for r in csv.DictReader(f):
                if not int(r['small_visible_unscaled']):continue
                if r['kind']=='font glyph':a=int(r['outer'] or '0',16) or int(r['origin'] or '0',16);a=a-1 if a else int(r['site'],16)
                elif r['update']:a=int(r['update'],16)-1
                else:a=int(r['site'],16)
                notes.append(annotate(dict(run=path.stem,**r),a))
    write_csv(folder/'owner-triage.csv',notes)
    stats={'static_groups':len(rows),'static_ownership':dict(collections.Counter(r['ownership'] for r in rows)),'runtime_flagged_groups':len(notes),'runtime_ownership':dict(collections.Counter(r['ownership'] for r in notes)),'warning':'Heuristic function boundaries (alignment/padding, decoded call targets and RTTI method candidates); direct or reverse-call proximity is not proof of ownership. Shared/inherited methods produce multiple classes; indirect calls are not followed. Never use as a patch address source.'}
    (folder/'ownership-summary.json').write_text(json.dumps(stats,indent=2)+'\n');print(json.dumps(stats,indent=2))
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('disassembly',type=Path);p.add_argument('folder',type=Path);a=p.parse_args();analyze(PE(a.exe),a.disassembly,a.folder)
