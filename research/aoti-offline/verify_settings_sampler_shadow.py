"""Read-only receipts for original sampler and shadow setting consumers."""
# Shared repository tools; keep local helper precedence.
import sys as _tools_sys
from pathlib import Path as _ToolsPath
_tools_sys.path.append(str(_ToolsPath(__file__).resolve().parents[2] / 'tools'))
import hashlib
from pathlib import Path
import struct
import sys
from zipfile import ZipFile

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from verify_settings_native import mapped, OFF_SHA

SPANS = '''mode_selection 0054cf84 111 8f0c2d1b7ac1e7c11b80fbc81f1c79d9cbc61fd5edc171f10fc9b206d56e6a0d
loader_mode_override 0077403f 221 dff8bba8b5f57af35361f6e7ff31ac44e44523663d01b8d62d998a088619a5d9
loader_args 00774147 44 0877e026cebde9f9260b2fe3f4050a28cf623b48b0a65fa54a479932a458ce3a
texture_record 0071ef20 250 9bc3bdd78f9f6076ece74eae1f677cd926dd39de840407df2e2462d3d4797e5a
texture_switch 0071f0fc 44 6a346cfe8397392064c31fc3a07fdb99e14d6bc6c444590f468163a16b210241
texture_bind 0071eb60 141 ebef65b913d424aa9d1e9ebd89a750e22b9169adc8e7b952146ae719450ba25f
texture_list_bind 0071ebf0 88 b8c9add0c19cea32265abb70cd5556923e6eaedff7e9ed904f11e3df01da8aaf
sampler_preset 0071ea90 89 8b440a17f6bdf27d09d4de6b5cfdcdb88902ad1aad9e8c391f1ba0d631bb68fc
sampler_cache_reset 0071ff40 44 31077ddb21f60093f9860ad1ba3b35688c667e9875a2b28c43677acf4d521e34
sampler_cache_set 0071ff70 84 3fb656f5cbb3f26528e9b74c4cbe53ee0e9e7ad62d53c7368a59223ee2ba5def
texture_forward 004f7bc2 25 2ff0f7459638049c635afc0a53bb9ac9fb9835dec7de3d56f784e5c3a94adfbd
shadow_setup_gate 005d05d0 87 196563a78e2620928964b3854d4257495f35f62156b990accaf4443c5e76eee1
shadow_player_filter 0051c3f0 90 73eb009e03dbf22a0815ee3411e3acffda0856b4bdfcafad19422fd58a6de897
shadow_level5_gate 00512bf2 17 424e59477baf44e6deb78751065f168bd466f93b3cce5d946c57cb46606dab72
shadow_level4_gate 00623048 27 2d70ad6a464a0d57c4e3a4d9c5dfcaca5a3cb0d469583b77fbeacee208f90714
language_free 004f1a72 36 6d8ea7b6ebccbc7a6d6d58e1152b2d97bc0e4126afe55d8e748c89e7fdf89113
language_getter 004f1aa0 27 5a5fc5b0907bfcd5d8c4c73134859f9ca4c663217afd3de5b60a9c2ab4f17a96'''
CALLS = [(0x54cfcf, 0x755f30), (0x4f7bd3, 0x75cef0),
         (0x77416b, 0x71ef20), (0x71ec26, 0x71eb60),
         (0x71ec3e, 0x71eb60), (0x71ebc7, 0x71ea90),
         (0x71eaab, 0x71ff70), (0x71eaba, 0x71ff70),
         (0x71eac9, 0x71ff70), (0x71eade, 0x71ff70),
         (0x71cd96, 0x71ebf0), (0x71cff5, 0x71ebf0),
         (0x720537, 0x71ff40), (0x720b9b, 0x71ff40),
         (0x51b3b6, 0x51c3f0), (0x51b436, 0x51c3f0),
         (0x51c3f0, 0x5d05d0), (0x512bf2, 0x5d05d0),
         (0x623048, 0x5d05d0), (0x477268, 0x4f1a20),
         (0x4f1a7c, 0x762640), (0x556448, 0x4f1aa0)]


def verify(archive):
    with ZipFile(archive) as z:
        image = z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(image).hexdigest() == OFF_SHA
    read = mapped(image)
    for line in SPANS.splitlines():
        name, va, n, sha = line.split()
        assert hashlib.sha256(read(int(va, 16), int(n))).hexdigest() == sha, name
    for site, target in CALLS:
        op, rel = struct.unpack('<Bi', read(site, 5))
        assert op == 0xe8 and site+5+rel == target, hex(site)
    table = ((1,0,1),(2,0,1),(1,1,1),(1,2,1),(2,1,1),
             (2,2,1),(3,0,1),(3,1,1),(3,2,1))
    assert struct.unpack('<27I', read(0x92f2f0,108)) == sum(table, ())
    assert struct.unpack('<3I', read(0x92f35c,12)) == (1,2,3)
    assert read(0x71ffaa,6) == bytes.fromhex('ff9314010000')
    # Index 5 (mode 3) and index 8 (mode 5) both request max anisotropy 1.
    assert table[5] == (2,2,1) and table[8] == (3,2,1)
    print(f'Sampler/shadow: {len(SPANS.splitlines())} spans, {len(CALLS)} calls, 9 filter presets, magnification entries and COM slot PASS')


if __name__ == '__main__':
    verify(sys.argv[1])
