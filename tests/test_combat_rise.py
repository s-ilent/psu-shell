"""Exercise the actual combat-number adapters and optional pinned executable receipts."""
from _repo import ROOT as _REPO_ROOT
import argparse
import hashlib
from pathlib import Path
import re
import struct
import subprocess
import tempfile

root = _REPO_ROOT
parser = argparse.ArgumentParser()
parser.add_argument('--exe', type=Path)
args = parser.parse_args()
source = (root/'trace.c').read_text()
adapters = source[source.index('/* Native register ABI: ECX value'):source.index('#include "core/render_lifecycle.inc"')]
source = (root/'modules/geometry_policy.inc').read_text()
policy = source[source.index('static float combat_number_factor'):]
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
            if 0 <= d and d+n <= size: return b[raw+d:raw+d+n]
        raise AssertionError(hex(va))
    profile = (root/'profiles/aoti_offline.h').read_text()
    spans = re.findall(r'^#define PSU_NUMBER_RISE_([A-Z_]+) (0x[0-9a-f]+)\n#define PSU_NUMBER_RISE_\1_SIG \{([^}]+)\}', profile, re.M)
    assert len(spans) == 11
    for label, va, raw in spans:
        expected = bytes(int(x,16) for x in raw.split(','))
        assert at(int(va,16),len(expected)) == expected, label
    for a, target in [(0x595e89,0x595eb0),(0x595e5c,0x595f80),(0x595e2e,0x596000),(0x595f6a,0x5960c0),(0x595fe7,0x5960c0),(0x5960b4,0x5960c0)]:
        op, disp = struct.unpack('<Bi',at(a,5))
        assert op == 0xe8 and a+5+disp == target, hex(a)
    assert struct.unpack('<f',at(0x909b14,4))[0] == 30.0
    print('PASS: 11 native signature spans and 6 direct call edges')
with tempfile.TemporaryDirectory() as tmp:
    p = Path(tmp)
    (p/'adapters.inc').write_text(adapters)
    (p/'policy.inc').write_text(policy)
    for flags in [['cc','-O2'],['clang','-O1','-fsanitize=address,undefined','-fno-sanitize-recover=all']]:
        exe = p/'test'
        subprocess.run(flags+['-I',str(root),'-I',str(p),str(root/'tests/test_combat_rise.c'),'-lm','-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
    (p/'probe.c').write_text('''typedef unsigned int u32;
#define PSU_SCREEN_WIDTH 0x93fe98
#define PSU_SCREEN_HEIGHT 0x93fe9c
#define PSU_NUMBER_RENDER 0x5960c0
#define PSU_NUMBER_VEC_SCALE 0x779e20
#define PSU_NUMBER_RISE_A 0x595eb0
#define PSU_NUMBER_RISE_B 0x595f80
#define PSU_NUMBER_RISE_C 0x596000
#include "core/ui_scale.h"
#include "policy.inc"
#include "adapters.inc"
void *rise_exports[]={(void*)hook_number_rise_a,(void*)hook_number_rise_b,(void*)hook_number_rise_c,(void*)hook_combat_number,(void*)hook_combat_number_half};
''')
    obj=p/'probe.obj'
    subprocess.run(['clang-cl','--target=i686-pc-windows-msvc','/nologo','/O2','/GS-','/I'+str(root),'/c',str(p/'probe.c'),'/Fo'+str(obj)],check=True)
    asm=subprocess.check_output(['objdump','-d','-Mintel',str(obj)],text=True)
    for name,decorated,target,cleanup in [('a',24,0x595eb0,16),('b',16,0x595f80,8),('c',24,0x596000,16)]:
        block=asm.split(f'<@hook_number_rise_{name}@{decorated}>:')[1].split('\n\n')[0]
        assert hex(target) in block and re.search(r'\bret\s+'+hex(cleanup)+r'\b',block),block
    print('PASS: x86 fastcall rise adapter targets and RET 16/8/16')
