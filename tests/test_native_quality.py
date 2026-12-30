"""Exercise actual quality staging with the pinned PE and x86 compile gate.

No game execution or native executable modification. Host writer is mocked;
run the project's full tests/test_framework.py separately for combined feature plans.
"""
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


def run(archive, execute_x86=False):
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
                        str(ROOT/'tests/native_quality_host.c'),'-o',str(out/'test')],check=True)
        subprocess.run([str(out/'test'),str(out/'mapped.bin'),str(out/'expanded.bin')],check=True)
        # Test only the native list routines in a local freestanding i386 ELF.
        # All fixture edits below are test-only cutpoints, never shipped.
        image = bytearray((out/'expanded.bin').read_bytes())
        def stub(va, code):
            offset = va-0x400000
            image[offset:offset+len(code)] = code
        stub(0x4f2e97, b'\xc3') # return from swap just before the consumer call
        stub(0x554a80, bytes.fromhex('ff 05 00 00 e0 00 c3')) # count lookups
        stub(0x554f10, bytes.fromhex('31 c0 c3')) # no actual game object
        stub(0x543cf0, bytes.fromhex('c2 08 00')) # no resource callback
        stub(0x7eb9bc, b'\xc3') # Windows security cookie check not part of fixture
        stub(0xe00000, bytes(4))
        (out/'fixture.bin').write_bytes(image)
        (out/'fixture.s').write_text('.section .native,"awx",@progbits\n.incbin "'+str(out/'fixture.bin')+'"\n.section .note.GNU-stack,"",@progbits\n')
        (out/'layout.ld').write_text('ENTRY(_start)\nSECTIONS { . = 0x400000; .native : { *(.native) } . = 0x20000000; .text : { *(.text*) } .rodata : { *(.rodata*) } .data : { *(.data*) } .bss : { *(.bss*) *(COMMON) } /DISCARD/ : { *(.eh_frame*) *(.comment*) *(.note*) } }\n')
        for src, name in [(ROOT/'tests/lod_capacity_x86.c','harness'),(ROOT/'tests/lod_capacity_x86.s','wrappers'),(out/'fixture.s','fixture')]:
            subprocess.run(['clang','-m32','-ffreestanding','-fno-pic','-fno-pie','-fno-stack-protector','-O2','-c',str(src),'-o',str(out/(name+'.o'))],check=True)
        subprocess.run(['ld','-m','elf_i386','-T',str(out/'layout.ld'),'-o',str(out/'native-test'),*[str(out/(n+'.o')) for n in ('harness','wrappers','fixture')]],check=True)
        if execute_x86:
            subprocess.run([str(out/'native-test')],check=True)
            print('Original i386 algorithms: 120 insertions, overflow eviction, trim, swap, rank, external consumer and canaries PASS')
        else:
            print('i386 fixture linked; execution not requested (use --execute-x86 on an i386-capable Linux host)')
        # Compile the same feature as freestanding Windows x86 code. External
        # staging functions are provided by the real integration translation unit.
        unit = out/'quality.c'
        unit.write_text('''typedef unsigned int u32; typedef unsigned char u8;
#define COUNT(x) (sizeof(x)/sizeof((x)[0]))
extern int match(u32,const u8*,u32),stage_patch(u32,const u8*,u32),check_u32(u32,u32),check_call(u32,u32);
extern void encode_u32(u8*,u32);
#include "graphics/features/native_quality_install.inc"
int quality(u32 d,u32 f,u32 h,u32 l,u32 c){return prepare_native_detail(d,f)&&prepare_native_lod(h,l,c); }
''')
        subprocess.run(['clang-cl','--target=i686-pc-windows-msvc','/nologo','/c','/TC','/O2','/GS-','/Zl',
                        '/I'+str(ROOT),str(unit),'/Fo'+str(out/'quality.obj')],check=True)
        obj = (out/'quality.obj').read_bytes()
        assert struct.unpack_from('<H',obj)[0] == 0x14c
        print('Isolated freestanding x86 feature compile PASS')


if __name__ == '__main__':
    run(sys.argv[1], "--execute-x86" in sys.argv[2:])
