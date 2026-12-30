"""Test the actual radar ownership/viewport helpers and pinned native receipts."""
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
profile = (root/'profiles/aoti_offline.h').read_text()
source = (root/'modules/radar.inc').read_text()
helper = source[source.index('/* The mask/clear path reads'):source.index('static u32 radar_log_count')]
assert '#if' not in helper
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
    def u32(va):
        return struct.unpack('<I', at(va,4))[0]
    spans = re.findall(r'^#define PSU_RADAR_OWNER_([0-9A-F]+)_SITE (0x[0-9a-f]+)\n#define PSU_RADAR_OWNER_\1_SIG \{([^}]+)\}', profile, re.M)
    assert len(spans) == 12
    for label, va, raw in spans:
        expected = bytes(int(x,16) for x in raw.split(','))
        assert int(label,16)==int(va,16)
        assert at(int(va,16),len(expected)) == expected, label
    for vt, name, first in [(0x8bb5ec,'TRadarMap',0x59d570),(0x8bb904,'TRadarMapFrame',0x59dff0)]:
        td = u32(u32(vt-4)+12)
        expected = ('.?AV'+name+'@@\0').encode()
        assert at(td+8,len(expected)) == expected
        assert u32(vt)==first
    # Arrow template outputs are the same buffers written by the native
    # marker projection path, not independent fixed-size sprite inputs.
    for a, hx in [(0x5d54e6,'c744244c90dd9600c7442450a0dd9600'),
                  (0x5d5788,'a1a0dd96008b08'),(0x5d57f0,'a190dd9600'),
                  (0x96dd90,'20e9d500'),(0x96dda0,'68e9d500'),
                  (0x5d59b9,'68000020c16a0c8d442438506a00e894771400')]:
        expected = bytes.fromhex(hx)
        assert at(a,len(expected)) == expected, hex(a)
    print('PASS: 12 profile guard spans, 2 native RTTI/vtable identities, 6 arrow receipts')
with tempfile.TemporaryDirectory() as d:
    p=Path(d)
    (p/'helpers.inc').write_text(helper)
    for flags in [['cc','-O2'],['clang','-O1','-fsanitize=address,undefined','-fno-sanitize-recover=all']]:
        exe=p/'test'
        subprocess.run(flags+['-std=c99','-Wall','-Wextra','-Werror','-I',str(p),str(root/'tests/test_radar_frame_owner.c'),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
