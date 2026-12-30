"""Verify inline row-copy native boundaries and the emitted x86 adapter.
No native game code is executed. Optional online input is reference-only.
"""
from _repo import ROOT
from source_slice import declaration_range
import argparse
import hashlib
from pathlib import Path
import re
import struct
import subprocess
import tempfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--exe', type=Path, required=True)
parser.add_argument('--online', type=Path)
parser.add_argument('--obj', type=Path, help='Also inspect the actual integrated clang-cl object')
args = parser.parse_args()

profile = (ROOT/'profiles/aoti_offline.h').read_text()
block = profile.split('#define PSU_LIST_INLINE_GUARDS ', 1)[1].split('\n#define ', 1)[0]
guards = []
for va, n, data in re.findall(r'\{(0x[0-9a-f]+),(\d+),\{([^}]+)\}\}', block):
    expected = bytes(int(x, 0) for x in data.split(','))
    assert len(expected) == int(n)
    guards.append((int(va, 0), expected))
assert len(guards) == 15 and sum(len(x) for _, x in guards) == 185


def verify(path, online):
    b = path.read_bytes()
    fingerprint = ('7d6c807c90e3b5bb643f008a68f3de32c6f4e42d5bb51ba262ee86722e9fa1cd' if online else
                   '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32')
    assert hashlib.sha256(b).hexdigest() == fingerprint
    pe = struct.unpack_from('<I', b, 60)[0]
    assert b[pe:pe+4] == b'PE\0\0'
    opt = pe+24
    base = struct.unpack_from('<I', b, opt+28)[0]
    sec = opt+struct.unpack_from('<H', b, pe+20)[0]
    sections = [struct.unpack_from('<IIII', b, sec+40*i+8) for i in range(struct.unpack_from('<H', b, pe+6)[0])]

    def at(va, n):
        for _, rva, size, raw in sections:
            d = va-base-rva
            if 0 <= d and d+n <= size:
                return b[raw+d:raw+d+n]
        raise AssertionError(hex(va))

    shift = 0x900 if online else 0
    caller_shift = 0x970 if online else 0
    # The relocated graphics parent moves by a different amount than its row helper.
    for va, expected in guards:
        if va in (0x57df30, 0x57e08c):
            a = va+caller_shift
            if va == 0x57e08c and online:
                expected = expected[:9]+struct.pack('<i', 0x577530-(a+13))
        else:
            a = va+shift
        if va == 0x576db1 and online:
            expected = bytes.fromhex('a1d84ab600')
        assert at(a, len(expected)) == expected, hex(a)
    # Direct rel32 census over the first code-bearing section; not an indirect call census.
    _, rva, size, raw = sections[0]
    code = b[raw:raw+size]
    target = 0x576c30+shift
    calls = []
    for m in re.finditer(b'\xe8', code):
        i = m.start()
        if i+5 <= len(code) and base+rva+i+5+struct.unpack_from('<i', code, i+1)[0] == target:
            calls.append(base+rva+i)
    assert calls == [0x57e094+caller_shift], calls
    print(f'{path.name}: 15 spans / 185 bytes and unique direct caller PASS')


verify(args.exe, False)
if args.online:
    verify(args.online, True)

# The native copy has exactly three architectural outputs (ESI, EDI, ECX).
# Assert the actual emitted instructions recover these from the original S,
# preserve the other pushad slots, save/restore FPU state and leave INC native.
expected = bytes.fromhex(
    '9c817c241ce80300007254817c241cd0070000734a6089e581ec1002000083e4f00fae0424'
    'dbe3ff756cff752c8d453c50e800000000'
    '83c40c89c68b7d00b90c000000fcf3a5897d008d456c894504c7451800000000'
    '0fae0c2489ec619dc39d8d742418f3a5c3')


def check_obj(obj):
    dis = subprocess.check_output(['objdump', '-dr', '-Mintel', str(obj)], text=True)
    section = dis.split('<_hook_list_icon_inline>:', 1)[1]
    section = section.split('Disassembly of section', 1)[0]
    data = bytearray()
    for line in section.splitlines():
        m = re.match(r'\s*([0-9a-f]+):\s+((?:[0-9a-f]{2} )+)', line)
        if m:
            data.extend(bytes.fromhex(m.group(2)))
            if len(data) >= len(expected):
                break
    assert data == expected, data.hex()
    assert re.search(r'DISP32\s+_prepare_list_icon\b', section), section
    print(f'{obj.name}: exact {len(expected)}-byte x86 trampoline and prepare relocation PASS')


source = (ROOT/'modules/menu_and_world.inc').read_text()
hook = declaration_range(source, 'static __declspec(naked) void hook_list_icon_inline',
                         'static __declspec(naked) void hook_menu_scope')
with tempfile.TemporaryDirectory() as tmp:
    p = Path(tmp)
    c = p/'inline.c'
    c.write_text('typedef unsigned int u32;\nextern const u32* __cdecl prepare_list_icon(const u32*,u32,u32);\n'+
                 hook+'\nvoid (*probe)(void)=hook_list_icon_inline;\n')
    obj = p/'inline.obj'
    subprocess.run(['clang-cl', '--target=i686-pc-windows-msvc', '/nologo', '/c', '/O2', '/GS-', '/TC', '/Zl',
                    str(c), '/Fo'+str(obj)], check=True)
    check_obj(obj)
if args.obj:
    check_obj(args.obj)
