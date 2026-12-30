#!/usr/bin/env python3
"""Retain latest observed evidence per rendering group across patched releases.
This is a review queue, not a list of confirmed defects. No game writes.
"""
import argparse, collections, csv, hashlib, json, re
from pathlib import Path
from audit_ui import parse_runs, report_run, write_csv
from audit_coverage import producer_keys

KEYS=('kind','site','update','flags','origin','outer','primitive','format')
def version(run):
    m=re.search(r'\bv(\d+(?:\.\d+)+):',run['header'])
    return tuple(map(int,m[1].split('.'))) if m else ()
def label(v):return '.'.join(map(str,v))
def build_backlog(runs, static, minimum=(0,13)):
    seen=set(); groups=collections.defaultdict(lambda:collections.defaultdict(list)); latest=()
    owners=collections.defaultdict(set)
    for r in static:
        if r.get('candidate_classes'):
            owners[(r['family'],int(r['call'],16))].update(r['candidate_classes'].split('; '))
    used=0
    for run in runs:
        v=version(run)
        if not v or v<minimum or run.get('mixed_resolution') or not run['resolution'] or run['resolution'][0]<=1280 or 'native-control' in run['header'] or not run['rows']:continue
        # A log may contain an earlier run pasted again. Ignore identical samples.
        digest=hashlib.sha256(repr((run['header'],run['resolution'],[(key,b,out,d) for key,_,b,out,d in run['rows']])).encode()).digest()
        if digest in seen:continue
        seen.add(digest);used+=1;latest=max(latest,v)
        for r in report_run(run):groups[tuple(r[k] for k in KEYS)][v].append((run['source'],r))
    rows=[]
    for key,history in groups.items():
        last=max(history); samples=history[last]; all_rows=[r for _,r in samples]
        flagged=lambda r: bool(r['small_visible_unscaled'] or r['transformed_offscreen'])
        past=any(flagged(r) for pairs in history.values() for _,r in pairs)
        if not past:continue
        review=any(flagged(r) for r in all_rows)
        state=('review candidate in newest observed release' if review else 'previous candidate; not flagged in newest observation')
        producers=list(producer_keys(key))
        # Prefer the specific outer caller over generic layout wrappers.
        if key[0]=='font glyph' and any(p[0]=='wrapper' for p in producers):
            specific=set().union(*(owners[p] for p in producers if p[0]=='wrapper'))
        else:specific=set()
        names=specific or set().union(*(owners[p] for p in producers))
        rows.append(dict(zip(KEYS,key),last_observed=label(last),latest_release_observed=label(latest),needs_fresh_capture=last!=latest,observed_release_count=len(history),review_release_count=sum(any(flagged(r) for _,r in pairs) for pairs in history.values()),last_samples=sum(r['samples'] for r in all_rows),last_scaled=sum(r['scaled'] for r in all_rows),last_small_unscaled=sum(r['small_visible_unscaled'] for r in all_rows),last_transformed_offscreen=sum(r['transformed_offscreen'] for r in all_rows),last_sources='; '.join(sorted({src for src,_ in samples})),candidate_classes='; '.join(sorted(names)),status=state))
    rows.sort(key=lambda r:(not r['status'].startswith('review candidate'),not r['needs_fresh_capture'],-r['review_release_count'],r['site'],r['origin']))
    return rows,dict(unique_patched_runs=used,latest_release=label(latest),observed_groups=len(groups),historically_flagged_groups=len(rows),still_flagged_at_last_observation=sum(r['status'].startswith('review candidate') for r in rows),flagged_needing_fresh_capture=sum(r['status'].startswith('review candidate') and r['needs_fresh_capture'] for r in rows),warning='Sparse samples; latest observation is not the latest DLL. Size and offscreen heuristics do not establish bugs. Older versions may already have a correction in source. Candidate ownership is heuristic. Identical pasted runs deduplicated.')
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('logs',nargs='+',type=Path);p.add_argument('--static',required=True,type=Path);p.add_argument('--out',required=True,type=Path);a=p.parse_args()
    runs=[r for path in a.logs for r in parse_runs(path)]
    with a.static.open(newline='',encoding='utf-8') as f:rows,summary=build_backlog(runs,list(csv.DictReader(f)))
    a.out.mkdir(parents=True,exist_ok=True);write_csv(a.out/'historical-backlog.csv',rows);(a.out/'historical-backlog.json').write_text(json.dumps(summary,indent=2)+'\n');print(json.dumps(summary,indent=2))
if __name__=='__main__':main()
