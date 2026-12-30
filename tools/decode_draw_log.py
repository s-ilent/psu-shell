"""Print readable CSD and raw vertex bounds from a session psu-fix.log.
Entries may carry the shared "[area] " prefix; older unprefixed logs still work.
"""
import re, struct, sys
from pathlib import Path
for line in Path(sys.argv[1]).read_text(errors='replace').splitlines():
    if line.startswith('['):
        end=line.find('] ')
        if end>1:line=line[end+2:]
    if 'vertices site=' not in line: continue
    def decode(m):
        vals=[struct.unpack('<f',struct.pack('<I',int(v,16)))[0] for v in m[2].split(',')]
        return m[1]+'=('+', '.join(f'{x:.2f}' for x in vals)+')'
    print(re.sub(r'(bounds|rebase|output)_bits=([0-9a-fxA-F,]+)',decode,line))
