#!/usr/bin/env python3
"""Read-only TYPDSystem texture/atlas contract for the pinned AOTI offline PE."""
import hashlib
import pathlib
import struct
import sys

SHA = '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'


def verify(data):
    if hashlib.sha256(data).hexdigest() != SHA:
        raise ValueError('wrong executable fingerprint')
    pe = struct.unpack_from('<I', data, 60)[0]
    if data[pe:pe+4] != b'PE\0\0' or struct.unpack_from('<H', data, pe+4)[0] != 0x14c:
        raise ValueError('expected x86 PE')
    base = struct.unpack_from('<I', data, pe+24+28)[0]
    start = pe+24+struct.unpack_from('<H', data, pe+20)[0]
    sections = [struct.unpack_from('<IIII', data, start+i*40+8)
                for i in range(struct.unpack_from('<H', data, pe+6)[0])]

    def read(va, length):
        rva = va-base
        for _, addr, size, off in sections:
            if addr <= rva <= addr+size-length:
                return data[off+rva-addr:off+rva-addr+length]
        raise ValueError(f'unmapped {va:#x}')

    def word(va):
        return struct.unpack('<I', read(va, 4))[0]

    def check(va, expected):
        if read(va, len(expected)) != expected:
            raise ValueError(f'receipt mismatch at {va:#x}')

    for vt, name in [(0x8ae04c, 'TYPDSystem'), (0x8ad964, 'TYPDItemTask'),
                     (0x8ad950, 'TYPDDrawPrimitive3DPCT')]:
        locator = word(vt-4)
        descriptor = word(locator+12)
        check(descriptor+8, ('.?AV'+name+'@@\0').encode())
    check(0x8ae04c+0x5c, struct.pack('<5I', 0x4aeb20, 0x4a9bc0, 0x4aec00, 0x4aec80, 0x4aecc0))
    check(0x9099a0, struct.pack('<f', .5))
    receipts = {
        0x7cb7cf: 'c706ec3c8600892f892b894e08894610895614',
        0x7cb809: 'ff525c8b4e08575389460c',
        0x7cbb8f: 'ff5260',
        0x4aeb52: '8b44240c8b48048b510c8916c74604000000',
        0x4aebde: '897804',
        0x4a9bd5: 'c20400',
        0x4aec1a: '8b0185c074598b49043b087d528b500485d2744b8d0449c1e00503c27441668b481c6685c9668b401e74',
        0x4aec88: '8b0885c974278b40043b017d208b51048d0440c1e0050fb74c101c03c28b542408890a0fb7401e8b4c240c',
        0x4aecc8: '8b48048b105152e86cde2600',
        0x71ec14: 'a324dea5008b400485c07510508b44240c50e835ffffff83c4085ec38b5424088d0c49c1e10503c85152e8',
        0x71ebd8: '8b57205256e87e14000083c408',
        0x7cc0cd: '8d14808b7cd5088d4cd500',
    }
    for va, pattern in receipts.items():
        check(va, bytes.fromhex(pattern))
    print(f'PASS: pinned SHA, 3 RTTI identities, 5 texture slots, UV bias, {len(receipts)} instruction receipts')


if __name__ == '__main__':
    verify(pathlib.Path(sys.argv[1]).read_bytes())
