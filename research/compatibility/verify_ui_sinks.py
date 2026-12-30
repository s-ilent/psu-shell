#!/usr/bin/env python3
"""Compare native UI sink bodies, accepting only explicitly listed operands.

No executable writes, no signature scanning at runtime, no patch admission.
"""
import argparse
import json
import struct
from pathlib import Path
from compare_ui_profiles import identity, EXPECTED_SHA, ONLINE_SHA, OFF_RANGE, ON_RANGE

# name, offline VA, online VA, byte count; C = rel32 call instruction,
# A = absolute operand at offset (not the instruction start). All numbers hex.
PAIRS = '''
csd_update 493660 493760 85
A c 909994 8f33b4
A 17 9a382c 992cc4
C 39 753bd0 7407b0
C 58 785580 766e10
C 68 784f50 7667e0
C 77 785580 766e10
csd_draw_wrapper 4936f0 4937f0 2a
C c 7855f0 766e80
C 17 784170 765a00
C 21 7855f0 766e80
csd_project_draw 784170 765a00 6c
C 1d 78b2b0 76ca90
C 24 78b1b0 76c990
C 4e 4947f0 764420
C 5c 78b2b0 76ca90
C 63 78b370 76cb50
canvas_set 785580 766e10 1e
C c 7853d0 766c60
C 13 7853f0 766c80
canvas_fields 785350 766be0 31
A 2 909994 8f33b4
A 1c 909994 8f33b4
canvas_set_a 7853d0 766c60 15
A b a715fc a55ba4
C f 785350 766be0
canvas_set_b 7853f0 766c80 15
A b a71618 a55bc0
C f 785350 766be0
csd_vertex_wrapper 785650 766ec0 1d
A 1 941308 92c250
C 12 71d160 719450
vertex_draw 71d160 719450 84d
A 3 9affd8 99f898
A 10 a5ddd4 a4d694
A 26 a5ddd4 a4d694
C 2a 71d0e0 7193d0
A 34 a5ddd0 a4d690
A 3e 9affd0 99f890
A 63 a365a0 a25e60
A 1e9 a365a0 a25e60
A 1f9 9cf9a0 9bf260
A 3dd 9cf9a0 9bf260
A 3ef d6d9e0 b6f140
A 415 d6d9e0 b6f140
C 447 71f410 71b5f0
C 5e8 71f410 71b5f0
C 7de 71f450 71b630
C 7e3 71f460 71b640
A 7ea d6d9e0 b6f140
A 7f3 d6f7cc b70f2c
A 80b d6d9e0 b6f140
A 832 d6d9e0 b6f140
vertex_format_setter 71d100 7193f0 47
C 1 720240 71c420
C 8 71c800 718af0
C 20 71cc00 718ef0
A 2a 9affd0 99f890
C 37 71cc00 718ef0
A 41 9affd0 99f890
safe_area 5645c0 564ee0 70
C 12 758530 7439f0
C 26 564580 564ea0
C 2f 564510 564e30
C 41 779e40 75b4b0
C 55 779e20 75b490
safe_area_extent 564510 564e30 6f
C 3 758530 7439f0
C 12 753bd0 7407b0
C 43 5644d0 564df0
C 57 779e20 75b490
'''

# Different compiler prologues/control flow: exact independent receipts.
RECEIPTS = (
    ('screen_getter', 0x761150, '558bec8b45088b0d50c7a60089088b1554c7a6008950045dc3',
     0x749590, '8b0d180da5008b44240489088b151c0da500895004c3'),
    ('screen_wrapper', 0x753bd0, '558bec83ec088b4508c700800200008b4d0cc701e00100008d55f852e85fd5000083c4048b45088b4df889088b550c8b45fc8902b0018be55dc3',
     0x7407b0, '83ec08568b742410578b7c24188d442408c7068002000050c707e0010000e8bd8d00008b4c240c8b54241083c404890e89175fb0015e83c408c3'),
    ('screen_init_prefix', 0x75f0f0, '558bec83ec40c70560c0a60000000000e82b94ffff8945f88b45f88b8830060000894df0837df00673218b55f08b04d52c9d8500a350c7a6008b4df08b14cd309d8500891554c7a600eb16a12c9d8500a350c7a6008b0d309d8500890d54c7a600',
     0x7489c0, '83ec1c5633f689352806a500e81fb0ffff8b803006000083f806731c8b0cc5cc1d84008b14c5d01d8400890d180da50089151c0da500eb14c705180da50080020000c7051c0da500e0010000'),
)


def require(ok, message):
    if not ok:
        raise ValueError(message)


def verify_bodies(off, on):
    bodies, edges, operands = [], [], []
    for line in PAIRS.strip().splitlines():
        kind, *fields = line.split()
        x, y, z = (int(v, 16) for v in fields)
        if kind not in ('C', 'A'):
            if bodies:
                require(left == right, f'{name}: unexpected body difference')
            name, a, b, n = kind, x, y, z
            left, right = bytearray(off.read(a, n)), bytearray(on.read(b, n))
            covered = set()
            require(left[-1] in (0xc3, 0x00) and right[-1] == left[-1], name)
            bodies.append(dict(name=name, offline=a, online=b, length=n))
            continue
        pos = x + (kind == 'C')
        require(pos+4 <= n and not covered.intersection(range(pos, pos+4)), name)
        covered.update(range(pos, pos+4))
        if kind == 'C':
            require(left[x] == right[x] == 0xe8, f'{name}: call opcode')
            actual = (a+x+5+struct.unpack_from('<i', left, pos)[0],
                      b+x+5+struct.unpack_from('<i', right, pos)[0])
            require(actual == (y,z), f'{name}: call target')
            edges.append(dict(offline_site=a+x, online_site=b+x, offline_target=y, online_target=z))
        else:
            actual = (struct.unpack_from('<I', left, pos)[0], struct.unpack_from('<I', right, pos)[0])
            require(actual == (y,z), f'{name}: absolute operand')
            operands.append(dict(offline_site=a+pos, online_site=b+pos, offline_value=y, online_value=z))
        left[pos:pos+4] = right[pos:pos+4] = b'\0'*4
    require(left == right, f'{name}: unexpected body difference')
    return bodies, edges, operands


def compare(offline, online):
    off = identity(offline, EXPECTED_SHA, 0xab0000, OFF_RANGE)
    on = identity(online, ONLINE_SHA, 0x8be000, ON_RANGE)
    bodies, edges, operands = verify_bodies(off, on)
    for name, a, ah, b, bh in RECEIPTS:
        for pe, va, hx in ((off,a,ah),(on,b,bh)):
            raw = bytes.fromhex(hx)
            require(pe.read(va,len(raw)) == raw, name)
    for pe, site, target in ((off,0x753bec,0x761150),(on,0x7407ce,0x749590)):
        op, rel = pe.unpack('<Bi',site)
        require(op == 0xe8 and site+5+rel == target, 'screen wrapper -> getter')
    for pe, one, sixty in ((off,0x909994,0x9a382c),(on,0x8f33b4,0x992cc4)):
        require(pe.unpack('<f',one) == (1.0,) and pe.unpack('<f',sixty) == (60.0,), 'canvas constants')
    modes = [list(struct.iter_unpack('<II',pe.read(va,48))) for pe,va in ((off,0x859d2c),(on,0x841dcc))]
    require(modes == [[(3840,2160),(800,600),(1024,768),(3840,2160),(1280,1024),(3840,2160)],
                      [(640,480),(800,600),(1024,768),(1280,960),(1280,1024),(1280,720)]], 'native mode table')
    return dict(schema_version=1, offline_sha256=EXPECTED_SHA, online_sha256=ONLINE_SHA,
                bodies=bodies, calls=edges, absolute_operands=operands,
                screen_receipts=[dict(name=n,offline=a,online=b,offline_length=len(ah)//2,online_length=len(bh)//2) for n,a,ah,b,bh in RECEIPTS],
                screen_globals=dict(width=[0xa6c750,0xa50d18],height=[0xa6c754,0xa50d1c],vertex_format=[0x9affd0,0x99f890]),
                resolution_tables=dict(offline=modes[0],online=modes[1]))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--offline', type=Path, required=True)
    parser.add_argument('--online', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    report = compare(args.offline,args.online)
    args.output.write_text(json.dumps(report,indent=2,sort_keys=True)+'\n',encoding='utf-8')
    print(f"PASS: {len(report['bodies'])} bodies, {sum(b['length'] for b in report['bodies'])} paired bytes, "
          f"{len(report['calls'])} paired calls, {len(report['absolute_operands'])} paired absolute operands; 3 independent screen receipts per build")


if __name__ == '__main__':
    main()
