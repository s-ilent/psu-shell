import _repo  # Shared tool import paths
import struct
import sys
from pathlib import Path
from export_highfps_timeline import decode, HEADER, ROW

data = Path(sys.argv[1]).read_bytes()
r = decode(data)['traceEvents']
stack = []
last = 0
for e in r[1:]:
    assert e['ts'] >= last
    last = e['ts']
    if e['ph'] == 'B':
        stack.append(e['name'])
    elif e['ph'] == 'E':
        assert stack.pop() == e['name']
assert not stack
assert sum(e['ph'] == 'B' for e in r) == 2160
assert sum(e['ph'] == 'i' for e in r) == 121
assert abs(r[-1]['args']['Simulation ticks/s'] - 60) < .01
bad = 0
for length in (0, 1, HEADER.size-1, HEADER.size, len(data)-1):
    try: decode(data[:length])
    except ValueError: bad += 1
    else: raise AssertionError('truncated capture accepted')
for index, value in ((0,0), (1,2), (4,0), (5,999), (6,119), (7,481), (8,0), (11,1),
                     (16,1), (19,1), (20,0), (24,7), (25,1), (27,0), (32,6)):
    d = bytearray(data); struct.pack_into('<I',d,index*4,value)
    try: decode(d)
    except ValueError: bad += 1
    else: raise AssertionError(f'invalid word {index} accepted')
print(f'{len(r)} balanced Chrome/Tracy events, {bad} invalid captures rejected')
