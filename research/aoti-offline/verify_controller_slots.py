#!/usr/bin/env python3
"""Read-only native controller-consumer evidence for pinned AOTI offline."""
import csv
import hashlib
import struct
import sys
from pathlib import Path

EXPECTED = '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'


def verify(exe):
    data = Path(exe).read_bytes()
    if hashlib.sha256(data).hexdigest() != EXPECTED:
        raise ValueError('wrong executable fingerprint')
    pe = struct.unpack_from('<I', data, 0x3c)[0]
    count = struct.unpack_from('<H', data, pe + 6)[0]
    opt_size = struct.unpack_from('<H', data, pe + 20)[0]
    base = struct.unpack_from('<I', data, pe + 24 + 28)[0]
    sections = []
    for i in range(count):
        name, _, rva, size, offset = struct.unpack_from('<8sIIII', data, pe + 24 + opt_size + 40*i)
        sections.append((name.rstrip(b'\0'), base + rva, size, offset))

    def read(va, n):
        for _, start, size, offset in sections:
            if start <= va and va + n <= start + size:
                return data[offset + va - start:offset + va - start + n]
        raise ValueError(f'not file-backed: {va:08X}')

    with Path(__file__).with_name('controller-slot-consumers.tsv').open(newline='', encoding='utf-8') as stream:
        rows = list(csv.DictReader(stream, delimiter='\t'))
    for row in rows:
        expected = bytes.fromhex(row['original_hex'])
        assert read(int(row['va'], 16), len(expected)) == expected, row
    _, _, size, offset = next(s for s in sections if s[0] == b'.text')
    text = data[offset:offset + size]
    # Literal operand census is not indirect-reference or dataflow analysis.
    assert text.count(struct.pack('<I', 0xD5D0C8)) == 205
    assert text.count(struct.pack('<I', 0x969EAC)) == 25
    print(f'{len(rows)} native byte spans and two literal-reference counts PASS')


if __name__ == '__main__':
    verify(sys.argv[1])
