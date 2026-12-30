#!/usr/bin/env python3
"""Read-only MSVC x86 RTTI census for the pinned AOTI offline executable."""
import argparse
import hashlib
import json
import re
import struct
from pathlib import Path

EXPECTED_SHA = '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
CODE_START, CODE_END = 0x401000, 0x850000


class PE:
    def __init__(self, path):
        self.data = Path(path).read_bytes()
        if self.data[:2] != b'MZ':
            raise ValueError('not an MZ file')
        pe, = struct.unpack_from('<I', self.data, 0x3c)
        if self.data[pe:pe+4] != b'PE\0\0':
            raise ValueError('not a PE file')
        machine, count = struct.unpack_from('<HH', self.data, pe+4)
        opt_size, = struct.unpack_from('<H', self.data, pe+20)
        opt = pe+24
        magic, = struct.unpack_from('<H', self.data, opt)
        self.base, = struct.unpack_from('<I', self.data, opt+28)
        if (machine, magic, self.base) != (0x14c, 0x10b, 0x400000):
            raise ValueError('expected x86 PE32 at image base 0x400000')
        self.sections = []
        for i in range(count):
            _, vs, rva, size, raw = struct.unpack_from('<8sIIII', self.data, opt+opt_size+40*i)
            if raw+size > len(self.data):
                raise ValueError('truncated section')
            if size:
                self.sections.append((self.base+rva, self.data[raw:raw+min(size, vs or size)]))

    def read(self, va, count):
        for start, data in self.sections:
            d = va-start
            if 0 <= d and d+count <= len(data):
                return data[d:d+count]
        raise ValueError(f'unmapped file-backed address {va:#x}')

    def unpack(self, fmt, va):
        return struct.unpack(fmt, self.read(va, struct.calcsize(fmt)))

    def u32(self, va):
        return self.unpack('<I', va)[0]


def census(pe, code_start=CODE_START, code_end=CODE_END):
    # Retain raw MSVC names; no guessed demangling or function extent recovery.
    types = {}
    for start, data in pe.sections:
        for m in re.finditer(rb'\.\?A[UV][!-~]{1,512}\x00', data):
            va = start+m.start()-8
            if va % 4 == 0 and m.start() >= 8 and m.group().endswith(b'@@\x00'):
                types[va] = m.group()[:-1].decode('ascii')
    locators = {}
    for start, data in pe.sections:
        if code_start <= start < code_end:
            continue
        for off, (td,) in enumerate(struct.iter_unpack('<I', data[:len(data)//4*4])):
            if td not in types or off < 3 or off*4+8 > len(data):
                continue
            va = start+off*4-12
            try:
                signature, subobject, cd, type_desc, ch = pe.unpack('<5I', va)
                hs, attrs, count, arr = pe.unpack('<4I', ch)
                if signature != 0 or hs != 0 or subobject > 0x100000 or not 1 <= count <= 4096:
                    continue
                bases = []
                for ptr in pe.unpack(f'<{count}I', arr):
                    bt, children, mdisp, pdisp, vdisp, flags = pe.unpack('<IIiiiI', ptr)
                    if bt not in types or children >= count:
                        raise ValueError('invalid base descriptor')
                    bases.append({'type_descriptor': bt, 'name': types[bt], 'descriptor': ptr,
                                  'contained_bases': children, 'mdisp': mdisp,
                                  'pdisp': pdisp, 'vdisp': vdisp, 'attributes': flags})
                if bases[0]['type_descriptor'] != type_desc or bases[0]['contained_bases'] != count-1:
                    continue
                locators[va] = {'type_descriptor': type_desc, 'name': types[type_desc],
                                'subobject_offset': subobject, 'constructor_displacement_offset': cd,
                                'hierarchy_descriptor': ch, 'hierarchy_attributes': attrs, 'bases': bases}
            except (ValueError, struct.error):
                continue
    tables = []
    for start, data in pe.sections:
        if code_start <= start < code_end:
            continue
        for off, (col,) in enumerate(struct.iter_unpack('<I', data[:len(data)//4*4])):
            if col not in locators or off*4+8 > len(data):
                continue
            first, = struct.unpack_from('<I', data, off*4+4)
            if code_start <= first < code_end:
                tables.append({'vtable': start+off*4+4, 'locator': col, 'first_method': first,
                               **locators[col]})
    return sorted(tables, key=lambda t: t['vtable'])


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('exe', type=Path)
    p.add_argument('output', type=Path)
    args = p.parse_args()
    pe = PE(args.exe)
    sha = hashlib.sha256(pe.data).hexdigest()
    if sha != EXPECTED_SHA:
        p.error('reference executable SHA-256 does not match the pinned research profile')
    tables = census(pe)
    result = {'schema_version': 1, 'reference_sha256': sha, 'address_kind': 'preferred-image VA',
              'image_base': pe.base, 'vtable_candidates': tables}
    args.output.write_text(json.dumps(result, indent=2, sort_keys=True)+'\n', encoding='utf-8')
    print(f'{len(tables)} RTTI-backed vtable candidates, {len({t["type_descriptor"] for t in tables})} distinct type descriptors')


if __name__ == '__main__':
    main()
