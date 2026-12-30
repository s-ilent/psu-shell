"""Read-only pinned PE staging test and isolated x86 feature compile."""
from _repo import ROOT as _REPO_ROOT
import hashlib
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
from zipfile import ZipFile

from verify_settings_native import OFF_SHA

ROOT = _REPO_ROOT


def run(archive):
    with ZipFile(archive) as z:
        data = z.read('PsuIlluminusOff.exe')
    assert hashlib.sha256(data).hexdigest() == OFF_SHA
    pe = struct.unpack_from('<I', data, 0x3c)[0]
    count = struct.unpack_from('<H', data, pe+6)[0]
    opt_size = struct.unpack_from('<H', data, pe+20)[0]
    opt = pe+24
    size = struct.unpack_from('<I', data, opt+56)[0]
    assert size == 0xab0000
    image = bytearray(size)
    head_size = struct.unpack_from('<I', data, opt+60)[0]
    image[:head_size] = data[:head_size]
    for i in range(count):
        _, rva, raw_size, raw = struct.unpack_from('<IIII', data, opt+opt_size+i*40+8)
        assert rva+raw_size <= size and raw+raw_size <= len(data)
        image[rva:rva+raw_size] = data[raw:raw+raw_size]
    with tempfile.TemporaryDirectory() as d:
        out = Path(d)
        (out/'mapped.bin').write_bytes(image)
        subprocess.run(['clang','-std=c11','-D_GNU_SOURCE','-O1','-g','-fsanitize=address,undefined',
                        '-fno-pie','-no-pie','-Wl,-Ttext-segment=0x20000000',
                        str(ROOT/'tests/object_effect_capacity_host.c'),'-o',str(out/'test')],check=True)
        subprocess.run([str(out/'test'),str(out/'mapped.bin')],check=True)
        unit = out/'effect.c'
        unit.write_text('''typedef unsigned int u32; typedef unsigned char u8;
#define COUNT(x) (sizeof(x)/sizeof((x)[0]))
extern int match(u32,const u8*,u32),stage_patch(u32,const u8*,u32),check_call(u32,u32);
extern void encode_u32(u8*,u32);
#include "graphics/features/object_effect_capacity.inc"
int effect(u32 count){return prepare_object_effect_capacity(count);}
''')
        subprocess.run(['clang-cl','--target=i686-pc-windows-msvc','/nologo','/c','/TC','/O2','/GS-','/Zl',
                        '/I'+str(ROOT),str(unit),'/Fo'+str(out/'effect.obj')],check=True)
        assert struct.unpack_from('<H',(out/'effect.obj').read_bytes())[0] == 0x14c
        print('Isolated freestanding x86 feature compile PASS')


if __name__ == '__main__':
    run(sys.argv[1])
