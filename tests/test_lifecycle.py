"""Verify documented native lifecycle signatures against optional PE inputs."""
import _repo  # Shared tool import paths
import json,sys
from pathlib import Path
from inspect_build import PE
rows=json.loads(Path('evidence/lifecycle-aoti-offline.json').read_text())['sites']
assert len({r['name'] for r in rows})==len(rows)==16
for r in rows:assert len(bytes.fromhex(r['original_hex']))==r['length']
for path in sys.argv[1:]:
 p=PE(path)
 for r in rows:assert p.read(int(r['va'],16),r['length'])==bytes.fromhex(r['original_hex']),r['name']
print(f'{len(rows)} lifecycle records; {len(sys.argv)-1} executable comparisons PASS')
