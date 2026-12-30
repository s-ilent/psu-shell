#!/usr/bin/env python3
"""Read-only TCameraManager refresh/publication boundary, pinned AOTI builds."""
import argparse
from hashlib import sha256
from pathlib import Path
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'aoti-offline'))
from extract_rtti import PE

# Manager method, list refresh, core rebuild, apply, fallback, builder, vtable.
PROFILES = {
    'offline': ('97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32',
                (0x489e90, 0x488670, 0x489ae0, 0x489b50, 0x489c00, 0x489720, 0x8acba4),
                ('d50349e0c3fe6955c0413c5f3ab4052ef6bc53dba6e05b6aa32ea1dccb5ebf2e',
                 '3016f3f5ce5da4786dc6a403af28eb723d79bd8792b27a6f287912b544e90bcc')),
    'online': ('7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd',
               (0x489f80, 0x4887a0, 0x489c10, 0x489c80, 0x489d30, 0x489850, 0x8958e4),
               ('ce86376550de437e0b1880adc531f711aaadd9befda55aef48fa1288aa4a0c14',
                '92b75fae6651793d8790103424e107196f9b7e9b6c168d457de23cc8486b60d4')),
}
REBUILD_SHA = '4d6a9d8fd0ab49a6bc92a86c366759a33815579ed032bc3be33363bb45933777'


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def edge(read, va, opcode, target):
    data = read(va, 5)
    require(data[0] == opcode and va + 5 + struct.unpack_from('<i', data, 1)[0] == target,
            f'edge {va:#x} -> {target:#x}')


def spans(profile):
    _, addresses, hashes = profile
    manager, refresh, rebuild, *_ = addresses
    return ((manager, 48, hashes[0]), (refresh, 50, hashes[1]), (rebuild, 108, REBUILD_SHA))


def verify(read, profile):
    _, (manager, refresh, rebuild, apply, fallback, builder, table), _ = profile
    for va, size, digest in spans(profile):
        require(sha256(read(va, size)).hexdigest() == digest, f'body {va:#x}')
    # Rebuild before active-slot apply; fallback when there is no active core.
    edge(read, manager, 0xe8, refresh)
    edge(read, manager + 36, 0xe8, apply)
    edge(read, manager + 43, 0xe9, fallback)
    edge(read, refresh + 23, 0xe8, rebuild)
    edge(read, rebuild + 87, 0xe8, builder)
    # RTTI-backed virtual slot 2, not an inferred direct-call owner.
    u32 = lambda va: struct.unpack('<I', read(va, 4))[0]
    require(u32(table + 8) == manager, 'manager virtual slot')
    locator = u32(table - 4)
    require(read(locator, 12) == bytes(12), 'complete-object locator')
    name = b'.?AVTCameraManager@@\0'
    require(read(u32(locator + 12) + 8, len(name)) == name, 'manager RTTI name')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in PROFILES:
        parser.add_argument('--' + name, type=Path, required=True)
    parser.add_argument('--mutate', action='store_true')
    args = parser.parse_args()
    count = 0
    for name, profile in PROFILES.items():
        pe = PE(getattr(args, name))
        require(sha256(pe.data).hexdigest() == profile[0], name + ' executable identity')
        verify(pe.read, profile)
        if args.mutate:
            for start, size, _ in spans(profile):
                for address in range(start, start + size):
                    def mutated(va, n):
                        data = bytearray(pe.read(va, n))
                        if va <= address < va + n:
                            data[address - va] ^= 1
                        return data
                    try:
                        verify(mutated, profile)
                    except ValueError:
                        count += 1
                    else:
                        raise ValueError(f'accepted mutation {name}:{address:#x}')
            verify(pe.read, profile)
        print(f'PASS {name}: 206 native bytes, five call/jump edges, TCameraManager slot 2')
    if args.mutate:
        print(f'PASS: {count} individual code-byte mutations rejected; clean retry accepted')


if __name__ == '__main__':
    main()
