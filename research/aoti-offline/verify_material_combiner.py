#!/usr/bin/env python3
"""Read-only audit of the 11 native NN texture combiner branches in pinned AOTI PC builds."""
import argparse
import hashlib
import json
from pathlib import Path
from extract_rtti import PE

PROFILES = {
    'offline': ('97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32', 0x72EF34, 0x72E54B, 0x72E724, 0x71FEE0),
    'online': ('7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd', 0x72B114, 0x72A72B, 0x72A904, 0x71C0C0),
}


def trace(pe, entry, begin, end, wrapper):
    stack, writes = [], []
    pc = entry
    for _ in range(100):
        if pc == end:
            if stack:
                raise ValueError('unbalanced argument stack')
            return writes
        if not begin <= pc < end:
            raise ValueError(f'out-of-range branch {pc:#x}')
        op = pe.read(pc, 1)[0]
        if op == 0x6A:
            stack.append(pe.unpack('<b', pc + 1)[0]); pc += 2
        elif op == 0x68:
            stack.append(pe.u32(pc + 1)); pc += 5
        elif op == 0x56:
            stack.append('stage'); pc += 1
        elif op == 0xE8:
            target = pc + 5 + pe.unpack('<i', pc + 1)[0]
            if target != wrapper or len(stack) < 3 or stack[-1] != 'stage':
                raise ValueError(f'unexpected call or arguments at {pc:#x}')
            value, state, _ = stack[-3:]
            if not isinstance(value, int) or not isinstance(state, int):
                raise ValueError('nonconstant state/value')
            writes.append((state, value)); pc += 5
        elif op in (0xE9, 0xEB):
            size, fmt = (5, '<i') if op == 0xE9 else (2, '<b')
            pc += size + pe.unpack(fmt, pc + 1)[0]
        elif op == 0x83 and pe.read(pc + 1, 1) == b'\xc4':
            amount = pe.read(pc + 2, 1)[0]
            if amount == 0 or amount % 4 or amount // 4 > len(stack):
                raise ValueError('invalid stack adjustment')
            del stack[-(amount // 4):]; pc += 3
        else:
            raise ValueError(f'unexpected instruction {op:#x} at {pc:#x}')
    raise ValueError('branch did not terminate')


def recover(path, profile):
    expected, table, begin, end, wrapper = PROFILES[profile]
    if hashlib.sha256(path.read_bytes()).hexdigest() != expected:
        raise ValueError(f'{profile} fingerprint mismatch')
    pe = PE(path)
    entries = pe.unpack('<11I', table)
    return {f'{i:X}': trace(pe, entry, begin, end, wrapper)
            for i, entry in enumerate(entries, 1)}


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('offline', type=Path)
    parser.add_argument('online', type=Path)
    args = parser.parse_args()
    offline = recover(args.offline, 'offline')
    online = recover(args.online, 'online')
    if offline != online:
        raise SystemExit('PC profile state-write sequences differ')
    print(json.dumps(offline, indent=2))
    print('PASS: 22 branches; identical ordered state writes in both profiles.')
