"""Read-only receipts for native resolution-mode consumers (AOTI offline)."""
import hashlib
import struct
import sys
from pathlib import Path


def verify(path):
    data = Path(path).read_bytes()
    if hashlib.sha256(data).hexdigest() != '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32':
        raise ValueError('unsupported executable fingerprint')
    def read(va, n):
        for start, offset, size in ((0x401000, 0x400, 0x44f800), (0x853000, 0x451c00, 0xdbe00), (0x92f000, 0x52da00, 0x81000)):
            if start <= va and va+n <= start+size:
                p = offset+va-start
                return data[p:p+n]
        raise ValueError(f'unmapped span {va:x}')
    def check(va, expected):
        if read(va, len(expected)) != expected:
            raise ValueError(f'byte mismatch {va:x}')
    def word(va):
        return struct.unpack('<I', read(va, 4))[0]
    sites = (0x49f8c3, 0x4a11d0, 0x58c25d, 0x5d4a83, 0x5d4b09, 0x5d52d9, 0x75b4b6)
    needle = struct.pack('<I', 0x93fe90)
    code = read(0x401000, 0x44f800)
    hits = []
    p = code.find(needle)
    while p != -1:
        hits.append(0x401000+p-1)
        p = code.find(needle, p+1)
    if tuple(hits) != sites:
        raise ValueError('direct mode operand census changed')
    for va in sites:
        check(va, (b'\xa3' if va == sites[-1] else b'\xa1') + needle)
    spans = {0x49f8d8:'d80cc544d78a00', 0x49f8e3:'d80cc548d78a00',
             0x58c15e:'c745009c9b8b00', 0x58c25d:'a190fe930083c0e93bc37c1283f805730dd90485709c8b00d91df4d69600',
             0x58bf9f:'d825f4d69600', 0x58c019:'894864',
             0x58c9b4:'d905f4d69600d80d4c9a9000', 0x58ca74:'d905f4d696008bc3d80d4c9a9000',
             0x4a11d0:'a190fe9300c3', 0x75b493:'e8385dd4ff83f816'}
    for va, expected in spans.items():
        check(va, bytes.fromhex(expected))
    edges = {0x49f5fe:0x49f610, 0x49f65c:0x489040, 0x49f6e5:0x4894a0,
             0x58c153:0x563bb0, 0x58c118:0x58bf80, 0x58c0d1:0x58bf80, 0x5e599c:0x58bf80,
             0x75b493:0x4a11d0, 0x761c9f:0x4a11d0, 0x761277:0x761c80, 0x761d0e:0x80aec0,
             0x46d926:0x75b490, 0x5ed734:0x75b490, 0x4778c2:0x761270, 0x4778d9:0x761270}
    for va, target in edges.items():
        check(va, b'\xe8'+struct.pack('<i', target-va-5))
    for va, floats in ((0x8ad744+23*8, (1,1,1.25,1.25,1.6,1.6,2,2,2,32/15,2,1.5)),
                       (0x8b9c70, (6,9,14,16,16)), (0x96d6f4,(6,)), (0x909a4c,(18,))):
        check(va, struct.pack('<'+'f'*len(floats), *floats))
    vt = 0x8b9b9c
    td = word(word(vt-4)+12)
    check(td+8, b'.?AVTBroadCast@@\0')
    check(vt+8, struct.pack('<I', 0x58c920))
    print(f'PASS: {len(sites)} direct mode operands, {len(spans)} spans, {len(edges)} call edges, four data receipts, TBroadCast RTTI and slot')


if __name__ == '__main__':
    verify(sys.argv[1])
