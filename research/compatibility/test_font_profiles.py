#!/usr/bin/env python3
"""Mutate individual online dependency bytes without modifying either PE."""
import argparse
from pathlib import Path
import struct
from verify_font_profiles import (CONSTANTS, EXPECTED_SHA, ONLINE_SHA, OFF_RANGE, ON_RANGE,
                                  identity, receipts, verify_body, verify_native)


class Mutated:
    def __init__(self, pe, address):
        self.pe, self.address = pe, address

    def read(self, address, count):
        data = bytearray(self.pe.read(address, count))
        offset = self.address-address
        if 0 <= offset < count:
            data[offset] ^= 1
        return bytes(data)

    def unpack(self, fmt, address):
        return struct.unpack(fmt, self.read(address, struct.calcsize(fmt)))

    def u32(self, address):
        return self.unpack('<I', address)[0]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--offline', type=Path, required=True)
    parser.add_argument('--online', type=Path, required=True)
    args = parser.parse_args()
    off = identity(args.offline, EXPECTED_SHA, 0xab0000, OFF_RANGE)
    on = identity(args.online, ONLINE_SHA, 0x8be000, ON_RANGE)
    verify_native(off, on)
    count = 0
    for row in receipts():
        for address in range(row['online'], row['online']+row['length']+1):
            try:
                verify_body(off, Mutated(on, address), row)
            except ValueError:
                count += 1
            else:
                raise RuntimeError(f'accepted mutated body byte {address:#x}')
    extra = (set(range(0x4b7700, 0x4b7700+0x1b8+1)) |
             set(range(0x86f828, 0x86f828+64)) |
             set(range(0x89e0dc, 0x89e0e0)))
    for line in CONSTANTS.splitlines():
        start = int(line.split()[1], 16)
        extra.update(range(start, start+4))
    for address in sorted(extra):
        try:
            verify_native(off, Mutated(on, address))
        except ValueError:
            count += 1
        else:
            raise RuntimeError(f'accepted mutated dependency byte {address:#x}')
    verify_native(off, on)
    if count != 6135:
        raise RuntimeError(f'unexpected mutation count: {count}')
    print(f'PASS: {count} individual online dependency-byte mutation tests')


if __name__ == '__main__':
    main()
