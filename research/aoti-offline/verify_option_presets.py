"""Read-only extraction of the original option.exe main-form settings paths."""
import hashlib
import re
import struct
import sys
from zipfile import ZipFile

SHA = '092c0c9d85681ac740534b83f1b67ebdcfa0230aed32a796c53603e1ec62de9f'


def extract(data):
    assert hashlib.sha256(data).hexdigest() == SHA
    def read(va, n):
        assert 0x401000 <= va and va+n <= 0x4a5000
        p = va - (0x400a00 if va < 0x49a000 else 0x401400)
        assert p+n <= len(data)
        return data[p:p+n]
    def text(va):
        return read(va, 64).split(b'\0', 1)[0].decode('ascii', 'replace')
    def check(va, code):
        b = bytes.fromhex(code)
        assert read(va, len(b)) == b, hex(va)
    # The three records are populated by instructions, not initialized data.
    check(0x402254, 'b8 88 51 4a 00 ba a4 51 4a 00 b9 c0 51 4a 00')
    records = [{}, {}, {}]
    reg = {0x40: 0, 0x42: 1, 0x41: 2}
    a = 0x402263
    while a < 0x40233e:
        op, modrm, off = read(a, 3)
        assert op in (0xc6, 0xc7) and modrm in reg
        width = 1 if op == 0xc6 else 4
        assert off not in records[reg[modrm]]
        records[reg[modrm]][off] = int.from_bytes(read(a+3, width), 'little')
        a += 3 + width
    assert a == 0x40233e and all(len(r) == 16 for r in records)
    for site, base in [(0x404140, 0x4a5188), (0x404168, 0x4a51a4), (0x404190, 0x4a51c0)]:
        check(site, 'be ' + struct.pack('<I', base).hex() + ' 8d bb 7c 03 00 00 b9 07 00 00 00 f3 a5')
    check(0x402760, 'be a4 51 4a 00 f3 a5')
    fields = [('INT',1),('RATE',2),('LOW_TEX',3),('CLIPPING_SCENE',4),('CLIPPING_OBJECT',5),('CLIPPING_ENEMY',6),('CLIPPING_PLAYER',7),('CALC_MOTION',8),('POSTEFFECT',10),('LOD0',12),('LOD1',16),('LODBUF',20),('MIPMAP',24),('ANISOTROPIC_FILTER',25),('SHADOW_LEVEL',26)]
    presets = {key: tuple(r[off]+1 if off == 1 else 2-r[off] if off == 2 else r[off] for r in records) for key, off in fields}
    # Form INI dispatch blocks: last two string constructor inputs are key/section.
    # Restrict to known exact functions and indirect call encodings.
    def paths(start, end, ptr_lo, ptr_hi, calls):
        code = read(start, end-start)
        pairs = []
        strings = []
        for m in re.finditer(rb'\xba(.{4})|\xff\x53\x08|\xff\x13|\xff\x57\x0c|\xff\x57\x04', code, re.S):
            a = start + m.start()
            if m[1]:
                v = int.from_bytes(m[1], 'little')
                if ptr_lo <= v < ptr_hi:
                    strings.append((a, text(v)))
            elif m[0] in calls and len(strings) >= 2:
                (kaddr, key), (saddr, section) = strings[-2:]
                if section in ('system','path','screen','performance','sound') and re.fullmatch('[A-Z0-9_]+',key):
                    pairs.append((section,key,kaddr,saddr,a))
                    strings.clear()
        return pairs
    reads = paths(0x404f14,0x406200,0x49a97a,0x49ac4a,(b'\xff\x53\x08',b'\xff\x13'))
    writes = paths(0x4063a0,0x407330,0x49ac81,0x49af30,(b'\xff\x57\x0c',b'\xff\x57\x04'))
    check(0x4056c3,'4b 75 04 b1 01 eb 15')
    check(0x4056d0,'83 b8 ac 03 00 00 00 74 04 b1 01')
    check(0x406926,'83 b8 ac 03 00 00 00 74 05 bf 01 00 00 00')
    check(0x406a06,'0f be 81 7d 03 00 00 40 50')
    check(0x406a79,'0f be 81 7e 03 00 00')
    check(0x406a80,'2b d0')
    assert len(reads) == 33 and len(writes) == 35, (len(reads),len(writes))
    assert len({(s,k) for s,k,*_ in reads}) == len(reads)
    assert len({(s,k) for s,k,*_ in writes}) == len(writes)
    check(0x4055ed, '6a 00')
    check(0x40606d, '6a 01')
    check(0x405ca0, '83 fb 06 7d 07 bb 06 00 00 00 eb 0a 83 fb 40 7e 05 bb 40 00 00 00')
    for site in (0x405d30, 0x405dbc):
        check(site, '85 db 7d 04 33 db eb 0a 83 fb 20 7e 05 bb 20 00 00 00')
    check(0x40be70, 'ff 57 0c')
    check(0x40bf30, 'ff 56 08')
    check(0x40bc8f, '8d 04 85 00 fd 49 00')
    count = struct.unpack('<I', read(0x49ff10, 4))[0]
    assert count == 17
    pad = {}
    for i in range(count):
        row = struct.unpack('<8I', read(0x49fcf0 + i*32, 32))
        pad[text(row[7])] = row[4:7]
    assert len(pad) == count
    codes = [text(struct.unpack('<I', read(0x49a170+i*20, 4))[0]) for i in range(8)]
    assert codes == ['J','AE','F','G','','CS','CT','']
    check(0x401b9c, '8b 04 85 70 a1 49 00')
    check(0x406518, 'e8 57 b6 ff ff')
    return presets, reads, writes, pad, codes


if __name__ == '__main__':
    with ZipFile(sys.argv[1]) as z:
        presets, reads, writes, pad, codes = extract(z.read('option.exe'))
    print('key\tpreset_A\tpreset_B\tpreset_C')
    for key, row in presets.items():
        print(key, *row, sep='\t')
    for label, rows in [('read',reads),('write',writes)]:
        for s,k,ka,sa,a in rows:
            print(label,s,k,hex(ka),hex(sa),hex(a),sep='\t')
    for key, row in pad.items():
        print('gamepad1', key, *row, sep='\t')
    print('language table', repr(codes))
    print('Original utility preset and main-form dispatch receipts PASS')
