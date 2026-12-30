import _repo  # Shared tool import paths
from audit_backlog import build_backlog

def run(v, rows, src='a', header=''):
    return dict(header=f'PSU UI trace v0.{v}: profile=unified '+header,resolution=(3840,2160),rows=rows,source=src)
def group(site,scaled):
    b=(10.,20.,30.,40.)
    return (('raw vertices',site,'','','','','1','2'),1,b,b,{'scaled':str(scaled)})
a=run(13,[group('0x10',0),group('0x20',0),group('0x30',0)])
b=run(22,[group('0x20',1),group('0x30',1),group('0x40',0)])
c=run(22,[group('0x30',0)],'c')
rows,s=build_backlog([a,b,c,dict(a,source='copy'),run(23,[group('0x10',1)],header='native-control')],[])
by={r['site']:r for r in rows}
assert s['unique_patched_runs']==3 and s['latest_release']=='0.22'
assert s['historically_flagged_groups']==4 and s['still_flagged_at_last_observation']==3
assert by['0x10']['needs_fresh_capture'] and by['0x10']['last_observed']=='0.13'
assert not by['0x20']['status'].startswith('review candidate')
assert by['0x30']['status'].startswith('review candidate') and by['0x30']['last_samples']==2
assert by['0x40']['review_release_count']==1
print('Historical backlog: 8 deduplication, stale evidence, mixed outcomes and control exclusion checks PASS')
