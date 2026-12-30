"""Read-only receipt for the original AOTI settings reader and launcher.

Usage: python3 tools/verify_settings_native.py '/path/to/PHANTASY STAR UNIVERSE Illuminus.zip'
The ZIP must contain the two reference executables at its root. No extraction or
execution is performed. Addresses refer to this exact supplied revision.
"""
import hashlib
import re
import struct
import sys
from pathlib import Path
from zipfile import ZipFile

OFF_SHA = '97241f5e8a61e1a07da4d9269f393b98b06c22ffc5ca44297a3e34949e016f32'
LAUNCHER_SHA = '571f3ca2780d10561cb787b4a74dc610114e5167b310c2fc9474044acd32e8dc'

# key, instruction VA (push immediate default), global destination
ROWS = [
    ('RATE', 0x758D4B, 0xA6B158), ('INT', 0x758D66, 0xA6B15C),
    ('LOW_TEX', 0x758D81, 0xA6B164), ('CLIPPING_SCENE', 0x758D9C, 0xA6B168),
    ('CLIPPING_OBJECT', 0x758DB7, 0xA6B16C), ('CLIPPING_ENEMY', 0x758DD2, 0xA6B170),
    ('CLIPPING_PLAYER', 0x758DED, 0xA6B174), ('CALC_MOTION', 0x758E08, 0xA6B178),
    ('POSTEFFECT', 0x758E3E, 0xA6B180), ('LOD0', 0x758E59, 0xA6B184),
    ('LOD1', 0x758E74, 0xA6B188), ('LODBUF', 0x758E8F, 0xA6B18C),
    ('MIPMAP', 0x758EAA, 0xA6B190), ('ANISOTROPIC_FILTER', 0x758EC5, 0xA6B194),
    ('SHADOW_LEVEL', 0x758EE0, 0xA6B198),
]


def mapped(image):
    pe = struct.unpack_from('<I', image, 0x3c)[0]
    assert image[:2] == b'MZ' and image[pe:pe+4] == b'PE\0\0'
    machine, count = struct.unpack_from('<HH', image, pe+4)
    assert machine == 0x14c
    opt = pe+24
    assert struct.unpack_from('<H', image, opt)[0] == 0x10b
    base = struct.unpack_from('<I', image, opt+28)[0]
    size = struct.unpack_from('<H', image, pe+20)[0]
    sections = []
    for i in range(count):
        _, rva, raw_size, raw = struct.unpack_from('<IIII', image, opt+size+i*40+8)
        sections.append((base+rva, raw_size, raw))

    def read(va, n):
        for start, length, raw in sections:
            if start <= va and va+n <= start+length:
                offset = raw+va-start
                assert offset+n <= len(image)
                return image[offset:offset+n]
        raise AssertionError(f'Unmapped VA {va:08x}')
    return read


def verify(archive, header):
    with ZipFile(archive) as z:
        off, launcher = z.read('PsuIlluminusOff.exe'), z.read('online.exe')
    assert hashlib.sha256(off).hexdigest() == OFF_SHA
    assert hashlib.sha256(launcher).hexdigest() == LAUNCHER_SHA
    read, launch = mapped(off), mapped(launcher)
    defaults = dict(re.findall(r'\{"([A-Z0-9_]+)","([0-9]+)",', header))
    assert len(defaults) == len(ROWS)
    assert read(0x858DE4, 12) == b'performance\0'
    for key, site, dest in ROWS:
        # push imm8; push key VA; push section VA; call [GetPrivateProfileIntA IAT]; mov [global],eax
        code = read(site, 23)
        assert code[0] == 0x6a and code[2] == 0x68
        assert code[7:18] == b'\x68\xe4\x8d\x85\x00\xff\x15\xdc\x31\x85\x00'
        assert code[18] == 0xa3 and struct.unpack_from('<I', code, 19)[0] == dest
        key_va = struct.unpack_from('<I', code, 3)[0]
        assert read(key_va, len(key)+1) == key.encode('ascii')+b'\0'
        assert code[1] == int(defaults[key]), f'Default mismatch: {key}'
        print(f'{key:20} default={code[1]:2} site={site:08x} global={dest:08x}')
    # The original launcher chooses the offline filename and arguments, then
    # calls the common ShellExecuteA wrapper. Do not recreate that invocation.
    assert launch(0x47F726, len(b'\\PsuIlluminusOff.exe\0')) == b'\\PsuIlluminusOff.exe\0'
    assert launch(0x47F73B, len(b'-PSU -OFF\0')) == b'-PSU -OFF\0'
    assert launch(0x402222, 5) == b'\xba\x26\xf7\x47\x00'
    assert launch(0x402276, 5) == b'\x68\x3b\xf7\x47\x00'
    assert launch(0x40229C, 5) == b'\xe8\xfb\x05\x00\x00'
    assert launch(0x47E2C8, 6) == b'\xff\x25\x1c\xc7\x48\x00'
    print('15 native defaults and original launcher path/argument receipts PASS')


if __name__ == '__main__':
    verify(sys.argv[1], (Path(__file__).resolve().parents[1]/'settings/graphics_options.h').read_text(encoding='utf-8'))
