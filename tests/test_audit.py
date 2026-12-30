import _repo  # Shared tool import paths
from audit_ui import parse_runs, report_run
from pathlib import Path
import tempfile,struct

def b(*v):return ','.join('0x%08X'%struct.unpack('<I',struct.pack('<f',x))[0] for x in v)
with tempfile.TemporaryDirectory() as tmp:
 p=Path(tmp)/'trace.log';p.write_text('PSU UI trace native-control\nscreen call=0x1 size=1280x720\n'+f'CSD vertices site=0x1 update_return=0x2 flags=0x00000000 format=2 finite=1 scaled=0 bounds_bits={b(10,20,30,40)}\n'+'PSU UI trace patched\nscreen call=0x1 size=3840x2160\n'+f'CSD vertices site=0x1 update_return=0x2 flags=0x00000000 format=2 finite=1 scaled=0 bounds_bits={b(20,30,40,50)}\n'+f'CSD vertices site=0x1 update_return=0x2 flags=0x00000000 format=2 finite=1 scaled=1 bounds_bits={b(20,30,40,50)} output_bits={b(4000,0,4060,60)}\n'+f'raw vertices site=0x004B73DA finite=1 scaled=0 bounds_bits={b(0,0,10,10)}\n')
 runs=parse_runs(p);assert len(runs)==2 and len(runs[1]['rows'])==2
 row=report_run(runs[1],runs[0])[0];assert row['native_same_extent_candidates']==1 and row['transformed_offscreen']==1 and row['small_visible_unscaled']==1 and row['status'].startswith('mixed outcomes')
 print('audit: run splitting, raw font deduplication, mixed outcome, extent and offscreen checks PASS')
