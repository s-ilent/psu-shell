import _repo  # Shared tool import paths
from audit_coverage import build_ledger

def group(site,scaled):
    return (('raw vertices',site,'','','','','1','2'),1,(10.,20.,30.,40.),(10.,20.,30.,40.),{'scaled':str(scaled)})
def row(family,call):return dict(family=family,call=call,decoded_call='True')
runs=[dict(resolution=(3840,2160),rows=[group('0x10',1),group('0x20',0)]),dict(resolution=(3840,2160),rows=[group('0x10',1),group('0x30',0)])]
ledger=build_ledger([row('raw',hex(i)) for i in (16,32,48,64)]+[row('icon_enqueue','0x10')],runs,1)
assert [r['status'] for r in ledger]==['transformation observed; not visually certified','historical only','review candidate','not observed','not measured by geometry ledger']
assert ledger[0]['historical_runs']==2 and ledger[1]['current_groups']==0
print('Coverage ledger: 7 history/current separation and classification checks PASS')
