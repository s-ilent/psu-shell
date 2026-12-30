#!/usr/bin/env python3
"""Reject overlapping startup patch claims across modules for the same PE profile.
CSV fields: feature,va,length; original_hex optional. VAs, not file offsets/RVAs.
"""
import argparse,csv,sys
from pathlib import Path

def claims(path):
    with Path(path).open(newline='',encoding='utf-8-sig') as f:
        reader=csv.DictReader(f)
        if not {'feature','va','length'}<=set(reader.fieldnames or ()):raise ValueError(f'{path}: missing required columns')
        for line,r in enumerate(reader,2):
            va=int(r['va'],0);n=int(r['length'],0);name=r['feature'].strip()
            if not name or not 0<=va<=0xffffffff or not 1<=n<=32 or va+n>0x100000000:raise ValueError(f'{path}:{line}: invalid claim')
            if r.get('original_hex') and len(bytes.fromhex(r['original_hex']))!=n:raise ValueError(f'{path}:{line}: original byte count differs')
            yield va,va+n,name,f'{path}:{line}'

def overlaps(records):
    active=[]
    for r in sorted(records):
        active=[a for a in active if a[1]>r[0]]
        for a in active:yield a,r
        active.append(r)

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('claims',nargs='+');args=p.parse_args()
    try:records=[r for f in args.claims for r in claims(f)]
    except (OSError,ValueError,KeyError) as e:p.error(str(e))
    conflicts=list(overlaps(records))
    for a,b in conflicts:print(f'CONFLICT: {a[2]} {a[3]} vs {b[2]} {b[3]} at 0x{max(a[0],b[0]):08X}..0x{min(a[1],b[1])-1:08X}',file=sys.stderr)
    print(f'{len(records)} claims; {len(conflicts)} overlaps');return bool(conflicts)
if __name__=='__main__':raise SystemExit(main())
