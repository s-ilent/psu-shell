"""Read-only receipts for native shadow bindings and the supplied shader text."""
# Shared repository tools; keep local helper precedence.
import sys as _tools_sys
from pathlib import Path as _ToolsPath
_tools_sys.path.append(str(_ToolsPath(__file__).resolve().parents[2] / 'tools'))
import hashlib
from pathlib import Path
import re
import struct
import sys
from zipfile import ZipFile

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from verify_settings_native import mapped, OFF_SHA

SHADER_SHA = 'bb27fc9e2ac8e900a9699afc1732d921d88e14ed49b2a0970ee88270b81303a5'
SPANS = '''publish 005d036a 27 4902f0bb9cfefe63723b07a48e718bf30871940dc7a0a1ba1050fc596ce97361
clear_alias 005d0390 30 0cb74d4f5ee5e0f46a4a804ea31929d6b42b5ee4d6fd6b1bb7c31d817e3b8822
receiver_A 004fd177 31 85507a650c3989f600c99fc653cbc71b2c6c7468e929d5fb2fde022543593e8d
receiver_B 004fe39d 31 94af31065585a29f7a2e3ac8a675cbfbd6f6a0342a9c8617d78ee1d14837ad38
address_helper 0071eaf0 36 2ba9f02c0ed398ed991bb93da18ee8798a7976543bd341fde8e5820483af1eb1
texture_cache 00720060 71 7dd545e1ef95c2d6bef4cbd0f8dd90eae186a7d20842c449f55c9a7f3d3ca89d
border_setup 005d0aa8 7 dda5bdc0eeeffdb02b80afc4d25ab53bc458be5403fd5145d02720d7ffe07800
border_draw 005d0f63 9 87482c3d0f0b28bd7e62ab002da651ee7bf2a641c629c7e924bb9a6b498c8e08'''
CALLS = [(0x4fd183,0x720060),(0x4fd18e,0x71eaf0),(0x4fe3a9,0x720060),
         (0x4fe3b4,0x71eaf0),(0x71eafd,0x71ff70),(0x71eb0a,0x71ff70),
         (0x5d0aaa,0x71ea90)]


def verify(game, shaders):
    with ZipFile(game) as z:
        image = z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(image).hexdigest() == OFF_SHA
    read = mapped(image)
    for line in SPANS.splitlines():
        name, va, n, digest = line.split()
        assert hashlib.sha256(read(int(va,16),int(n))).hexdigest() == digest, name
    for site,target in CALLS:
        op,rel = struct.unpack('<Bi',read(site,5))
        assert op == 0xe8 and site+5+rel == target, hex(site)
    assert struct.unpack('<3I',read(0x8c2b18,12)) == (111,114,21)
    assert read(0x72008e,6) == bytes.fromhex('ff9204010000')
    assert hashlib.sha256(Path(shaders).read_bytes()).hexdigest() == SHADER_SHA
    with ZipFile(shaders) as z:
        caster = z.read('ShadowPlayerRigid_pso pso.msasm')
        assert caster == z.read('ShadowPlayerBone_pso pso.msasm')
        assert hashlib.sha256(caster).hexdigest() == '81942b2a3b130f551dffff7402518007d771b05bd25a8a5f6397f003b878fd6b'
        assert re.search(rb'rcp r0\.w, t1\.w\s+mul r0\.xyzw, r0\.w, t1\.z',caster)
        rows = []
        for member in sorted(z.namelist()):
            if not member.startswith('Scene') or '_pso ' not in member:
                continue
            raw = z.read(member)
            t = raw.decode('ascii')
            taps = re.findall(r'^texldp\s+[^,]+,\s*([^,]+),\s*(s\d+)',t,re.M)
            if not taps:
                continue
            name = member.split('_pso')[0]
            samplers = [s for _,s in taps]
            assert samplers == (['s3','s2','s2','s2'] if name == 'SceneN' else ['s3']*4)
            depth = re.findall(r'^mad\s+[^,]+,\s*r\d+\.x,\s*(t\d+)\.w,\s*-\1\.z',t,re.M)
            assert len(depth) == 4 and len(set(depth)) == 1
            coord = int(depth[0][1:])+1
            for i,(x,y) in enumerate(((-.1,-.1),(.1,-.1),(-.1,-.3)),2):
                v = re.search(rf'^def c{i} = (.+)$',t,re.M)
                values = [float(n) for n in v[1].split(',')]
                assert abs(values[0]-x)<1e-6 and abs(values[1]-y)<1e-6 and values[2:]==[0,0]
                assert re.search(rf'^add r\d+\.xyzw, t{coord}\.xyzw, c{i}\.xyzw',t,re.M)
            rows.append((name,','.join(samplers),depth[0],f't{coord}',hashlib.sha256(raw).hexdigest()))
        assert len(rows) == 13
    print('shader\tsample_samplers\treceiver_depth\tprojective_uv\tassembly_sha256')
    for row in rows:
        print(*row,sep='\t')
    print('Shadow filter: 8 native spans, 7 calls, 2 identical caster PS and 13 receiver texts PASS',file=sys.stderr)


if __name__ == '__main__':
    verify(sys.argv[1],sys.argv[2])
