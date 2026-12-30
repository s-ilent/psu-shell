#!/usr/bin/env python3
"""Read the little-endian version-2 NMLL font archive; no generic NBL claim."""
import argparse
import struct
from pathlib import Path

import mpmath as mp

NAMES = {'sega.bin', 'segafon.bin', 'sjis2uni.bin'}
MAX_PAYLOAD = 16 * 1024 * 1024
MASK = 0xffffffff


def pi_words():
    # Standard Blowfish initialization constants: 8336 hex digits of pi.
    # Use extra precision and check both ends, avoiding a copied constant table.
    with mp.workprec(33500):
        digits = int((mp.pi - 3) * mp.mpf(2)**33344)
    words = struct.unpack('>1042I', digits.to_bytes(4168, 'big'))
    if words[:3] != (0x243f6a88, 0x85a308d3, 0x13198a2e) or words[-1] != 0x3ac372e6:
        raise ValueError('invalid Blowfish initial constants')
    return words


class NblCipher:
    """NMLL LE variant: little-endian words and reversed F byte order."""
    def __init__(self, key):
        words = pi_words()
        self.p = [x ^ key for x in words[:18]]
        self.s = list(words[18:])
        l = r = 0
        for table in (self.p, self.s):
            for i in range(0, len(table), 2):
                l, r = self.encrypt_pair(l, r)
                table[i:i+2] = [l, r]

    def f(self, x):
        s = self.s
        return ((((s[x & 255] + s[256 + (x >> 8 & 255)]) & MASK) ^ s[512 + (x >> 16 & 255)]) + s[768 + (x >> 24)]) & MASK

    def encrypt_pair(self, l, r):
        for i in range(0, 16, 2):
            l ^= self.p[i]; r ^= self.f(l)
            r ^= self.p[i+1]; l ^= self.f(r)
        return r ^ self.p[17], l ^ self.p[16]

    def decrypt_pair(self, l, r):
        for i in range(17, 1, -2):
            l ^= self.p[i]; r ^= self.f(l)
            r ^= self.p[i-1]; l ^= self.f(r)
        return r ^ self.p[0], l ^ self.p[1]

    def transform(self, data, encrypt=False):
        whole = len(data) & ~7
        fn = self.encrypt_pair if encrypt else self.decrypt_pair
        return b''.join(struct.pack('<II', *fn(l, r)) for l, r in struct.iter_unpack('<II', data[:whole])) + data[whole:]


def prs(data, expected):
    if not 0 <= expected <= MAX_PAYLOAD:
        raise ValueError('invalid PRS expected size')
    pos = bits = ctrl = 0
    out = bytearray()

    def byte():
        nonlocal pos
        if pos >= len(data):
            raise ValueError('truncated PRS stream')
        v = data[pos]; pos += 1
        return v

    def bit():
        nonlocal bits, ctrl
        if not bits:
            ctrl = byte(); bits = 8
        v = ctrl & 1; ctrl >>= 1; bits -= 1
        return v

    while True:
        if bit():
            if len(out) >= expected:
                raise ValueError('PRS output overflow')
            out.append(byte())
            continue
        if bit():
            v = byte() | (byte() << 8)
            if v == 0:
                break
            offset = (v >> 3) - 8192
            count = (v & 7) + 2 if v & 7 else byte() + 1
        else:
            count = 2 + 2*bit() + bit()
            offset = byte() - 256
        if not -len(out) <= offset < 0 or len(out) + count > expected:
            raise ValueError('PRS invalid copy')
        for _ in range(count):
            out.append(out[offset])
    if len(out) != expected or pos != len(data):
        raise ValueError('PRS size/termination mismatch')
    return bytes(out)


def extract(data):
    if len(data) < 0x150 or data[:4] != b'NMLL':
        raise ValueError('expected little-endian NMLL')
    ver, name_len, header, n, size, packed, pointers, key = struct.unpack_from('<HH6I', data, 4)
    if (ver, name_len, header, n, pointers) != (2, 34, 0x150, 3, 0) or any(data[0x20:0x30]):
        raise ValueError('unsupported font archive header')
    start = (header + 0x7ff) & ~0x7ff
    length = packed or size
    if not 0 < size <= MAX_PAYLOAD or not 0 < length <= MAX_PAYLOAD or start + length > len(data):
        raise ValueError('invalid archive payload bounds')
    if len(data) != (start + length + 0x7ff) & ~0x7ff:
        raise ValueError('unexpected archive tail')
    cipher = NblCipher(key) if key else None
    def decode(b):
        return cipher.transform(b) if cipher else b
    members = {}
    intervals = []
    for i in range(n):
        off = 0x30 + i*0x60
        if data[off:off+4] != b'STD\0':
            raise ValueError('unexpected member type')
        h = decode(data[off+0x10:off+0x40])
        try:
            name = h[:32].split(b'\0')[0].decode('ascii')
        except UnicodeDecodeError as e:
            raise ValueError('invalid member name') from e
        pos, count, ppos, psize = struct.unpack_from('<4I', h, 32)
        if name not in NAMES or name in members or ppos or psize or not count or pos+count > size:
            raise ValueError('invalid font archive member')
        if any(pos < end and begin < pos+count for begin,end in intervals):
            raise ValueError('overlapping members')
        intervals.append((pos,pos+count)); members[name] = (pos,count)
    raw = decode(data[start:start+length])
    payload = prs(raw, size) if packed else raw
    return {name:payload[pos:pos+count] for name,(pos,count) in members.items()}


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('archive', type=Path)
    p.add_argument('--out', required=True, type=Path)
    a = p.parse_args()
    try:
        members = extract(a.archive.read_bytes())
        a.out.mkdir(parents=True, exist_ok=False)
        for name,data in members.items():
            (a.out/name).write_bytes(data)
            print(name, len(data))
    except (ValueError,OSError) as e:
        p.error(str(e))


if __name__ == '__main__':
    main()
