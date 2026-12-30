#!/usr/bin/env python3
"""Read-only OFF shader-upload topology; direct instruction census only."""
import hashlib
import pathlib
import re
import struct
import subprocess
import sys

PIN = '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
UPLOADS = {0x49e80e, 0x4d9fbe, 0x54eeb9, 0x54eefc, 0x54ef37,
           0x734df8, 0x734e11, 0x734e31, 0x734e54, 0x734e71}
DEFAULTS = (0x734de0, 0x734e20, 0x734e40, 0x5e9310,
            0x5e9310, 0x5e9310, 0x734e60)


def require(condition, reason):
    if not condition:
        raise SystemExit('FAIL: ' + reason)


def verify(exe):
    data = exe.read_bytes()
    require(hashlib.sha256(data).hexdigest() == PIN, 'OFF identity')
    listing = subprocess.check_output(
        ['objdump', '-d', '-M', 'intel', '--no-show-raw-insn', str(exe)], text=True)
    rows = {}
    for line in listing.splitlines():
        m = re.match(r'\s*([0-9a-f]+):\s+(\S.*)', line)
        if m:
            rows[int(m[1], 16)] = ' '.join(m[2].split())
    candidates = {a for a, s in rows.items()
                  if re.fullmatch(r'call DWORD PTR \[[a-z]{3}\+0x(?:178|1b4)\]', s)}
    require(len(candidates) == 41 and UPLOADS <= candidates, 'direct slot census')
    for i, target in enumerate(DEFAULTS):
        require(rows[0x734ed0 + i*10] ==
                f'mov DWORD PTR ds:0x{0xa5eb84+i*4:x},0x{target:x}', 'callback default')
    require(rows[0x7215cc] == 'call 0x734ed0', 'callback initialization')
    require(rows[0x5e9310] == 'ret', 'no-op callback')
    require(rows[0x734dd4] == 'mov ds:0xa5eb84,eax', 'callback setter')
    edges = [a for a,s in rows.items() if s == 'call 0x734dd0']
    require(edges == [0x54e8b1,0x54e8ff,0x54e9e8,0x54ea3a], 'setter direct edges')
    for a, target in zip(edges,(0x54ee80,0x734de0,0x54ee80,0x734de0)):
        require(rows[a-5] == f'push 0x{target:x}', 'callback override/restore')
    require(rows[0x6cc006] == 'test al,0x2' and rows[0x6cc00e] == 'je 0x6cc073', 'loader branch')
    # Pinned PE .data section: VA 853000, file offset 451c00.
    records = [struct.unpack_from('<4I',data,0x451c00+0x895d30-0x853000+16*i)
               for i in range(19)]
    require(all(r[1:] == (0xfffe0101,0xffff0200,0x18) for r in records), 'stock manager records')
    print('PASS: 41 direct slot-shaped calls, 10 known uploads, 7 default callbacks, 4 setter edges, 19 stock pair records')
    print('Other slot-shaped calls: ' + ' '.join(f'{a:08x}' for a in sorted(candidates-UPLOADS)))
    print('Scope: no proof of indirect/external writers or actual bound shader values.')


if __name__ == '__main__':
    verify(pathlib.Path(sys.argv[1]))
