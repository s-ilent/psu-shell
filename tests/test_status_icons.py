"""Actual low-atlas rating-strip sidecar policy; optional pinned executable validation."""
from _repo import ROOT as _REPO_ROOT
import argparse
import hashlib
from pathlib import Path
import re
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
    profile = (root/'profiles/aoti_offline.h').read_text()
    spans = re.findall(r'^#define PSU_STATUS_ICON_([A-Z_0-9]+) (0x[0-9a-f]+)\n#define PSU_STATUS_ICON_\1_SIG \{([^}]+)\}', profile, re.M)
    assert len(spans) == 43
    for label, va, raw in spans:
        expected = bytes(int(x,16) for x in raw.split(','))
        assert at(int(va,16),len(expected)) == expected, label
    for slot, target in [(0x8bde54,0x5b3320),(0x8bdcac,0x5b0ee0)]:
        assert struct.unpack('<I',at(slot,4))[0] == target
    for site in (0x5b33e7,0x5b1029):
        op, disp = struct.unpack('<Bi',at(site,5))
        assert op == 0xe8 and site+5+disp == 0x5c0ee0
    for site, target in [(0x5b339a,0x5b3460), (0x5b0faa,0x5b21f0), (0x5b0fd0,0x5b21f0), (0x5b0f97,0x5b1ac0), (0x5b0ff5,0x5b56f0), (0x5b33b6,0x5b56f0), (0x5b33a8,0x5b3690), (0x5b0fe3,0x5b3690), (0x5b36cd,0x5b52f0), (0x5b35e7,0x56a460), (0x5b2358,0x5c0b60), (0x5b1c4c,0x5c0b60)]:
        op, disp = struct.unpack('<Bi',at(site,5))
        assert op == 0xe8 and site+5+disp == target
    print('PASS: 43 native signature spans, two slots and 14 call edges')
source = (root/'modules/geometry_policy.inc').read_text()
geometry = source[source.index('static int bubble_delta'):source.index('static int bubble_site')]
geometry += declaration_range(source, 'typedef struct {u32 kind,w,h;float dx,dy;} OwnerTransform;',
                              'static int safe_area_transform')
geometry += source[source.index('static int map_icon_record'):source.index('static u32 map_large_icon_records')]
source = (root/'modules/icon_queue.inc').read_text()
sidecar = source[:source.index('#ifndef HOST_TEST')]+'#endif\n'
with tempfile.TemporaryDirectory() as tmp:
    p = Path(tmp)
    (p/'geometry.inc').write_text(geometry)
    (p/'sidecar.inc').write_text(sidecar)
    for flags in [['cc','-O2'],['clang','-O1','-fsanitize=address,undefined','-fno-sanitize-recover=all']]:
        exe = p/'test'
        for fixture in ('test_status_icons.c', 'test_icon_batch_nesting.c'):
            subprocess.run(flags+['-I',str(root),'-I',str(p),str(root/'tests'/fixture),'-lm','-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True)
