#!/usr/bin/env python3
"""Read-only evidence for selected native shader constant upload ranges."""
import hashlib
import pathlib
import re
import subprocess
import sys

PIN = '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
# (call, stage, first vector, vector count, expected device-load, argument slice)
SITES = (
    (0x49e80e, 'PS', 0, 4, 0x49e7fa, 0x49e801),
    (0x4d9fbe, 'VS', 12, 4, 0x4d9fad, 0x4d9fb4),
    (0x54eeb9, 'VS', 12, 4, 0x54eea6, 0x54eead),
    (0x54eefc, 'VS', 0, 4, 0x54eee8, 0x54eef2),
    (0x54ef37, 'VS', 4, 4, 0x54ef23, 0x54ef2d),
    (0x734df8, 'VS', 20, 4, 0x734de0, 0x734dec),
    (0x734e11, 'VS', 12, 4, 0x734dfe, 0x734e05),
    (0x734e31, 'VS', 28, 4, 0x734e24, 0x734e2b),
    (0x734e54, 'VS', 33, 8, 0x734e44, 0x734e4b),
    (0x734e71, 'VS', 67, 16, 0x734e64, 0x734e6b),
)


def verify(exe):
    if hashlib.sha256(exe.read_bytes()).hexdigest() != PIN:
        raise SystemExit('FAIL offline PE identity')
    listing = subprocess.check_output(
        ['objdump', '-d', '-M', 'intel', '--no-show-raw-insn', str(exe)], text=True)
    rows = {}
    for line in listing.splitlines():
        m = re.match(r'\s*([0-9a-f]+):\s+(\S.*)', line)
        if m:
            rows[int(m[1], 16)] = ' '.join(m[2].split())
    for va, expected in {
        0x75e249: 'mov eax,ds:0xa6c760',
        0x75e24e: 'push eax',
        0x75e24f: 'call 0x7213d0',
        0x7213d9: 'mov eax,DWORD PTR [ebp+0x8]',
        0x7213eb: 'mov ds:0xd6d9e0,eax',
    }.items():
        if rows.get(va) != expected:
            raise SystemExit(f'FAIL device alias {va:x}: {rows.get(va)}')
    for site, stage, first, count, load, args in SITES:
        slot = '178' if stage == 'VS' else '1b4'
        if not re.fullmatch(r'call DWORD PTR \[[a-z]{3}\+0x'+slot+r'\]', rows[site]):
            raise SystemExit(f'FAIL slot at {site:x}')
        if rows[load] != 'mov eax,ds:0xd6d9e0':
            raise SystemExit(f'FAIL alias load at {load:x}')
        push = [s for a, s in rows.items() if args <= a < site and s.startswith('push ')]
        if len(push) != 4 or push[0] != f'push 0x{count:x}' or push[2] != f'push 0x{first:x}' or push[3] != 'push eax':
            raise SystemExit(f'FAIL push shape at {site:x}: {push}')
        print(f'{site:08x}\t{stage}\tc{first}..c{first+count-1}\t{count}')
    print(f'PASS: device alias and {len(SITES)} selected upload ranges; not a full producer census')


if __name__ == '__main__':
    if len(sys.argv) != 2:
        raise SystemExit('usage: verify_shader_constant_uploads.py PsuIlluminusOff.exe')
    verify(pathlib.Path(sys.argv[1]))
