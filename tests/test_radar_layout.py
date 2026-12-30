"""Host model for both safe-area radar modes; optionally verify original PE receipts."""
from _repo import ROOT as _REPO_ROOT
import argparse
import hashlib
from pathlib import Path
import struct
import subprocess
import tempfile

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
        0x59e2e2:'c783b400000000800044c783b800000000003043c70600007c42c783b00000000000b242',
        0x5d547c:'8b88ac0000008b90b0000000894c243c8b88b4000000895424408b90b8000000',
        0x5d551e:'d944242433ffd80da099900089442418d844243cd95c242cd9442428d80da0999000d8442440d95c2448',
        0x5d560d:'e83e3debffddd8d94424188b03d864243883c40c83c70cd95c07f48b0bd94424108b442420d86424484889442420d95c0ff8',
        0x5d6113:'8b88ac0000008b90b0000000890c248b88b4000000895424048b90b8000000',
        0x88f8c4:'0000403fc1162cbf',
        0x88f8f4:'9a99d9be943ee9be',
        0x88f924:'0000003fabaa2a3f',
        0x9099a0:'0000003f',
    }
    for va, hexbytes in spans.items():
        expected = bytes.fromhex(hexbytes)
        assert at(va,len(expected)) == expected, hex(va)
    print(f'PASS: {len(spans)} native radar frame, marker, mask and preset receipts')
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp)/'test_radar_layout'
    subprocess.run(['cc','-std=c99','-O2','-Wall','-Wextra','-Werror',str(root/'tests/test_radar_layout.c'),'-lm','-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
