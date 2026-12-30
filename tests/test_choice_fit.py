"""Exercise the actual selector transform and verify the native dialogue replacement path."""
from _repo import ROOT as _REPO_ROOT
import argparse
import hashlib
from pathlib import Path
import struct
import subprocess
import tempfile
from source_slice import declaration_range

root = _REPO_ROOT
parser = argparse.ArgumentParser()
parser.add_argument('--exe', type=Path)
args = parser.parse_args()
if args.exe:
    b = args.exe.read_bytes()
    assert hashlib.sha256(b).hexdigest() == '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
    pe = struct.unpack_from('<I', b, 0x3c)[0]
    assert b[pe:pe+4] == b'PE\0\0'
    nsec = struct.unpack_from('<H', b, pe+6)[0]
    opt = struct.unpack_from('<H', b, pe+20)[0]
    base = struct.unpack_from('<I', b, pe+24+28)[0]
    sections = [struct.unpack_from('<IIII', b, pe+24+opt+40*i+8) for i in range(nsec)]
    def at(va, n):
        for _, rva, size, raw in sections:
            d = va-base-rva
            if 0 <= d and d+n <= size:
                return b[raw+d:raw+d+n]
        raise AssertionError(hex(va))
    spans = {
        0x5eb8c3:'e85804000084c0740bc7465cffffffffc6465801',
        0x5eb908:'e8b3e9000083c42085c0894648',
        0x5eb91d:'c7463c02000000b0015ec21800',
        0x5ebd20:'8b463c5333db32d24883f8040f8796000000ff2485d0bd5e00',
        0x5ebd55:'8b46483bc3746c8d4820e85ce90000b201895e48895e3c',
        0x5ebd70:'8b46443bc37451e8a4e40000b201895e44895e3c',
        0x5ebd88:'8b46403bc37439e8bcf30000b201895e40895e3c',
        0x5fa6c0:'8b41088b490c8bd023d183faff741e5150e8caaaf5ff',
        0x5fa7c3:'8b108d4e44518bc8ff5254',
    }
    for va, hx in spans.items():
        expected = bytes.fromhex(hx)
        assert at(va, len(expected)) == expected, hex(va)
    assert struct.unpack('<5I', at(0x5ebdd0,20)) == (0x5ebd39,0x5ebd55,0x5ebd70,0x5ebd88,0x5ebda0)
    print('PASS: nine native dialogue replacement/position spans and dispatch table')
source = (root/'modules/geometry_policy.inc').read_text()
bubble = source[source.index('static int bubble_delta'):source.index('static int bubble_site')]
geometry = declaration_range(source, 'typedef struct {u32 kind,w,h;float dx,dy;} OwnerTransform;',
                             'static int safe_area_transform')
source = (root/'modules/owner_scope.inc').read_text()
owner = source[source.index('/* Choose the nearest pivot'):source.index('static void begin_selectable_text')]
with tempfile.TemporaryDirectory() as tmp:
    p = Path(tmp)
    (p/'geometry.inc').write_text(bubble+geometry)
    (p/'owner.inc').write_text(owner)
    for flags in [['cc','-O2'], ['clang','-O1','-fsanitize=address,undefined','-fno-sanitize-recover=all']]:
        exe = p/'test'
        subprocess.run(flags+['-I',str(root),'-I',str(p),str(root/'tests/test_choice_fit.c'),'-lm','-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
