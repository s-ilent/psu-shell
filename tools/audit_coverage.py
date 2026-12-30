#!/usr/bin/env python3
"""Build a conservative producer coverage ledger from static inventory and runtime logs.
No game writes. Observed does not mean correct; never observed does not mean broken.
Only one selected high-resolution run supplies the current status; all others supply history.
"""
import argparse, collections, csv, json
from pathlib import Path
from audit_ui import parse_runs, report_run, write_csv


def producer_keys(key):
    kind,site,update,flags,origin,outer,primitive,fmt=key
    def ret(s):
        return int(s,16)-5 if s and int(s,16)>5 else None
    if kind=='CSD vertices':
        yield 'root',int(site,16)
        if ret(update) is not None:yield 'csd_update',ret(update)
    elif kind=='raw vertices':yield 'raw',int(site,16)
    elif kind=='font glyph':
        # Match the actual reported return, not an inferred class. Unknown outer
        # wrappers cannot establish coverage of their unobserved callers.
        if ret(origin) is not None:
            for f in ('layout','layout_alt','layout_byte'):yield f,ret(origin)
        if ret(outer) is not None:yield 'wrapper',ret(outer)


def build_ledger(static,runs,current):
    history=collections.defaultdict(set);latest=collections.defaultdict(list)
    for i,r in enumerate(runs):
        for key,*_ in r['rows']:
            for p in producer_keys(key):history[p].add(i)
    for group in report_run(runs[current]):
        key=tuple(group[k] for k in ('kind','site','update','flags','origin','outer','primitive','format'))
        for p in producer_keys(key):latest[p].append(group)
    rows=[]
    for row in static:
        if row['decoded_call'].lower()!='true':continue
        p=row['family'],int(row['call'],16)
        group=latest[p]
        if p[0] not in ('root','raw','wrapper','layout','layout_alt','layout_byte','csd_update'):status='not measured by geometry ledger'
        elif not group:status='historical only' if history[p] else 'not observed'
        elif any(g['small_visible_unscaled'] or g['transformed_offscreen'] for g in group):status='review candidate'
        elif any(g['scaled'] for g in group):status='transformation observed; not visually certified'
        else:status='native rendering observed; not visually certified'
        rows.append(dict(family=p[0],call=row['call'],candidate_classes=row.get('candidate_classes',''),ownership=row.get('ownership',''),historical_runs=len(history[p]),current_groups=len(group),current_samples=sum(g['samples'] for g in group),current_scaled=sum(g['scaled'] for g in group),current_review_groups=sum(bool(g['small_visible_unscaled'] or g['transformed_offscreen']) for g in group),status=status))
    return rows


def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('logs',nargs='+',type=Path);p.add_argument('--static',type=Path,required=True);p.add_argument('--current',required=True,help='Unique substring of the selected run header');p.add_argument('--out',type=Path,required=True);a=p.parse_args()
    runs=[r for path in a.logs for r in parse_runs(path)];matches=[i for i,r in enumerate(runs) if a.current in r['header'] and r['resolution'] and r['resolution'][0]>1280 and not r.get('mixed_resolution')]
    if len(matches)!=1:p.error('current must match exactly one high-resolution run')
    with a.static.open(newline='',encoding='utf-8') as f:rows=build_ledger(list(csv.DictReader(f)),runs,matches[0])
    a.out.mkdir(parents=True,exist_ok=True);write_csv(a.out/'coverage-ledger.csv',rows)
    counts={family:dict(collections.Counter(r['status'] for r in rows if r['family']==family)) for family in sorted({r['family'] for r in rows})}
    result=dict(current=runs[matches[0]]['header'],source=runs[matches[0]]['source'],resolution=runs[matches[0]]['resolution'],historical_runs=len(runs),static_rows=len(rows),counts=counts,warning='Static direct calls only. Runtime samples are sparse, not independent UI screens. Historical coverage is not current coverage. Review candidates are not confirmed defects. Unobserved calls are not presumed faulty.')
    (a.out/'coverage-ledger.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result,indent=2))
if __name__=='__main__':main()
